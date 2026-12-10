/* portrait.c - retratos VRM a RenderTexture (M4). Render one-shot con
   camara de primer plano y fondo plano; el modelo queda en cache para
   re-render si se necesita otra pose. Ver include/portrait.h. */
#include "portrait.h"
#include "model.h"
#include "anim_vrm.h"
#include "rlgl.h"
#include "raymath.h"
#include <stdio.h>
#include <string.h>

#define PORTRAIT_CACHE_MAX 8

typedef struct {
    char vrmName[96];
    RenderTexture tex;
    bool valid;
    Model model;
    bool modelValid;
    BoundingBox bb;
    VrmPlayer player;
    ModelAnimation anim;
    bool animValid;
    float clock;
    double lastUse;
} PortraitEntry;

static PortraitEntry s_cache[PORTRAIT_CACHE_MAX];
static int s_count = 0;
static VrmClip s_idle;
static bool s_idleTried = false;
static bool s_idleLoaded = false;
static VrmClip s_talk;
static bool s_talkTried = false;
static bool s_talkLoaded = false;
static VrmClip s_extra;
static bool s_extraLoaded = false;
static char s_extraName[32] = "";
static bool s_animated = false;
static bool s_talking = false;
/* A6 (#14): presupuesto de personajes 3D simultaneos en carrera. */
static int s_budget = -1;   /* -1 = sin limite (menus/dialogos) */

static void PortraitFreeEntry(PortraitEntry *e)
{
    if (e->valid) UnloadRenderTexture(e->tex);
    if (e->animValid) {
        VrmModelAnimUnload(&e->anim);
        e->animValid = false;
    }
    if (e->modelValid) UnloadModel(e->model);
    memset(e, 0, sizeof(*e));
    if (s_count > 0) s_count--;
}

/* desaloja por LRU hasta dejar la cache en 'level' entradas */
static void PortraitEvictTo(int level)
{
    while (s_count > level) {
        int victim = -1;
        double oldest = 1e30;
        for (int i = 0; i < s_count; i++) {
            if (s_cache[i].valid && s_cache[i].lastUse < oldest) {
                oldest = s_cache[i].lastUse;
                victim = i;
            }
        }
        if (victim < 0) break;
        TraceLog(LOG_INFO, "Portrait: desalojo LRU de %s (presupuesto %d)",
                 s_cache[victim].vrmName, level);
        PortraitFreeEntry(&s_cache[victim]);
        /* compacta la cache */
        for (int i = victim; i < PORTRAIT_CACHE_MAX - 1; i++)
            s_cache[i] = s_cache[i + 1];
        memset(&s_cache[PORTRAIT_CACHE_MAX - 1], 0, sizeof(PortraitEntry));
    }
}

void PortraitsSetBudget(int maxConcurrent)
{
    s_budget = maxConcurrent;
    if (s_budget < 0) return;
    PortraitEvictTo(s_budget);
}

int PortraitsBudgetMax(void)
{
    return s_budget;
}

void PortraitsMetrics(int *outCount, int *outMax, int *outTris, int *outDrawCalls)
{
    int tris = 0, draws = 0;
    for (int i = 0; i < s_count; i++) {
        PortraitEntry *e = &s_cache[i];
        if (!e->modelValid) continue;
        for (int mi = 0; mi < e->model.meshCount; mi++)
            tris += e->model.meshes[mi].triangleCount;
        draws += e->model.meshCount;
    }
    if (outCount) *outCount = s_count;
    if (outMax) *outMax = s_budget;
    if (outTris) *outTris = tris;
    if (outDrawCalls) *outDrawCalls = draws;
}

const char *PortraitsMetricsLine(void)
{
    static char line[96];
    int c, mx, tr, dc;
    PortraitsMetrics(&c, &mx, &tr, &dc);
    if (mx < 0)
        snprintf(line, sizeof(line), "VRM: %d (sin tope)  tris %d  draws %d", c, tr, dc);
    else
        snprintf(line, sizeof(line), "VRM: %d/%d  tris %d  draws %d", c, mx, tr, dc);
    return line;
}

static bool PortraitLoadClip(const char *rel, const char *fallback, VrmClip *out,
                             bool *tried, bool *loaded)
{
    if (*tried) return *loaded;
    *tried = true;
    *loaded = VrmClipLoad(rel, out);
    if (!*loaded && fallback != NULL) *loaded = VrmClipLoad(fallback, out);
    return *loaded;
}

static PortraitEntry *PortraitFind(const char *vrmName)
{
    for (int i = 0; i < s_count; i++)
        if (strcmp(s_cache[i].vrmName, vrmName) == 0) return &s_cache[i];
    return NULL;
}

static const char *PortraitPathOf(const char *vrmName, char *rel, size_t n)
{
    if (strchr(vrmName, '.') != NULL)
        snprintf(rel, n, "assets/characters/%s", vrmName);
    else
        snprintf(rel, n, "assets/characters/%s.vrm", vrmName);
    /* A6 (#14): preferir la variante optimizada de characters_opt (mismos
       huesos y texturas recocidas, menos triangulos) para acortar la carga
       sincrona que traba el juego; fallback al original si no hay variante. */
    const char *slash = strrchr(rel, '/');
    if (slash != NULL) {
        char baseNoExt[96];
        snprintf(baseNoExt, sizeof(baseNoExt), "%s", slash + 1);
        char *dot = strrchr(baseNoExt, '.');
        if (dot != NULL) *dot = '\0';
        char cand[160];
        /* 2026-12-10: __hq = geometria COMPLETA (sin decimar) + texturas a
           1024. La decimacion grid deformaba pelo/torso en el plano busto
           (megumi: Hair 17601->2300 tris, Body 6776->903) y el admin lo
           percibia como "deforme"; el peso lo aportan las texturas, no la
           geometria, asi que el LOD de retratos ya no decima. Orden de
           preferencia: __hq -> __lo16000 -> __lo6000. */
        snprintf(cand, sizeof(cand), "assets/characters_opt/%s__hq.vrm",
                 baseNoExt);
        if (!FileExists(cand))
            snprintf(cand, sizeof(cand), "assets/characters_opt/%s__lo16000.vrm",
                     baseNoExt);
        if (!FileExists(cand))
            snprintf(cand, sizeof(cand), "assets/characters_opt/%s__lo6000.vrm",
                     baseNoExt);
        if (FileExists(cand)) snprintf(rel, n, "%s", cand);
    }
    return rel;
}

static void PortraitRender(PortraitEntry *e)
{
    float h = e->bb.max.y - e->bb.min.y;
    if (h <= 0.001f) h = 1.0f;
    /* Novela visual: plano BUSTO (cabeza + pecho), peticion del admin
       "personajes en primer plano 3D". Margen superior holgado: los clips
       balancean las caderas y la cabeza sube/baja respecto al bbox. */
    float headY = e->bb.max.y - 0.10f * h;
    /* Encuadre verificado con tools/pt_calib y vrt_probe (bind/idle/stretch):
       cabeza al ~15% del alto de la RT, plano medio hasta las rodillas; los
       clips animados (hips convencion absoluta, ver anim_vrm.c) se mantienen
       dentro del encuadre. Camara en -Z (2026-12-10): los VRM de VRoid
       miran hacia -Z; con la camara en +Z los retratos mostraban la ESPALDA
       del personaje (pelo/ropa sin cara), causa raiz del "plastico
       derretido" reportado por el admin. Verificado con vrt_probe: con -Z
       los rasgos del atlas facial salen en posicion anatomica correcta,
       incluso con la animacion aplicada. */
    float dist = 1.30f * h;
    Camera3D cam = { { 0.0f, headY, -dist }, { 0.0f, headY - 0.155f * h, 0.0f },
                     { 0, 1, 0 }, 32.0f, 0 };

    BeginTextureMode(e->tex);
    ClearBackground((Color){ 22, 22, 28, 255 });
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, e->bb.min.y, 0 }, (Vector2){ 8, 8 },
              (Color){ 30, 30, 38, 255 });
    DrawModel(e->model, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    EndMode3D();
    EndTextureMode();
}

static void PortraitTryAnimate(PortraitEntry *e)
{
    if (!e->modelValid) return;
    VrmClip *clip = NULL;
    if (s_talking && s_talkLoaded && s_talk.data != 0)
        clip = &s_talk;
    else if (s_extraLoaded && s_extraName[0] != '\0' && s_extra.data != 0)
        clip = &s_extra;
    else if (s_idleLoaded && s_idle.data != 0)
        clip = &s_idle;
    if (clip == NULL) return;
    if (e->animValid && e->player.clip.data == clip->data) return;
    if (e->animValid) {
        VrmModelAnimUnload(&e->anim);
        e->animValid = false;
    }
    memset(&e->player, 0, sizeof(e->player));
    int mapped = VrmPlayerBind(&e->player, clip, &e->model, NULL);
    if (mapped <= 0) return;
    e->animValid = VrmPlayerBuildAnim(&e->player, &e->model, &e->anim);
    e->clock = 0.0f;
}

bool LoadPortraitVrm(const char *vrmName, RenderTexture *out)
{
    if (!s_idleTried)
        s_idleLoaded = PortraitLoadClip("assets/animations/idle.anim", NULL,
                                        &s_idle, &s_idleTried, &s_idleLoaded);
    if (!s_talkTried)
        s_talkLoaded = PortraitLoadClip("assets/animations/talking.anim", NULL,
                                        &s_talk, &s_talkTried, &s_talkLoaded);
    PortraitEntry *e = PortraitFind(vrmName);
    if (e != NULL) {
        e->lastUse = GetTime();
        if (s_animated) PortraitTryAnimate(e);
        *out = e->tex;
        return e->valid;
    }
    /* A6: presupuesto de simultaneos: con la cache llena se desaloja el
       LRU para hacer hueco (bajar a tope-1, sin tocar el tope); con tope
       0 no se carga */
    if (s_budget > 0 && s_count >= s_budget) PortraitEvictTo(s_budget - 1);
    if (s_count >= PORTRAIT_CACHE_MAX || (s_budget >= 0 && s_count >= s_budget))
        return false;
    e = &s_cache[s_count++];
    memset(e, 0, sizeof(*e));
    snprintf(e->vrmName, sizeof(e->vrmName), "%s", vrmName);
    /* 1024x1280 (2026-12-10): la RT anterior de 512x640 se escalaba a la
       altura de la pantalla y se veia pixelada/borrosa, lo que sumaba a la
       percepcion de "plastico derretido". Mismo aspecto 0.8: el encuadre no
       cambia. Coste: ~5MB de VRAM por retrato activo. */
    e->tex = LoadRenderTexture(1024, 1280);

    char rel[160];
    PortraitPathOf(vrmName, rel, sizeof(rel));
    double t0 = GetTime();
    bool ok = ModelTryLoadRel(rel, &e->model) && e->model.meshCount > 0;
    /* A6 (#14): coste real de cada carga sincrona (visible en el log del
       admin con GL; en sandbox mide gzip+parse+subida de texturas CPU). */
    TraceLog(LOG_INFO, "Portrait: %s (%s) cargado en %.1f ms", vrmName, rel,
             (GetTime() - t0) * 1000.0);
    if (!ok) {
        memset(&e->model, 0, sizeof(e->model));
        *out = e->tex;
        return false;
    }
    e->modelValid = true;
    e->bb = GetModelBoundingBox(e->model);
    e->lastUse = GetTime();
    PortraitRender(e);
    if (s_animated) PortraitTryAnimate(e);
    e->valid = true;
    *out = e->tex;
    return true;
}

void PortraitsSetAnimated(bool animated)
{
    s_animated = animated;
}

void PortraitsSetClip(const char *name)
{
    s_talking = false;
    if (name == NULL || name[0] == '\0') {
        s_extraName[0] = '\0';
        return;
    }
    if (strcmp(s_extraName, name) == 0) return;
    if (s_extraLoaded) {
        VrmClipUnload(&s_extra);
        s_extraLoaded = false;
    }
    snprintf(s_extraName, sizeof(s_extraName), "%.31s", name);
    char rel[160];
    snprintf(rel, sizeof(rel), "assets/animations/%s.anim", s_extraName);
    s_extraLoaded = VrmClipLoad(rel, &s_extra);
}

void PortraitsSetTalking(bool talking)
{
    if (s_talking == talking) return;
    s_talking = talking;
    /* cambio de clip: los retratos animados se re-binnean en el proximo update */
    for (int i = 0; i < s_count; i++) {
        PortraitEntry *e = &s_cache[i];
        if (e->animValid) {
            VrmModelAnimUnload(&e->anim);
            e->animValid = false;
        }
        e->clock = 0.0f;
    }
}

void PortraitsUpdate(float dt)
{
    if (!s_animated) return;
    for (int i = 0; i < s_count; i++) {
        PortraitEntry *e = &s_cache[i];
        if (!e->valid || !e->modelValid) continue;
        PortraitTryAnimate(e);
        if (!e->animValid) continue;
        e->clock += dt * (float)e->player.clip.fps;
        if (e->clock >= (float)e->player.clip.frameCount) e->clock = 0.0f;
        UpdateModelAnimation(e->model, e->anim, e->clock);
        PortraitRender(e);
    }
}

void PortraitsUnloadAll(void)
{
    for (int i = 0; i < s_count; i++) {
        if (s_cache[i].valid) UnloadRenderTexture(s_cache[i].tex);
        if (s_cache[i].animValid) {
            VrmModelAnimUnload(&s_cache[i].anim);
            s_cache[i].animValid = false;
        }
        if (s_cache[i].modelValid) {
            UnloadModel(s_cache[i].model);
            s_cache[i].modelValid = false;
        }
    }
    s_count = 0;
    if (s_idleLoaded) {
        VrmClipUnload(&s_idle);
        s_idleLoaded = false;
    }
    s_idleTried = false;
    if (s_talkLoaded) {
        VrmClipUnload(&s_talk);
        s_talkLoaded = false;
    }
    s_talkTried = false;
    if (s_extraLoaded) {
        VrmClipUnload(&s_extra);
        s_extraLoaded = false;
    }
    s_extraName[0] = '\0';
    s_talking = false;
}
