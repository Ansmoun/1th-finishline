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
    int lastFrame;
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
/* #14: gate de visibilidad — solo el retrato que la UI dibuja este frame
   se re-renderiza (UpdateModelAnimation + BeginTextureMode son lo caro). */
static float s_visibleT[PORTRAIT_CACHE_MAX] = { 0 };
/* #14: precarga escalonada — cargar un VRM cuesta ~0.6 s; en vez de clavarse
   al cambiar de hablante, se encola al abrir la escena y se carga UNO por
   frame dentro de PortraitsUpdate (el hitch queda al inicio del dialogo). */
#define PORTRAIT_PRELOAD_MAX 16
static char s_preloadQ[PORTRAIT_PRELOAD_MAX][96];
static int s_preloadN = 0;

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

void PortraitsMarkVisible(const char *vrmName)
{
    if (vrmName == NULL) return;
    PortraitEntry *e = PortraitFind(vrmName);
    if (e != NULL) s_visibleT[e - s_cache] = 0.25f;
}

void PortraitsPreload(const char *const *vrmNames, int count)
{
    if (vrmNames == NULL) return;
    for (int i = 0; i < count; i++) {
        const char *nm = vrmNames[i];
        if (nm == NULL || nm[0] == '\0') continue;
        if (PortraitFind(nm) != NULL) continue;
        bool dup = false;
        for (int j = 0; j < s_preloadN; j++)
            if (strcmp(s_preloadQ[j], nm) == 0) { dup = true; break; }
        if (!dup && s_preloadN < PORTRAIT_PRELOAD_MAX)
            snprintf(s_preloadQ[s_preloadN++], 96, "%s", nm);
    }
}

static void PreloadPop(void)
{
    if (s_preloadN == 0) return;
    char name[96];
    snprintf(name, sizeof(name), "%s", s_preloadQ[0]);
    for (int i = 1; i < s_preloadN; i++)
        memcpy(s_preloadQ[i - 1], s_preloadQ[i], sizeof(s_preloadQ[0]));
    s_preloadN--;
    RenderTexture tmp;
    LoadPortraitVrm(name, &tmp);
}

/* P1/#14: presupuesto del retrato. La variante lo6000 (decimate a ~2k tris
   + texturas reducidas) carga 5-7x mas rapido que el VRM original
   (~0.12 s vs ~0.8 s medidos con tools/portrait_lo_probe) y en el retrato
   de 256x256 la diferencia es marginal (92-96% del interior identico).
   0 = usar siempre el original. */
#define PORTRAIT_LO_TRIS 6000

static const char *PortraitPathOf(const char *vrmName, char *rel, size_t n)
{
    if (strchr(vrmName, '.') != NULL)
        snprintf(rel, n, "assets/characters/%s", vrmName);
    else
        snprintf(rel, n, "assets/characters/%s.vrm", vrmName);
#if PORTRAIT_LO_TRIS > 0
    {
        const char *dot = strrchr(vrmName, '.');
        size_t bl = (dot != NULL) ? (size_t)(dot - vrmName) : strlen(vrmName);
        char base[96], pick[192];
        if (bl < sizeof(base)) {
            memcpy(base, vrmName, bl);
            base[bl] = '\0';
            snprintf(pick, sizeof(pick), "assets/characters_opt/%s__lo%d.vrm",
                     base, PORTRAIT_LO_TRIS);
            if (FileExists(pick)) snprintf(rel, n, "%s", pick);
        }
    }
#endif
    return rel;
}

static void PortraitRender(PortraitEntry *e)
{
    float h = e->bb.max.y - e->bb.min.y;
    if (h <= 0.001f) h = 1.0f;
    /* primer plano: cabeza y torso (mitad superior) */
    float headY = e->bb.max.y - 0.18f * h;
    float dist = 1.15f * h;
    Camera3D cam = { { 0.0f, headY, dist }, { 0.0f, headY - 0.04f * h, 0.0f },
                     { 0, 1, 0 }, 30.0f, 0 };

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
    e->lastFrame = -1;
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
        if (s_animated) PortraitTryAnimate(e);
        *out = e->tex;
        return e->valid;
    }
    if (s_count >= PORTRAIT_CACHE_MAX) return false;
    e = &s_cache[s_count++];
    memset(e, 0, sizeof(*e));
    snprintf(e->vrmName, sizeof(e->vrmName), "%s", vrmName);
    e->tex = LoadRenderTexture(256, 256);

    char rel[160];
    PortraitPathOf(vrmName, rel, sizeof(rel));
    if (!ModelTryLoadRel(rel, &e->model) || e->model.meshCount == 0) {
        memset(&e->model, 0, sizeof(e->model));
        *out = e->tex;
        return false;
    }
    e->modelValid = true;
    e->bb = GetModelBoundingBox(e->model);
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
    PreloadPop();
    if (!s_animated) return;
    for (int i = 0; i < s_count; i++) {
        PortraitEntry *e = &s_cache[i];
        if (!e->valid || !e->modelValid) continue;
        s_visibleT[i] -= dt;
        if (s_visibleT[i] <= 0.0f) continue;
        PortraitTryAnimate(e);
        if (!e->animValid) continue;
        e->clock += dt * (float)e->player.clip.fps;
        if (e->clock >= (float)e->player.clip.frameCount) e->clock = 0.0f;
        /* el frame entero de animacion es lo que cambia la pose: si no
           cambio, no re-renderizamos la textura */
        int frame = (int)e->clock;
        if (frame == e->lastFrame) continue;
        e->lastFrame = frame;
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
