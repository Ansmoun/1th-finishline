#include "garage.h"
#include "paint.h"
#include "ui_core.h"
#include "input.h"
#include "parts.h"
#include "save.h"
#include "vinyl.h"
#include "model.h"
#include "audio_sys.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    GAR_TAB_RENDIMIENTO = 0,
    GAR_TAB_CARROCERIA,
    GAR_TAB_VINILOS,
    GAR_TAB_RINES,
    GAR_TAB_COUNT
} GarageTab;

static const char *kTabNames[GAR_TAB_COUNT] = {
    "RENDIMIENTO", "CARROCERIA", "VINILOS", "RINES"
};

/* Rendimiento: 4 etapas por categoria (0 = original). Comprar una etapa
   superior cobra la diferencia con la instalada; bajar es gratis. */
static const int kPerfPrecio[GAR_PERF_COUNT][4] = {
    {     0, 1200, 3500, 8000 },
    {     0,  600, 1800, 4200 },
    {     0,  500, 1500, 3600 },
};
static const char *kPerfCat[GAR_PERF_COUNT] = { "Motor", "Neumaticos", "Frenos" };
static const char *kPerfEtapa[GAR_PERF_COUNT][4] = {
    { "Original", "Etapa 1: admision y escape", "Etapa 2: arboles de levas", "Etapa 3: turbo" },
    { "Originales", "Sport", "Semi-slick", "Slick" },
    { "Originales", "Deportivos", "Competicion", "Carbono-ceramicos" },
};
/* Multiplicadores por etapa (aplicados sobre el spec compuesto). */
static const float kMotorTorque[4] = { 1.00f, 1.12f, 1.25f, 1.45f };
static const float kMotorRedline[4] = { 0.0f, 400.0f, 700.0f, 1100.0f };
static const float kMotorMasa[4]   = { 0.0f, 8.0f, 12.0f, 28.0f };
static const float kTireGrip[4]    = { 1.00f, 1.06f, 1.12f, 1.18f };
static const float kBrakeForce[4]  = { 1.00f, 1.15f, 1.30f, 1.50f };
static const float kBrakeHand[4]   = { 1.00f, 1.10f, 1.20f, 1.35f };

/* Llantas: 8 juegos GLB (1..8) + originales (0, gratis) + rines
   procedurales (A4, 9..11). */
static const int kWsetPrecio[TUNING_WHEELSET_COUNT + 1] = {
    0, 350, 420, 500, 560, 640, 720, 800, 900
};
static const int kRimPrecio[3] = { 950, 1400, 1900 };

static GarageTab s_tab = GAR_TAB_RENDIMIENTO;
static int s_item = 0;
static int s_perfCand[GAR_PERF_COUNT] = { 0, 0, 0 };
static int s_wsetSel = 0;
static float s_yaw = 0.0f;
static char s_msg[96] = "";
static float s_msgClock = 0.0f;
static bool s_msgBad = false;

/* A4 (#31): galeria de vinilos (categoria seleccionada + decal dentro
   de la categoria, con preview en vivo sobre el coche). */
static int s_vinCat = 0;
static int s_vinSel = 0;

/* Renovacion del taller (peticion del admin): pantalla raiz + una
   pantalla dedicada por seccion, cada una con su encuadre de camara, y
   orbitacion libre con el raton (arrastrar gira, rueda acerca, C
   recentra). El coche deja de girar solo: la camara es la que se mueve. */
static bool s_root = true;
static int s_rootSel = 0;
static float s_camYaw = 0.8f, s_camPitch = 0.32f, s_camDist = 5.4f;
static float s_idleT = 0.0f;

static void GarageCamPreset(float *yaw, float *pitch, float *dist)
{
    if (s_root) { *yaw = 0.8f;  *pitch = 0.32f; *dist = 5.4f; return; }
    switch (s_tab) {
    case GAR_TAB_RENDIMIENTO: *yaw = 0.9f;  *pitch = 0.30f; *dist = 5.8f; break;
    case GAR_TAB_CARROCERIA:  *yaw = -0.7f; *pitch = 0.22f; *dist = 4.6f; break;
    case GAR_TAB_VINILOS:     *yaw = 1.57f; *pitch = 0.12f; *dist = 3.9f; break;
    default:                  *yaw = 2.35f; *pitch = 0.20f; *dist = 2.9f; break;
    }
}

static void GarageCamSnap(void)
{
    GarageCamPreset(&s_camYaw, &s_camPitch, &s_camDist);
    s_idleT = 0.0f;
}

static const char *kRootNames[GAR_TAB_COUNT] = {
    "RENDIMIENTO", "CARROCERIA", "VINILOS", "RINES"
};
static const char *kRootDesc[GAR_TAB_COUNT] = {
    "Motor, neumaticos y frenos por etapas",
    "Pintura de 2 tonos, aleron y color",
    "Pegatinas multi-capa con editor en lienzo",
    "Llantas, rines y montaje entre coches",
};

/* Geometria del taller renovado (referencias: Tune Shop de GT4, columna
   izquierda de categorias + lista de piezas a la derecha; NFSU2, coche
   en showroom entre ambos). Todo en base 960x540 escalado por s. */
#define GAR_TOP_H     36
#define GAR_NAV_X     10
#define GAR_NAV_Y     44
#define GAR_NAV_W     248
#define GAR_CARD_H    58
#define GAR_CARD_GAP  8
#define GAR_PANEL_W   360
#define GAR_BOT_H     28

static Rectangle GarageNavRect(int i, float s)
{
    return (Rectangle){ GAR_NAV_X * s,
                        (GAR_NAV_Y + i * (GAR_CARD_H + GAR_CARD_GAP)) * s,
                        GAR_NAV_W * s, GAR_CARD_H * s };
}

static Rectangle GaragePanelRect(float s, int sw, int sh)
{
    return (Rectangle){ (float)sw - (GAR_PANEL_W + GAR_NAV_X) * s,
                        GAR_NAV_Y * s, GAR_PANEL_W * s,
                        (float)sh - (GAR_NAV_Y + GAR_BOT_H + 6) * s };
}

/* RENDIMIENTO estilo GT4: 3 cabeceras de categoria + 4 etapas cada una
   (12 filas planas; s_item = cat*4 + etapa). El contenido empieza bajo
   el titulo de seccion (30 px). */
static Rectangle GaragePerfRowRect(int cat, int stage, float s, Rectangle pn)
{
    float y = pn.y + (40 + cat * (24 + 4 * 22 + 6)
                       + 24 + stage * 22) * s;
    return (Rectangle){ pn.x + 6 * s, y, pn.width - 12 * s, 22 * s };
}

static Rectangle GarageBodyRowRect(int i, float s, Rectangle pn)
{
    return (Rectangle){ pn.x + 6 * s, pn.y + (40 + i * 26) * s,
                        pn.width - 12 * s, 26 * s };
}

static Rectangle GarageVinRowRect(int i, float s, Rectangle pn)
{
    return (Rectangle){ pn.x + 6 * s, pn.y + (40 + i * 26) * s,
                        pn.width - 12 * s, 24 * s };
}

static Rectangle GarageRimRowRect(int i, float s, Rectangle pn)
{
    return (Rectangle){ pn.x + 6 * s, pn.y + (40 + i * 24) * s,
                        pn.width - 12 * s, 21 * s };
}

/* Lienzo UV del editor de vinilos: mismo calculo en update y draw. */
static Rectangle GarageVinylCanvasRect(const VinylState *v, float s, int sw, int sh)
{
    float aspect = (v && v->hasBase && v->base.height > 0)
                       ? (float)v->base.width / (float)v->base.height : 1.0f;
    /* A la derecha de la columna de navegacion (258) y sin invadir el
       panel de seccion (sw - 370). */
    float x0 = (GAR_NAV_X + GAR_NAV_W + 10) * s;
    float hgt = sh * 0.54f;
    float wid = hgt * aspect;
    if (wid > sw * 0.30f) { wid = sw * 0.30f; hgt = wid / aspect; }
    return (Rectangle){ x0, (sh - hgt) * 0.5f, wid, hgt };
}

static Rectangle GarageVinLayerThumb(int i, float s, int px, int py)
{
    int lw = (int)(52 * s), lh = (int)(26 * s);
    return (Rectangle){ (float)(px + (int)(12 * s) + i * (lw + (int)(6 * s))),
                        (float)py, (float)lw, (float)lh };
}

static Rectangle GarageVinGalThumb(int k, float s, int px, int py, int pw)
{
    int gw = (int)(64 * s), gh = (int)(32 * s);
    int perRow = (pw - (int)(24 * s)) / (gw + (int)(8 * s));
    if (perRow < 1) perRow = 1;
    return (Rectangle){ (float)(px + (int)(12 * s)
                               + (k % perRow) * (gw + (int)(8 * s))),
                        (float)(py + (k / perRow) * (gh + (int)(12 * s))),
                        (float)gw, (float)gh };
}


static const char *CarIdOf(int carIndex)
{
    const char *p = ModelPathOf(carIndex);
    return p ? p : "?";
}

static char s_key[512];

static const char *PerfKey(int carIndex, int cat)
{
    snprintf(s_key, sizeof(s_key), "perf:%s:%d", CarIdOf(carIndex), cat);
    return s_key;
}

static const char *WsetOwnKey(int carIndex, int idx)
{
    snprintf(s_key, sizeof(s_key), "wset:%s:%d", CarIdOf(carIndex), idx);
    return s_key;
}

int GaragePerfStage(int carIndex, int cat)
{
    if (cat < 0 || cat >= GAR_PERF_COUNT) return 0;
    int v = SaveGetOptionInt(PerfKey(carIndex, cat), 0);
    if (v < 0) v = 0;
    if (v > 3) v = 3;
    return v;
}

/* Accesores puros para tests: precios y multiplicadores de las tablas
   de rendimiento/llantas, con guardas de rango (-1 si fuera de rango). */
int GaragePerfPrecio(int cat, int etapa)
{
    if (cat < 0 || cat >= GAR_PERF_COUNT || etapa < 0 || etapa > 3) return -1;
    return kPerfPrecio[cat][etapa];
}

float GaragePerfMult(int cat, int etapa)
{
    if (cat < 0 || cat >= GAR_PERF_COUNT || etapa < 0 || etapa > 3) return -1.0f;
    switch (cat) {
    case GAR_PERF_MOTOR:      return kMotorTorque[etapa];
    case GAR_PERF_NEUMATICOS: return kTireGrip[etapa];
    default:                  return kBrakeForce[etapa];
    }
}

int GarageWsetPrecio(int idx)
{
    if (idx < 0) return -1;
    if (idx <= TUNING_WHEELSET_COUNT) return kWsetPrecio[idx];
    int rimN = ModelRimStyleCount();
    if (idx <= TUNING_WHEELSET_COUNT + rimN && rimN <= 3)
        return kRimPrecio[idx - TUNING_WHEELSET_COUNT - 1];
    return -1;
}

bool GarageWsetOwned(int carIndex, int idx)
{
    if (idx <= 0) return true;
    return SaveGetOptionInt(WsetOwnKey(carIndex, idx), 0) != 0;
}

void GarageApplyPerf(int carIndex, CarSpec *sp)
{
    if (!sp) return;
    int motor = GaragePerfStage(carIndex, GAR_PERF_MOTOR);
    int tires = GaragePerfStage(carIndex, GAR_PERF_NEUMATICOS);
    int brake = GaragePerfStage(carIndex, GAR_PERF_FRENOS);
    sp->maxTorque *= kMotorTorque[motor];
    sp->redline += kMotorRedline[motor];
    sp->mass += kMotorMasa[motor];
    sp->inertia *= kMotorTorque[motor] * 0.5f + 0.5f;
    sp->tireD *= kTireGrip[tires];
    sp->brakeForce *= kBrakeForce[brake];
    sp->handbrakeForce *= kBrakeHand[brake];
}

static void Msg(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_msg, sizeof(s_msg), fmt, ap);
    va_end(ap);
    s_msgClock = 3.0f;
    s_msgBad = false;
}

static void MsgBad(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_msg, sizeof(s_msg), fmt, ap);
    va_end(ap);
    s_msgClock = 3.0f;
    s_msgBad = true;
}

/* B1: la paleta de pintura vive ahora en src/paint.c (compartida con la
   restauracion en carga); el garage solo cicla indices y aplica.
   Pintura INTELIGENTE: 2 tonos por zona repintados por similitud de color
   sobre el albedo (las lineas oscuras conservan su tono), no tinte global. */

typedef enum {
    GAR_ZONE_BODY1 = 0,
    GAR_ZONE_BODY2,
    GAR_ZONE_INT1,
    GAR_ZONE_INT2,
    GAR_ZONE_WHEEL,
    GAR_ZONE_COUNT
} GarageZone;

static const char *kZoneNames[GAR_ZONE_COUNT] = {
    "Pintura (tono 1)", "Pintura (tono 2)",
    "Interior (tono 1)", "Interior (tono 2)", "Color de rines",
};

static int ZoneGet(int carIdx, int zone)
{
    switch (zone) {
    case GAR_ZONE_BODY1: return PaintBodyGet(carIdx, 0);
    case GAR_ZONE_BODY2: return PaintBodyGet(carIdx, 1);
    case GAR_ZONE_INT1:  return PaintInteriorGet(carIdx, 0);
    case GAR_ZONE_INT2:  return PaintInteriorGet(carIdx, 1);
    default:             return PaintWheelsGet(carIdx);
    }
}

static void ZoneSet(int carIdx, int zone, int idx)
{
    switch (zone) {
    case GAR_ZONE_BODY1: PaintBodySet(carIdx, 0, idx); break;
    case GAR_ZONE_BODY2: PaintBodySet(carIdx, 1, idx); break;
    case GAR_ZONE_INT1:  PaintInteriorSet(carIdx, 0, idx); break;
    case GAR_ZONE_INT2:  PaintInteriorSet(carIdx, 1, idx); break;
    default:             PaintWheelsSet(carIdx, idx); break;
    }
}

static void CycleZone(int carIdx, int zone, int dir)
{
    int cur = ZoneGet(carIdx, zone);
    int nxt = (cur + dir + PaintCount()) % PaintCount();
    ZoneSet(carIdx, zone, nxt);
    Msg("%s: %s", kZoneNames[zone], PaintName(nxt));
}

static void CycleWheelFrom(int carIdx, int dir)
{
    int cur = SaveGetCarWheelFrom(CarIdOf(carIdx));
    /* 0 = llantas originales; 1..MODEL_COUNT-1 = coche fuente. */
    int nxt = cur + dir;
    if (nxt >= MODEL_COUNT) nxt = 0;
    if (nxt < 0) nxt = MODEL_COUNT - 1;
    SaveSetCarWheelFrom(CarIdOf(carIdx), nxt);
    if (nxt > 0) {
        if (ModelSetWheelFrom(carIdx, nxt, 1) == 0)
            Msg("Llantas de %s montadas", ModelDisplayName(nxt));
        else
            MsgBad("%s no tiene llantas montables", ModelDisplayName(nxt));
    } else {
        ModelSetWheelFrom(carIdx, 0, 0);
        Msg("Llantas originales restauradas");
    }
}

static void PersistVisual(int carIndex, const ModelSlot *sl)
{
    if (!sl || !sl->loaded) return;
    SaveSetCarTuning(CarIdOf(carIndex), sl->tuning.spoiler,
                     sl->tuning.colorIdx, sl->tuning.wheelSet);
}

/* Un decal es persistible si es del jugador, del catalogo ya comprado,
   o si no hay decal. */
static bool LayerPersistable(int decal)
{
    if (decal < 0) return true;
    return !VinylEsTienda(decal) || VinylComprado(decal);
}

static void PersistVinyl(int carIndex, const VinylState *v)
{
    if (!v) return;
    /* Preview de un decal de tienda sin comprar: NO persiste. */
    for (int i = 0; i < v->layCount; i++)
        if (!LayerPersistable(v->lay[i].decal)) return;
    const char *carId = CarIdOf(carIndex);
    char packed[640];
    VinylPackLayers(v, packed, sizeof(packed));
    SaveSetCarVinylLayers(carId, packed);
    /* Compatibilidad: espejo de la capa 1 en el formato antiguo. */
    if (v->layCount > 0 && v->lay[0].decal >= 0)
        SaveSetCarVinyl(carId, v->name, v->lay[0].x, v->lay[0].y,
                        v->lay[0].scale, v->lay[0].rotSteps,
                        v->lay[0].flipH ? 1 : 0);
    else
        SaveSetCarVinyl(carId, "", 0.0f, 0.0f, 0.0f, 0, 0);
}

/* ---- A4 (#31): helpers de la galeria de vinilos ---- */

/* Lista de categorias: [0] = "Todas", luego las unicas del catalogo. */
static int VinCats(char cats[][24], int max)
{
    int n = 1;
    snprintf(cats[0], 24, "Todas");
    for (int i = 0; i < VinylCount() && n < max; i++) {
        const char *c = VinylCatOf(i);
        bool dup = false;
        for (int k = 1; k < n; k++)
            if (strcmp(cats[k], c) == 0) { dup = true; break; }
        if (!dup) snprintf(cats[n++], 24, "%s", c);
    }
    return n;
}

/* Indice global del decal 'sel' dentro de la categoria actual. */
static int VinFiltered(int sel)
{
    char cats[16][24];
    int ncats = VinCats(cats, 16);
    const char *want = (s_vinCat > 0 && s_vinCat < ncats) ? cats[s_vinCat] : NULL;
    int seen = 0;
    for (int i = 0; i < VinylCount(); i++) {
        if (want && strcmp(VinylCatOf(i), want) != 0) continue;
        if (seen == sel) return i;
        seen++;
    }
    return -1;
}

static int VinFilteredCount(void)
{
    char cats[16][24];
    int ncats = VinCats(cats, 16);
    const char *want = (s_vinCat > 0 && s_vinCat < ncats) ? cats[s_vinCat] : NULL;
    int n = 0;
    for (int i = 0; i < VinylCount(); i++)
        if (!want || strcmp(VinylCatOf(i), want) == 0) n++;
    return n;
}

static void TryInstallPerf(int carIndex, int cat)
{
    int inst = GaragePerfStage(carIndex, cat);
    int cand = s_perfCand[cat];
    if (cand == inst) return;
    if (cand > inst) {
        int coste = kPerfPrecio[cat][cand] - kPerfPrecio[cat][inst];
        if (SaveGetMoney() < coste) {
            MsgBad("Dinero insuficiente: faltan %d", coste - SaveGetMoney());
            return;
        }
        SaveAddMoney(-coste);
        AudioSysUiCash();
        Msg("Instalado: %s %s (-%d)", kPerfCat[cat], kPerfEtapa[cat][cand], coste);
    } else {
        Msg("Desmontado: %s vuelve a %s", kPerfCat[cat], kPerfEtapa[cat][cand]);
    }
    SaveSetOptionInt(PerfKey(carIndex, cat), cand);
}

/* Gancho de verificacion headless (uisnap_garage, uisnap_rimcycle): pestana/item
   via 1TH_GARAGE_TAB (0..3) y 1TH_GARAGE_ITEM; re-aplica si el env cambia para
   poder ciclar estados entre pasos de un mismo proceso. */
void GarageApplyDebugEnv(void)
{
    const char *tabEnv = getenv("1TH_GARAGE_TAB");
    if (!tabEnv || tabEnv[0] < '0' || tabEnv[0] >= '0' + GAR_TAB_COUNT) return;
    static int lastTab = -1, lastItem = -1;
    const char *itemEnv = getenv("1TH_GARAGE_ITEM");
    int item = (itemEnv && itemEnv[0]) ? atoi(itemEnv) : -1;
    int tab = tabEnv[0] - '0';
    if (tab == lastTab && item == lastItem) return;
    lastTab = tab;
    lastItem = item;
    s_tab = (GarageTab)tab;
    s_root = false;
    if (item >= 0) s_item = item;
}

static void GarageFreeRimPreview(void);

void UpdateGarageState(GameState *state, ModelSlot *slots, int *curSlot, float dt)
{
    GarageApplyDebugEnv();

    ModelSlot *sl = (*curSlot >= 0) ? &slots[*curSlot] : NULL;
    VinylState *v = (sl && sl->loaded) ? &sl->vinyl : NULL;
    bool vinylEdit = (v && v->editMode);

    if (s_msgClock > 0.0f) s_msgClock -= dt;

    /* Camara orbital: arrastrar con el raton gira alrededor del coche,
       rueda acerca/aleja, C recentra al encuadre de la seccion. En la
       raiz, sin actividad, deriva lenta tipo showroom. */
    {
        float scr = UIGetScale();
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        Rectangle cvr = GarageVinylCanvasRect(v, scr, sw, sh);
        Vector2 mp = GetMousePosition();
        bool overCanvas = vinylEdit && CheckCollisionPointRec(mp, cvr);
        bool dragCanvas = false;
        if (vinylEdit && v->layCount > 0
            && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && overCanvas) {
            VinylLayer *l = &v->lay[v->active];
            l->x = (mp.x - cvr.x) / cvr.width;
            l->y = (mp.y - cvr.y) / cvr.height;
            if (l->x < 0.0f) l->x = 0.0f;
            if (l->x > 1.0f) l->x = 1.0f;
            if (l->y < 0.0f) l->y = 0.0f;
            if (l->y > 1.0f) l->y = 1.0f;
            if (l->decal < 0) l->decal = 0;
            VinylBake(v, &sl->model);
            PersistVinyl(*curSlot, v);
            dragCanvas = true;
            s_idleT = 0.0f;
        }
        if (!dragCanvas
            && (IsMouseButtonDown(MOUSE_BUTTON_LEFT)
                || IsMouseButtonDown(MOUSE_BUTTON_RIGHT))) {
            Vector2 d = GetMouseDelta();
            if (d.x != 0.0f || d.y != 0.0f) {
                s_camYaw -= d.x * 0.006f;
                s_camPitch += d.y * 0.005f;
                if (s_camPitch < -0.10f) s_camPitch = -0.10f;
                if (s_camPitch > 1.25f) s_camPitch = 1.25f;
                s_idleT = 0.0f;
            }
        } else if (s_root && !vinylEdit) {
            s_idleT += dt;
            if (s_idleT > 2.5f) s_camYaw += dt * 0.30f;
        }
        float mw = GetMouseWheelMove();
        if (mw != 0.0f) {
            if (overCanvas && v->layCount > 0) {
                VinylLayer *l = &v->lay[v->active];
                if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_LEFT_SHIFT)) {
                    l->scaleY = (l->scaleY > 0.0f ? l->scaleY : 1.0f)
                                * (mw > 0 ? 1.08f : 1.0f / 1.08f);
                    if (l->scaleY < 0.25f) l->scaleY = 0.25f;
                    if (l->scaleY > 4.0f) l->scaleY = 4.0f;
                } else {
                    l->scale *= (mw > 0) ? 1.08f : 1.0f / 1.08f;
                    if (l->scale < 0.02f) l->scale = 0.02f;
                    if (l->scale > 3.0f) l->scale = 3.0f;
                }
                if (l->decal < 0) l->decal = 0;
                VinylBake(v, &sl->model);
                PersistVinyl(*curSlot, v);
            } else {
                s_camDist *= (mw > 0) ? 0.92f : 1.0f / 0.92f;
                if (s_camDist < 2.2f) s_camDist = 2.2f;
                if (s_camDist > 9.0f) s_camDist = 9.0f;
            }
            s_idleT = 0.0f;
        }
        if (IsKeyPressed(KEY_C)) GarageCamSnap();
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        if (vinylEdit) { v->editMode = false; PersistVinyl(*curSlot, v); return; }
        if (!s_root) {
            s_root = true;
            s_rootSel = (int)s_tab;
            GarageFreeRimPreview();
            GarageCamSnap();
            return;
        }
        /* Salir con un preview de tienda sin comprar: se deshace y vuelve
           lo que estaba guardado para ese coche. */
        if (v != NULL && sl && sl->loaded) {
            bool unpersist = false;
            for (int i = 0; i < v->layCount; i++)
                if (!LayerPersistable(v->lay[i].decal)) { unpersist = true; break; }
            if (unpersist) {
                VinylClearLayers(v);
                VinylBake(v, &sl->model);
                VinylRestore(v, &sl->model, CarIdOf(*curSlot));
                PersistVinyl(*curSlot, v);
            }
        }
        *state = GAME_STATE_MENU;
        GarageFreeRimPreview();
        return;
    }

    if (IsKeyPressed(KEY_TAB)) {
        s_tab = (GarageTab)((s_tab + 1) % GAR_TAB_COUNT);
        s_item = 0;
        s_root = false;
        s_rootSel = (int)s_tab;
        GarageFreeRimPreview();
        GarageCamSnap();
        AudioSysUiNavigate();
    }

    if (s_root) {
        if (IsMenuUpPressed()) {
            s_rootSel = (s_rootSel + GAR_TAB_COUNT - 1) % GAR_TAB_COUNT;
            AudioSysUiNavigate();
        }
        if (IsMenuDownPressed()) {
            s_rootSel = (s_rootSel + 1) % GAR_TAB_COUNT;
            AudioSysUiNavigate();
        }
        if (IsMenuConfirmPressed() && sl && sl->loaded) {
            s_tab = (GarageTab)s_rootSel;
            s_item = 0;
            s_root = false;
            GarageFreeRimPreview();
            GarageCamSnap();
            AudioSysUiNavigate();
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            float scr = UIGetScale();
            Vector2 mp = GetMousePosition();
            for (int i = 0; i < GAR_TAB_COUNT; i++) {
                if (CheckCollisionPointRec(mp, GarageNavRect(i, scr))) {
                    if (s_rootSel == i && sl && sl->loaded) {
                        s_tab = (GarageTab)i;
                        s_item = 0;
                        s_root = false;
                        GarageFreeRimPreview();
                        GarageCamSnap();
                    } else {
                        s_rootSel = i;
                    }
                    AudioSysUiNavigate();
                    break;
                }
            }
        }
    } else if (!vinylEdit) {
        if (IsKeyPressed(KEY_E) && sl && sl->loaded) ModelCycle(slots, curSlot);
        if (IsKeyPressed(KEY_Q) && sl && sl->loaded) ModelCycleBack(slots, curSlot);
        if (IsMenuUpPressed())   s_item--;
        if (IsMenuDownPressed()) s_item++;
        if (s_item < 0) s_item = 0;
        /* Cambiar de seccion con clic en la columna de navegacion. */
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            float scr = UIGetScale();
            Vector2 mp = GetMousePosition();
            for (int i = 0; i < GAR_TAB_COUNT; i++) {
                if (!CheckCollisionPointRec(mp, GarageNavRect(i, scr))) continue;
                if ((int)s_tab != i) {
                    s_tab = (GarageTab)i;
                    s_item = 0;
                    GarageFreeRimPreview();
                    GarageCamSnap();
                    AudioSysUiNavigate();
                }
                break;
            }
        }
    }

    int carIdx = *curSlot;

    if (s_root) return;

    switch (s_tab) {
    case GAR_TAB_RENDIMIENTO: {
        /* Lista GT4: 12 filas planas (cat*4 + etapa); la fila resaltada
           ES el candidato y ENTER lo instala. */
        int nrows = GAR_PERF_COUNT * 4;
        if (s_item >= nrows) s_item = nrows - 1;
        if (!vinylEdit && sl && sl->loaded) {
            int cat = s_item / 4;
            s_perfCand[cat] = s_item % 4;
            if (IsMenuLeftPressed()) {
                s_item = cat * 4 + (s_item % 4 + 3) % 4;
                s_perfCand[cat] = s_item % 4;
                AudioSysUiNavigate();
            }
            if (IsMenuRightPressed()) {
                s_item = cat * 4 + (s_item % 4 + 1) % 4;
                s_perfCand[cat] = s_item % 4;
                AudioSysUiNavigate();
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float scr = UIGetScale();
                Rectangle pn2 = GaragePanelRect(scr, GetScreenWidth(),
                                                GetScreenHeight());
                Vector2 mp = GetMousePosition();
                for (int c = 0; c < GAR_PERF_COUNT; c++) {
                    bool done = false;
                    for (int st = 0; st < 4; st++) {
                        if (!CheckCollisionPointRec(mp,
                                GaragePerfRowRect(c, st, scr, pn2))) continue;
                        int idx = c * 4 + st;
                        if (s_item == idx) TryInstallPerf(carIdx, c);
                        else {
                            s_item = idx;
                            s_perfCand[c] = st;
                            AudioSysUiNavigate();
                        }
                        done = true;
                        break;
                    }
                    if (done) break;
                }
            }
            if (IsMenuConfirmPressed()) TryInstallPerf(carIdx, s_item / 4);
        }
        break;
    }
    case GAR_TAB_CARROCERIA: {
        if (s_item > 6) s_item = 6;
        if (!vinylEdit && sl && sl->loaded) {
            /* Ratón: clic selecciona la fila; sobre la ya seleccionada
               aplica (cambia hacia la derecha). */
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float scr = UIGetScale();
                Rectangle pn2 = GaragePanelRect(scr, GetScreenWidth(),
                                                GetScreenHeight());
                Vector2 mp = GetMousePosition();
                for (int i = 0; i < 7; i++) {
                    if (!CheckCollisionPointRec(mp,
                            GarageBodyRowRect(i, scr, pn2))) continue;
                    if (s_item == i) {
                        if (i <= GAR_ZONE_COUNT - 1) CycleZone(carIdx, i, 1);
                        else if (i == GAR_ZONE_COUNT) TuningCycleSpoiler(sl);
                        else TuningCycleSpoilerColor(sl);
                        PersistVisual(carIdx, sl);
                    } else {
                        s_item = i;
                        AudioSysUiNavigate();
                    }
                    break;
                }
            }
            /* Pintura inteligente de 2 tonos por zona + carroceria. */
            if (s_item <= GAR_ZONE_COUNT - 1
                && (IsMenuLeftPressed() || IsMenuRightPressed()))
                CycleZone(carIdx, s_item, IsMenuRightPressed() ? 1 : -1);
            if (s_item == GAR_ZONE_COUNT && (IsMenuLeftPressed() || IsMenuRightPressed()))
                TuningCycleSpoiler(sl);
            if (s_item == GAR_ZONE_COUNT + 1 && (IsMenuLeftPressed() || IsMenuRightPressed()))
                TuningCycleSpoilerColor(sl);
            if (s_item >= GAR_ZONE_COUNT
                && (IsMenuLeftPressed() || IsMenuRightPressed() || IsMenuConfirmPressed()))
                PersistVisual(carIdx, sl);
        }
        break;
    }
    case GAR_TAB_VINILOS: {
        if (s_item >= 6) s_item = 5;
        if (v && !vinylEdit && sl && sl->loaded) {
            if (VinylCount() <= 0) VinylScan();
            char cats[16][24];
            int ncats = VinCats(cats, 16);
            int nfil = VinFilteredCount();
            VinylClampActive(v);
            bool vinAct = IsMenuConfirmPressed();
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float scr = UIGetScale();
                Rectangle pn2 = GaragePanelRect(scr, GetScreenWidth(),
                                                GetScreenHeight());
                Vector2 mp = GetMousePosition();
                for (int i = 0; i < 6; i++) {
                    if (!CheckCollisionPointRec(mp,
                            GarageVinRowRect(i, scr, pn2))) continue;
                    if (s_item == i && i >= 2) vinAct = true;
                    else if (s_item != i) {
                        s_item = i;
                        AudioSysUiNavigate();
                    }
                    break;
                }
            }
            if (IsMenuLeftPressed() || IsMenuRightPressed()) {
                int dir = IsMenuRightPressed() ? 1 : -1;
                if (s_item == 0) {
                    s_vinCat = (s_vinCat + dir + ncats) % ncats;
                    s_vinSel = 0;
                    AudioSysUiNavigate();
                } else if (s_item == 1 && nfil > 0) {
                    s_vinSel = (s_vinSel + dir + nfil) % nfil;
                    /* Preview en vivo sobre la capa activa (o capa nueva). */
                    int idx = VinFiltered(s_vinSel);
                    if (v->layCount <= 0) VinylAddLayer(v, idx);
                    else v->lay[v->active].decal = idx;
                    if (idx >= 0) {
                        v->lay[v->active].rotSteps = 0;
                        v->lay[v->active].flipH = false;
                    }
                    VinylBake(v, &sl->model);
                    AudioSysUiNavigate();
                }
            }
            if (s_item == 2 && vinAct) {
                /* ANADIR CAPA: compra el decal si hace falta y lo apila. */
                int idx = VinFiltered(s_vinSel);
                if (idx >= 0) {
                    if (!VinylComprado(idx)) {
                        if (VinylComprar(idx)) {
                            AudioSysUiCash();
                            Msg("Comprado: %s (-$%d)", VinylNameOf(idx),
                                VinylPrecio(idx));
                        } else {
                            MsgBad("Dinero insuficiente: faltan %d",
                                   VinylPrecio(idx) - SaveGetMoney());
                            return;
                        }
                    }
                    if (!VinylAddLayer(v, idx)) {
                        MsgBad("Maximo %d capas", VINYL_MAX_LAYERS);
                        break;
                    }
                    VinylBake(v, &sl->model);
                    PersistVinyl(carIdx, v);
                    Msg("Capa %d/%d anadida", v->layCount, VINYL_MAX_LAYERS);
                }
            }
            if (s_item == 3 && vinAct) {
                if (VinylCount() <= 0) VinylScan();
                if (v->layCount <= 0) {
                    int idx = VinFiltered(s_vinSel);
                    VinylAddLayer(v, idx >= 0 ? idx : 0);
                    VinylBake(v, &sl->model);
                }
                v->editMode = true;
                Msg("Editando capa %d/%d (TAB cambia, DEL borra)",
                    v->active + 1, v->layCount);
            }
            if (s_item == 4 && vinAct && v->layCount > 0) {
                VinylRemoveActive(v);
                VinylBake(v, &sl->model);
                PersistVinyl(carIdx, v);
                Msg("Capa quitada (%d restantes)", v->layCount);
            }
            if (s_item == 5 && vinAct && v->layCount > 0) {
                VinylClearLayers(v);
                VinylBake(v, &sl->model);
                PersistVinyl(carIdx, v);
                Msg("Vinilos limpios");
            }
        }
        if (v && vinylEdit && sl && sl->loaded) {
            VinylHandleInput(v, &sl->model);
            /* ENTER en el editor: anadir el decal marcado como capa nueva. */
            if (IsMenuConfirmPressed()) {
                if (VinylCount() <= 0) VinylScan();
                int idx = VinFiltered(s_vinSel);
                if (idx >= 0) {
                    if (!VinylComprado(idx) && !VinylComprar(idx)) {
                        MsgBad("Dinero insuficiente: faltan %d",
                               VinylPrecio(idx) - SaveGetMoney());
                    } else if (VinylAddLayer(v, idx)) {
                        VinylBake(v, &sl->model);
                        PersistVinyl(carIdx, v);
                        Msg("Capa %d/%d anadida", v->layCount, VINYL_MAX_LAYERS);
                    } else {
                        MsgBad("Maximo %d capas", VINYL_MAX_LAYERS);
                    }
                }
            }
            /* Raton: clic en miniaturas de capas y galeria (misma
               geometria que el draw: filas, capas, galeria). */
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float scr = UIGetScale();
                int sw2 = GetScreenWidth(), sh2 = GetScreenHeight();
                Rectangle pn2 = GaragePanelRect(scr, sw2, sh2);
                int px2 = (int)pn2.x, pw2 = (int)pn2.width;
                int ly2 = (int)(pn2.y + (40 + 6 * 26) * scr);
                int gy2 = ly2 + (int)((v->layCount > 0 ? 40 : 0) * scr);
                Vector2 mp = GetMousePosition();
                Rectangle cvr = GarageVinylCanvasRect(v, scr, sw2, sh2);
                if (!CheckCollisionPointRec(mp, cvr)) {
                    bool used = false;
                    for (int i = 0; i < v->layCount; i++) {
                        Rectangle r = GarageVinLayerThumb(i, scr, px2, ly2);
                        if (CheckCollisionPointRec(mp, r)) {
                            v->active = i;
                            used = true;
                            break;
                        }
                    }
                    if (!used) {
                        if (VinylCount() <= 0) VinylScan();
                        int nf2 = VinFilteredCount();
                        for (int k = 0; k < nf2 && k < 8; k++) {
                            Rectangle r = GarageVinGalThumb(k, scr, px2, gy2, pw2);
                            if (!CheckCollisionPointRec(mp, r)) continue;
                            int gi = VinFiltered(k);
                            if (gi >= 0 && v->layCount > 0) {
                                v->lay[v->active].decal = gi;
                                v->lay[v->active].rotSteps = 0;
                                v->lay[v->active].flipH = false;
                                VinylBake(v, &sl->model);
                                PersistVinyl(carIdx, v);
                            }
                            break;
                        }
                    }
                }
            }
            PersistVinyl(carIdx, v);
        }
        break;
    }
    case GAR_TAB_RINES: {
        int rimN = ModelRimStyleCount();
        int lastItem = TUNING_WHEELSET_COUNT + 1 + rimN;   /* "llantas de otro coche" */
        int whColItem = lastItem + 1;                      /* color de rines */
        if (s_item > whColItem) s_item = whColItem;
        s_wsetSel = (s_item <= TUNING_WHEELSET_COUNT) ? s_item : 0;
        if (!vinylEdit && sl && sl->loaded) {
            bool act = IsMenuConfirmPressed();
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float scr = UIGetScale();
                Rectangle pn2 = GaragePanelRect(scr, GetScreenWidth(),
                                                GetScreenHeight());
                Vector2 mp = GetMousePosition();
                for (int i = 0; i <= whColItem; i++) {
                    if (!CheckCollisionPointRec(mp,
                            GarageRimRowRect(i, scr, pn2))) continue;
                    if (s_item == i && i < lastItem) act = true;
                    else if (s_item != i) {
                        s_item = i;
                        s_wsetSel = (i <= TUNING_WHEELSET_COUNT) ? i : 0;
                        AudioSysUiNavigate();
                    }
                    break;
                }
            }
            /* A5 (#26): llantas montadas desde otro coche del catalogo. */
            if (s_item == lastItem
                && (IsMenuLeftPressed() || IsMenuRightPressed()))
                CycleWheelFrom(carIdx, IsMenuRightPressed() ? 1 : -1);
            /* Color del rin por repintado del albedo (el neumatico se
               conserva); fallback a color plano por region. */
            if (s_item == whColItem
                && (IsMenuLeftPressed() || IsMenuRightPressed()))
                CycleZone(carIdx, GAR_ZONE_WHEEL,
                          IsMenuRightPressed() ? 1 : -1);
            if (act && s_item < lastItem) {
                int idx = s_item;
                if (GarageWsetOwned(carIdx, idx)) {
                    if (!TuningApplyWheelSet(sl, idx)) {
                        MsgBad("No se pudo montar el rin");
                        break;
                    }
                    PersistVisual(carIdx, sl);
                    Msg("Montadas las llantas %s", TuningWheelName(idx));
                } else {
                    int precio = GarageWsetPrecio(idx);
                    if (SaveGetMoney() < precio) {
                        MsgBad("Dinero insuficiente: faltan %d",
                               precio - SaveGetMoney());
                    } else {
                        SaveAddMoney(-precio);
                        AudioSysUiCash();
                        SaveSetOptionInt(WsetOwnKey(carIdx, idx), 1);
                        if (!TuningApplyWheelSet(sl, idx)) {
                            MsgBad("No se pudo montar el rin");
                            break;
                        }
                        PersistVisual(carIdx, sl);
                        Msg("Compradas las llantas %s (-%d)",
                            TuningWheelName(idx), precio);
                    }
                }
            }
        }
        break;
    }
    default: break;
    }
}

/* A9: preview 3D del rin procedural bajo el cursor (pestana RINES). */
static Model s_rimPrev = { 0 };
static int s_rimPrevStyle = -1;
static Color s_rimPrevTint = { 0, 0, 0, 0 };
static int s_rimPrevGen = 0;

int GarageRimPreviewStyle(void) { return s_rimPrevStyle; }
int GarageRimPreviewGen(void) { return s_rimPrevGen; }
int GarageDebugTab(void) { return (int)s_tab; }
int GarageDebugItem(void) { return s_item; }

static void GarageFreeRimPreview(void)
{
    if (s_rimPrevStyle >= 0) UnloadModel(s_rimPrev);
    s_rimPrev = (Model){ 0 };
    s_rimPrevStyle = -1;
    s_rimPrevTint = (Color){ 0, 0, 0, 0 };
}

static void DrawRimPreview(const ModelSlot *slots, int curSlot)
{
    int rimN = ModelRimStyleCount();
    if (s_tab != GAR_TAB_RINES || rimN <= 0) { GarageFreeRimPreview(); return; }
    int first = TUNING_WHEELSET_COUNT + 1;
    if (s_item < first || s_item >= first + rimN)
    {
        GarageFreeRimPreview();
        return;
    }
    int style = s_item - first;
    Color tint = (curSlot >= 0 && slots[curSlot].loaded) ? slots[curSlot].tint
                                                         : WHITE;
    if (style != s_rimPrevStyle || s_rimPrevTint.r != tint.r
        || s_rimPrevTint.g != tint.g || s_rimPrevTint.b != tint.b
        || s_rimPrevTint.a != tint.a) {
        Model m;
        if (ModelRimMake(style, 0.66f, 0.30f, tint, &m)) {
            GarageFreeRimPreview();
            s_rimPrev = m;
            s_rimPrevStyle = style;
            s_rimPrevTint = tint;
            s_rimPrevGen++;
        }
    }
    if (s_rimPrevStyle < 0) return;
    rlPushMatrix();
    rlTranslatef(2.35f, 0.9f, 0.0f);
    rlRotatef(30.0f, 0.0f, 1.0f, 0.0f);
    rlRotatef((float)(GetTime() * 70.0), 1.0f, 0.0f, 0.0f);
    DrawModel(s_rimPrev, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    rlPopMatrix();
}

void DrawGarageScene(const ModelSlot *slots, int curSlot)
{
    /* Camara orbital de la renovacion: posicion derivada de
       yaw/pitch/distancia alrededor del coche (target fijo). En una
       seccion, el encuadre se desplaza para centrar el coche en la zona
       libre entre la columna de navegacion y el panel (como el showroom
       de NFSU2). */
    Camera3D cam = { 0 };
    cam.target = (Vector3){ 0.0f, 0.55f, 0.0f };
    cam.position.x = cam.target.x + cosf(s_camPitch) * sinf(s_camYaw) * s_camDist;
    cam.position.y = cam.target.y + sinf(s_camPitch) * s_camDist;
    cam.position.z = cam.target.z + cosf(s_camPitch) * cosf(s_camYaw) * s_camDist;
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    if (!s_root) {
        Vector3 fwd = { cam.target.x - cam.position.x,
                        cam.target.y - cam.position.y,
                        cam.target.z - cam.position.z };
        Vector3 right = { fwd.z, 0.0f, -fwd.x };
        float len = sqrtf(right.x * right.x + right.z * right.z);
        if (len > 0.0001f) {
            right.x /= len; right.z /= len;
            float shift = 0.46f * (s_camDist / 5.4f);
            cam.position.x += right.x * shift;
            cam.position.z += right.z * shift;
            cam.target.x += right.x * shift;
            cam.target.z += right.z * shift;
        }
    }
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 24, 24 }, (Color){ 26, 26, 32, 255 });
    DrawGrid(24, 1.0f);
    if (curSlot >= 0 && slots[curSlot].loaded) {
        const ModelSlot *sl = &slots[curSlot];
        rlPushMatrix();
        rlTranslatef(0.0f, 0.55f, 0.0f);
        rlRotatef(s_yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(sl->scale, sl->scale, sl->scale);
        ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
        ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f);
        TuningDraw(sl);
        rlPopMatrix();
    } else {
        ModelDrawPlaceholder((Color){ 120, 126, 138, 255 });
    }
    DrawRimPreview(slots, curSlot);
    EndMode3D();
}

static void DrawMoneyTag(float s, int x, int y)
{
    /* Juice de gasto: al variar el dinero en el taller, un flotante
       "- $ N" naranja / "+ $ N" lima junto a la etiqueta (espejo del
       flotante del HUD de carrera). */
    static int lastMoney = -1;
    static int delta = 0;
    static float flashT = 0.0f;
    int money = SaveGetMoney();
    if (lastMoney >= 0 && money != lastMoney && flashT <= 0.0f) {
        delta = money - lastMoney;
        flashT = 0.9f;
    }
    lastMoney = money;

    char buf[48];
    snprintf(buf, sizeof(buf), "$ %d", money);
    int w = UIMeasureText(buf, (int)(20 * s));
    DrawRectangle(x - w - (int)(24 * s), y, w + (int)(18 * s), (int)(30 * s),
                  Fade(BLACK, 0.6f));
    UIText(buf, x - w - (int)(14 * s), y + (int)(5 * s), (int)(20 * s), UI_ACCENT);

    if (flashT > 0.0f) {
        float t = 1.0f - flashT / 0.9f;
        unsigned char a = (unsigned char)(255.0f * (1.0f - t));
        Color c = delta < 0 ? ORANGE : LIME;
        c.a = a;
        char fb[32];
        snprintf(fb, sizeof(fb), "%s $ %d", delta < 0 ? "-" : "+",
                 delta < 0 ? -delta : delta);
        int fw = UIMeasureText(fb, (int)(15 * s));
        UIText(fb, x - w - (int)(24 * s) - fw - (int)(8 * s),
               y + (int)(8 * s) - (int)(16 * s * t), (int)(15 * s), c);
        flashT -= GetFrameTime();
    }
}

static void DrawStatsPanel(float s, int x, int y, int pw, int carIdx)
{
    const CarBuild *b = PartsBuildFor(carIdx);
    if (!b) return;
    CarSpec inst, cand;
    PartsCompose(&inst, b);
    cand = inst;
    GarageApplyPerf(carIdx, &inst);
    cand = inst;
    if (s_tab == GAR_TAB_RENDIMIENTO) {
        /* s_item es una fila plana (cat*4 + etapa) desde la renovacion. */
        int cat = (s_item >= 0 && s_item < GAR_PERF_COUNT * 4) ? s_item / 4 : 0;
        int c = s_perfCand[cat];
        if (cat == GAR_PERF_MOTOR) {
            cand.maxTorque *= kMotorTorque[c];
            cand.redline += kMotorRedline[c];
            cand.mass += kMotorMasa[c];
        } else if (cat == GAR_PERF_NEUMATICOS) {
            cand.tireD *= kTireGrip[c];
        } else {
            cand.brakeForce *= kBrakeForce[c];
            cand.handbrakeForce *= kBrakeHand[c];
        }
    }

    float hpInst = (float)PartsPowerHp(b)
                 * kMotorTorque[GaragePerfStage(carIdx, GAR_PERF_MOTOR)];
    float hpCand = hpInst * (cand.maxTorque / inst.maxTorque);

    int ph = (int)(160 * s);
    DrawRectangle(x - pw, y, pw, ph, Fade(BLACK, 0.62f));
    DrawRectangleLinesEx((Rectangle){ (float)(x - pw), (float)y,
                          (float)pw, (float)ph }, 1.5f, Fade(UI_ACCENT, 0.8f));
    int dx = x - pw + (int)(12 * s), dy = y + (int)(10 * s);
    UIText("RENDIMIENTO", dx, dy, (int)(15 * s), UI_ACCENT);
    dy += (int)(26 * s);
    char line[96];
    snprintf(line, sizeof(line), "Potencia  %d -> %d CV", (int)hpInst, (int)hpCand);
    UIText(line, dx, dy, (int)(13 * s), hpCand > hpInst ? LIME : RAYWHITE);
    dy += (int)(22 * s);
    snprintf(line, sizeof(line), "Masa      %.0f -> %.0f kg", inst.mass, cand.mass);
    UIText(line, dx, dy, (int)(13 * s),
           cand.mass < inst.mass ? LIME : (cand.mass > inst.mass ? ORANGE : RAYWHITE));
    dy += (int)(22 * s);
    snprintf(line, sizeof(line), "Agarre    %.2f -> %.2f", inst.tireD, cand.tireD);
    UIText(line, dx, dy, (int)(13 * s),
           cand.tireD > inst.tireD ? LIME : RAYWHITE);
    dy += (int)(22 * s);
    snprintf(line, sizeof(line), "Frenada   %.1f -> %.1f", inst.brakeForce, cand.brakeForce);
    UIText(line, dx, dy, (int)(13 * s),
           cand.brakeForce > inst.brakeForce ? LIME : RAYWHITE);
    dy += (int)(22 * s);
    snprintf(line, sizeof(line), "RPM corte %.0f -> %.0f", inst.redline, cand.redline);
    UIText(line, dx, dy, (int)(13 * s),
           cand.redline > inst.redline ? LIME : RAYWHITE);
}

/* Editor de vinilos (renovacion): lienzo UV de la carroceria a la
   izquierda (arrastrar con el raton mueve la capa activa) + panel de
   capas/galeria/herramientas a la derecha. */
static Texture2D GarageVinylCanvasTex(const ModelSlot *sl)
{
    if (!sl->loaded || sl->vinyl.bodyMat < 0
        || sl->vinyl.bodyMat >= sl->model.materialCount)
        return (Texture2D){ 0 };
    return sl->model.materials[sl->vinyl.bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
}

static void DrawVinylEditor(int carIdx, const ModelSlot *slots,
                            const VinylState *v, float s, int sw, int sh,
                            int px, int py, int pw, int ph)
{
    const ModelSlot *sl = &slots[carIdx];

    Rectangle cvr = GarageVinylCanvasRect(v, s, sw, sh);
    DrawRectangleRec(cvr, Fade(BLACK, 0.62f));
    Texture2D t = GarageVinylCanvasTex(sl);
    if (t.id != 0)
        DrawTexturePro(t, (Rectangle){ 0, 0, (float)t.width, (float)t.height },
                       cvr, (Vector2){ 0, 0 }, 0.0f, WHITE);
    if (v->layCount > 0) {
        const VinylLayer *l = &v->lay[v->active];
        Texture2D dt = VinylGetTexture(l->decal);
        float asp = (dt.height > 0 && dt.width > 0)
                        ? (float)dt.height / (float)dt.width : 0.5f;
        float dwS = l->scale * cvr.width;
        float dhS = dwS * asp * ((l->scaleY > 0.0f) ? l->scaleY : 1.0f);
        Rectangle lr = { cvr.x + l->x * cvr.width - dwS * 0.5f,
                         cvr.y + l->y * cvr.height - dhS * 0.5f, dwS, dhS };
        DrawRectangleLinesEx(lr, 2.0f, UI_ACCENT);
    }
    DrawRectangleLinesEx(cvr, 1.5f, Fade(UI_ACCENT_DIM, 0.9f));
    char lb[96];
    snprintf(lb, sizeof(lb), "LIENZO UV  capa %d/%d%s",
             v->active + 1, v->layCount > 0 ? v->layCount : 1,
             (v->layCount > 0 && v->lay[v->active].flipH) ? "  [espejo]" : "");
    UIText(lb, (int)cvr.x, (int)(cvr.y - 18.0f * s), (int)(12 * s), LIGHTGRAY);

    DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
    DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                         1.5f, Fade(UI_ACCENT_DIM, 0.9f));
    UIText("EDITOR DE VINILOS", px + (int)(12 * s), py + (int)(8 * s),
           (int)(13 * s), UI_ACCENT);

    UIText("CAPAS (clic: elegir activa)", px + (int)(12 * s), py + (int)(30 * s),
           (int)(10 * s), LIGHTGRAY);
    for (int i = 0; i < v->layCount && i < VINYL_MAX_LAYERS; i++) {
        Rectangle r = GarageVinLayerThumb(i, s, px, py + (int)(44 * s));
        bool act = (i == v->active);
        DrawRectangleRec(r, act ? Fade(UI_ACCENT, 0.9f) : Fade(BLACK, 0.5f));
        if (v->lay[i].decal >= 0) {
            Texture2D lt = VinylGetTexture(v->lay[i].decal);
            if (lt.id != 0)
                DrawTexturePro(lt,
                               (Rectangle){ 0, 0, (float)lt.width, (float)lt.height },
                               r, (Vector2){ 0, 0 }, 0.0f,
                               v->lay[i].flipH ? Fade(WHITE, 0.55f) : WHITE);
        }
        char nb[8];
        snprintf(nb, sizeof(nb), "%d", i + 1);
        UIText(nb, (int)r.x + (int)(2 * s), (int)r.y + (int)(1 * s), (int)(10 * s),
               act ? BLACK : Fade(WHITE, 0.7f));
    }

    int gy = py + (int)(78 * s);
    UIText("GALERIA (clic: decal de la capa activa)", px + (int)(12 * s), gy,
           (int)(10 * s), LIGHTGRAY);
    gy += (int)(12 * s);
    if (VinylCount() <= 0) VinylScan();
    int nfil = VinFilteredCount();
    for (int k = 0; k < nfil && k < 8; k++) {
        int gi = VinFiltered(k);
        if (gi < 0) continue;
        Rectangle r = GarageVinGalThumb(k, s, px, gy, pw);
        bool cur = (v->layCount > 0 && v->lay[v->active].decal == gi);
        DrawRectangleRec(r, cur ? Fade(UI_ACCENT, 0.85f) : Fade(BLACK, 0.5f));
        Texture2D gt = VinylGetTexture(gi);
        if (gt.id != 0)
            DrawTexturePro(gt, (Rectangle){ 0, 0, (float)gt.width, (float)gt.height },
                           r, (Vector2){ 0, 0 }, 0.0f, WHITE);
        if (VinylEsTienda(gi) && !VinylComprado(gi))
            UIText("$", (int)(r.x + r.width) - (int)(12 * s), (int)r.y + (int)(2 * s),
                   (int)(11 * s), UI_ACCENT);
    }

    int ty = py + ph - (int)(148 * s);
    UIText("HERRAMIENTAS", px + (int)(12 * s), ty, (int)(11 * s), UI_ACCENT);
    const char *rows[5] = {
        "Mover: arrastrar en el lienzo",
        "Escala: rueda   Alto (deformar): CTRL+rueda / G-H",
        "Rotar 90: R   Espejo: F",
        "Quitar capa: DEL/X   Capa activa: TAB",
        "ENTER: anadir como capa nueva   ESC: terminar",
    };
    int ry = ty + (int)(18 * s);
    for (int i = 0; i < 5; i++) {
        UIText(rows[i], px + (int)(12 * s), ry, (int)(10 * s), Fade(SKYBLUE, 0.95f));
        ry += (int)(20 * s);
    }
    if (VinylCount() <= 0)
        UIText("sin PNGs: ponlos en vinilos/ o VINYL_DIR",
               px + (int)(12 * s), ry, (int)(10 * s), ORANGE);
}

void DrawGarageOverlay(int curSlot, const ModelSlot *slots)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    /* Soporte de verificacion (como 1TH_AUTOPLAY en main.c): pestana/item
       para herramientas uisnap headless. */
    GarageApplyDebugEnv();

    int carIdx = curSlot;
    char carName[96] = "(sin coche)";
    if (carIdx >= 0 && slots[carIdx].loaded) {
        const char *disp = ModelDisplayName(carIdx);
        if (disp) snprintf(carName, sizeof(carName), "%s", disp);
        else {
            const char *p = ModelPathOf(carIdx);
            const char *base = p ? strrchr(p, '/') : NULL;
            base = base ? base + 1 : p;
            snprintf(carName, sizeof(carName), "%s", base ? base : "?");
            char *dot = strrchr(carName, '.');
            if (dot) *dot = '\0';
        }
    }

    /* Franja superior fina: titulo + coche + dinero. Sin tabs: la
       navegacion por secciones vive en la columna izquierda (Tune Shop
       de GT4), que se ve en TODOS los estados. */
    DrawRectangle(0, 0, sw, (int)(GAR_TOP_H * s), Fade(BLACK, 0.72f));
    DrawRectangle(0, (int)(GAR_TOP_H * s), sw, 1, Fade(UI_ACCENT, 0.35f));
    UITextTech("TALLER", (int)(14 * s), (int)(3 * s), (int)(26 * s), UI_ACCENT);
    UIText(carName, (int)(128 * s), (int)(11 * s), (int)(13 * s), LIGHTGRAY);
    DrawMoneyTag(s, sw - (int)(10 * s), (int)(3 * s));

    /* Columna de navegacion (siempre visible): nombre, descripcion y
       valor actual de cada seccion. */
    int instW = (carIdx >= 0 && slots[carIdx].loaded)
              ? slots[carIdx].tuning.wheelSet : 0;
    char val[GAR_TAB_COUNT][96];
    if (carIdx >= 0 && slots[carIdx].loaded) {
        snprintf(val[0], sizeof(val[0]), "Motor E%d  Neu E%d  Fre E%d",
                 GaragePerfStage(carIdx, 0), GaragePerfStage(carIdx, 1),
                 GaragePerfStage(carIdx, 2));
        snprintf(val[1], sizeof(val[1]), "%s", PaintName(ZoneGet(carIdx, 0)));
        snprintf(val[2], sizeof(val[2]), "%d capa%s",
                 slots[carIdx].vinyl.layCount,
                 slots[carIdx].vinyl.layCount == 1 ? "" : "s");
        snprintf(val[3], sizeof(val[3]), "%s", TuningWheelName(instW));
    } else {
        for (int i = 0; i < GAR_TAB_COUNT; i++)
            snprintf(val[i], sizeof(val[i]), "-");
    }
    for (int i = 0; i < GAR_TAB_COUNT; i++) {
        Rectangle r = GarageNavRect(i, s);
        bool act = !s_root && (i == (int)s_tab);
        bool sel = s_root ? (i == s_rootSel) : act;
        DrawRectangleRec(r, Fade(BLACK, 0.52f));
        if (sel) DrawRectangleRec(r, Fade(UI_ACCENT, act ? 0.16f : 0.10f));
        if (sel) DrawRectangle((int)r.x, (int)r.y, (int)(3 * s),
                               (int)r.height, UI_ACCENT);
        DrawRectangleLinesEx(r, 1.0f,
                             sel ? Fade(UI_ACCENT, 0.55f) : Fade(WHITE, 0.14f));
        UIText(kRootNames[i], (int)r.x + (int)(12 * s), (int)r.y + (int)(5 * s),
               (int)(17 * s), sel ? UI_ACCENT : RAYWHITE);
        UIText(kRootDesc[i], (int)r.x + (int)(12 * s), (int)r.y + (int)(26 * s),
               (int)(10 * s), LIGHTGRAY);
        UIText(val[i], (int)r.x + (int)(12 * s), (int)r.y + (int)(41 * s),
               (int)(10 * s), Fade(UI_ACCENT, 0.80f));
    }

    /* Ficha de rendimiento bajo la columna (usa el espacio vacio y da
       contexto en cualquier estado, raiz incluida). */
    if (carIdx >= 0 && slots[carIdx].loaded)
        DrawStatsPanel(s,
                       (int)((GAR_NAV_X + GAR_NAV_W) * s),
                       sh - (int)((GAR_BOT_H + 8) * s) - (int)(160 * s),
                       (int)(GAR_NAV_W * s), carIdx);

    /* Franja inferior: hints contextuales. */
    const char *hint = s_root
        ? "ENTER/clic: entrar a la seccion   E/Q: coche   raton: orbitar   C: recentrar"
        : (s_tab == GAR_TAB_RENDIMIENTO
            ? "Fila = etapa candidata   IZQ/DER: elegir   ENTER/clic 2x: instalar"
            : (s_tab == GAR_TAB_CARROCERIA
                ? "IZQ/DER: cambiar   clic 2x: aplicar   (gratis)"
                : (s_tab == GAR_TAB_VINILOS
                    ? "ENTER: anadir/editar capas   TAB: capa   DEL: borrar   raton: lienzo y galeria"
                    : "ENTER/clic 2x: comprar y montar   IZQ/DER: fuente y color")));
    DrawRectangle(0, sh - (int)(GAR_BOT_H * s), sw, (int)(GAR_BOT_H * s),
                  Fade(BLACK, 0.65f));
    UIText(hint, (int)(14 * s), sh - (int)(21 * s), (int)(13 * s),
           Fade(WHITE, 0.80f));
    const char *esc = s_root ? "ESC: menu" : "ESC: atras   TAB: seccion";
    UIText(esc, sw - (int)(14 * s) - UIMeasureText(esc, (int)(13 * s)),
           sh - (int)(21 * s), (int)(13 * s), Fade(GRAY, 0.9f));

    if (s_msgClock > 0.0f) {
        Color c = s_msgBad ? ORANGE : LIME;
        int w = UIMeasureText(s_msg, (int)(15 * s));
        DrawRectangle(sw / 2 - w / 2 - (int)(10 * s), sh - (int)(66 * s),
                      w + (int)(20 * s), (int)(24 * s), Fade(BLACK, 0.7f));
        UIText(s_msg, sw / 2 - w / 2, sh - (int)(62 * s), (int)(15 * s), c);
    }

    if (s_root) return;

    Rectangle pn = GaragePanelRect(s, sw, sh);
    int px = (int)pn.x, py = (int)pn.y;
    int pw = (int)pn.width, ph = (int)pn.height;
    DrawRectangleRec(pn, Fade(BLACK, 0.60f));
    DrawRectangleLinesEx(pn, 1.5f, Fade(UI_ACCENT_DIM, 0.9f));
    DrawRectangle(px, py, pw, (int)(30 * s), Fade(UI_ACCENT, 0.10f));
    DrawRectangle(px, py + (int)(30 * s), pw, 1, Fade(UI_ACCENT, 0.35f));
    UITextTech(kTabNames[s_tab], px + (int)(12 * s), py + (int)(3 * s),
               (int)(20 * s), UI_ACCENT);

    int dy = py + (int)(40 * s);
    char line[256];

    if (s_tab == GAR_TAB_RENDIMIENTO) {
        /* Lista de piezas estilo Tune Shop (GT4): cabecera por categoria
           con la etapa montada, y debajo las 4 etapas con precio; la
           fila resaltada es el candidato y ENTER/clic lo instala. */
        for (int c = 0; c < GAR_PERF_COUNT; c++) {
            int inst = GaragePerfStage(carIdx, c);
            snprintf(line, sizeof(line), "%s", kPerfCat[c]);
            UITextTech(line, px + (int)(12 * s), dy, (int)(15 * s),
                       Fade(UI_ACCENT, 0.95f));
            snprintf(line, sizeof(line), "montado: %s",
                     kPerfEtapa[c][inst]);
            UIText(line, px + pw - (int)(12 * s)
                       - UIMeasureText(line, (int)(11 * s)), dy + (int)(3 * s),
                   (int)(11 * s), LIGHTGRAY);
            dy += (int)(24 * s);
            for (int st = 0; st < 4; st++) {
                Rectangle rr = GaragePerfRowRect(c, st, s, pn);
                int idx = c * 4 + st;
                bool sel = (idx == s_item);
                bool mounted = (st == inst);
                if (sel) DrawRectangleRec(rr, Fade(UI_ACCENT, 0.22f));
                else if (mounted) DrawRectangleRec(rr, Fade(WHITE, 0.05f));
                UIText(kPerfEtapa[c][st], (int)rr.x + (int)(14 * s),
                       (int)rr.y + (int)(4 * s), (int)(13 * s),
                       mounted ? Fade(RAYWHITE, 0.55f)
                               : (sel ? RAYWHITE : LIGHTGRAY));
                const char *tag = mounted ? "MONTADO"
                                : (st < inst ? "desmontar (gratis)"
                                             : TextFormat("$ %d",
                                 kPerfPrecio[c][st] - kPerfPrecio[c][inst]));
                int tw = UIMeasureText(tag, (int)(11 * s));
                Color tc = mounted ? Fade(GRAY, 0.8f)
                         : (st < inst ? SKYBLUE
                         : (SaveGetMoney() >= kPerfPrecio[c][st]
                                              - kPerfPrecio[c][inst]
                                               ? LIME : ORANGE));
                UIText(tag, (int)rr.x + (int)rr.width - tw - (int)(10 * s),
                       (int)rr.y + (int)(6 * s), (int)(11 * s), tc);
                if (sel) UIText(">", (int)rr.x + (int)(2 * s),
                                (int)rr.y + (int)(4 * s), (int)(13 * s),
                                UI_ACCENT);
            }
            dy += (int)(4 * 22 + 6) * (int)s;
        }
    } else if (s_tab == GAR_TAB_CARROCERIA) {
        const char *items[7] = {
            kZoneNames[0], kZoneNames[1], kZoneNames[2], kZoneNames[3],
            kZoneNames[4], "Aleron", "Color del aleron",
        };
        char vals[7][64];
        if (carIdx >= 0 && slots[carIdx].loaded) {
            const ModelSlot *sl = &slots[carIdx];
            for (int i = 0; i < GAR_ZONE_COUNT; i++)
                snprintf(vals[i], sizeof(vals[i]), "%s",
                         PaintName(ZoneGet(carIdx, i)));
            snprintf(vals[5], sizeof(vals[5]), "%s", TuningSpoilerName(sl->tuning.spoiler));
            snprintf(vals[6], sizeof(vals[6]), "%s",
                     TuningSpoilerColorName(sl->tuning.colorIdx));
        } else {
            for (int i = 0; i < 7; i++) snprintf(vals[i], sizeof(vals[i]), "-");
        }
        for (int i = 0; i < 7; i++) {
            Rectangle rr = GarageBodyRowRect(i, s, pn);
            bool sel = (i == s_item);
            if (sel) DrawRectangleRec(rr, Fade(UI_ACCENT, 0.22f));
            if (i < GAR_ZONE_COUNT) {
                Color sw = PaintColor(ZoneGet(carIdx, i));
                DrawRectangle((int)rr.x + (int)(12 * s),
                              (int)rr.y + (int)(6 * s), (int)(14 * s),
                              (int)(14 * s), sw);
                DrawRectangleLinesEx((Rectangle){ rr.x + 12 * s,
                                      rr.y + 6 * s, 14 * s, 14 * s },
                                      1.0f, Fade(BLACK, 0.6f));
                UIText(items[i], (int)rr.x + (int)(34 * s),
                       (int)rr.y + (int)(5 * s), (int)(14 * s),
                       sel ? UI_ACCENT : RAYWHITE);
            } else {
                UIText(items[i], (int)rr.x + (int)(14 * s),
                       (int)rr.y + (int)(5 * s), (int)(14 * s),
                       sel ? UI_ACCENT : RAYWHITE);
            }
            int vw2 = UIMeasureText(vals[i], (int)(12 * s));
            UIText(vals[i], (int)rr.x + (int)rr.width - vw2 - (int)(10 * s),
                   (int)rr.y + (int)(6 * s), (int)(12 * s),
                   sel ? UI_ACCENT : Fade(RAYWHITE, 0.85f));
            if (sel) UIText(">", (int)rr.x + (int)(2 * s),
                            (int)rr.y + (int)(5 * s), (int)(14 * s),
                            UI_ACCENT);
            dy += (int)(26 * s);
        }
    } else if (s_tab == GAR_TAB_VINILOS) {
        const VinylState *v = (carIdx >= 0 && slots[carIdx].loaded)
                            ? &slots[carIdx].vinyl : NULL;
        if (VinylCount() <= 0) VinylScan();
        char cats[16][24];
        int ncats = VinCats(cats, 16);
        if (s_vinCat >= ncats) s_vinCat = 0;
        int nfil = VinFilteredCount();
        if (s_vinSel >= nfil) s_vinSel = 0;

        if (v && v->editMode) {
            DrawVinylEditor(carIdx, slots, v, s, sw, sh, px, py, pw, ph);
        } else {

        const char *items[6] = { "Categoria", "Decal", "ANADIR CAPA",
                                 "EDITAR CAPAS", "Quitar capa", "Quitar todas" };
        char vals[6][96];
        int idx = VinFiltered(s_vinSel);
        if (v) {
            snprintf(vals[0], sizeof(vals[0]), "%s", cats[s_vinCat]);
            snprintf(vals[1], sizeof(vals[1]), "%s",
                     nfil <= 0 ? "(vacio)"
                               : (idx >= 0 ? VinylNameOf(idx) : "?"));
            if (idx >= 0) {
                if (!VinylEsTienda(idx))
                    snprintf(vals[2], sizeof(vals[2]), "tuyo (gratis)");
                else if (VinylComprado(idx))
                    snprintf(vals[2], sizeof(vals[2]), "COMPRADO - ENTER anade");
                else
                    snprintf(vals[2], sizeof(vals[2]), "$ %d - ENTER compra",
                             VinylPrecio(idx));
            } else {
                snprintf(vals[2], sizeof(vals[2]), "-");
            }
            snprintf(vals[3], sizeof(vals[3]), "%s",
                     v->editMode ? "EDITANDO (ESC termina)" : "pulsar ENTER");
            snprintf(vals[4], sizeof(vals[4]), "%d/%d capas", v->layCount,
                     VINYL_MAX_LAYERS);
            snprintf(vals[5], sizeof(vals[5]), "%s", v->layCount > 0 ? "limpiar" : "-");
        } else {
            for (int i = 0; i < 6; i++) snprintf(vals[i], sizeof(vals[i]), "(sin coche)");
        }
        for (int i = 0; i < 6; i++) {
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(4 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(UI_ACCENT, 0.22f));
            snprintf(line, sizeof(line), "%s%s", sel ? "> " : "  ", items[i]);
            UIText(line, px + (int)(12 * s), dy, (int)(12 * s),
                   sel ? UI_ACCENT : LIGHTGRAY);
            UIText(vals[i], px + pw - (int)(12 * s)
                       - UIMeasureText(vals[i], (int)(11 * s)), dy + (int)(1 * s),
                   (int)(11 * s), Fade(RAYWHITE, 0.85f));
            dy += (int)(26 * s);
        }
        /* Capas apiladas: miniaturas con la activa resaltada. */
        if (v && v->layCount > 0) {
            int lw = (int)(52 * s), lh = (int)(26 * s);
            for (int i = 0; i < v->layCount && i < VINYL_MAX_LAYERS; i++) {
                int lx = px + (int)(12 * s) + i * (lw + (int)(6 * s));
                bool act = (i == v->active);
                DrawRectangle(lx - 2, dy - 2, lw + 4, lh + 4,
                              act ? Fade(UI_ACCENT, 0.9f) : Fade(BLACK, 0.5f));
                if (v->lay[i].decal >= 0) {
                    Texture2D t = VinylGetTexture(v->lay[i].decal);
                    if (t.id != 0)
                        DrawTexturePro(t,
                                       (Rectangle){ 0, 0, (float)t.width, (float)t.height },
                                       (Rectangle){ (float)lx, (float)dy,
                                                    (float)lw, (float)lh },
                                       (Vector2){ 0, 0 }, 0.0f, WHITE);
                }
                char nb[8];
                snprintf(nb, sizeof(nb), "%d", i + 1);
                UIText(nb, lx + (int)(2 * s), dy + (int)(1 * s), (int)(10 * s),
                       act ? BLACK : Fade(WHITE, 0.7f));
            }
            dy += lh + (int)(14 * s);
        }
        /* Galeria: miniaturas de la categoria con el decal marcado.
           La fila hace wrap dentro del panel (pw = 300*s): 7 miniaturas
           de 64+8 px no caben en una sola fila y se salian de pantalla. */
        {
            int gw = (int)(64 * s), gh = (int)(32 * s);
            int perRow = (pw - (int)(24 * s)) / (gw + (int)(8 * s));
            if (perRow < 1) perRow = 1;
            int col = 0, shown = 0;
            for (int k = 0; k < nfil && shown < 7; k++) {
                int gi = VinFiltered(k);
                if (gi < 0) continue;
                int gx = px + (int)(12 * s) + col * (gw + (int)(8 * s));
                Texture2D t = VinylGetTexture(gi);
                bool cur = (k == s_vinSel && s_item <= 2);
                DrawRectangle(gx - 2, dy - 2, gw + 4, gh + 4,
                              cur ? Fade(UI_ACCENT, 0.85f) : Fade(BLACK, 0.5f));
                if (t.id != 0)
                    DrawTexturePro(t,
                                   (Rectangle){ 0, 0, (float)t.width, (float)t.height },
                                   (Rectangle){ (float)gx, (float)dy,
                                                (float)gw, (float)gh },
                                   (Vector2){ 0, 0 }, 0.0f, WHITE);
                if (VinylEsTienda(gi) && !VinylComprado(gi))
                    UIText("$", gx + gw - (int)(12 * s), dy + (int)(2 * s),
                           (int)(11 * s), UI_ACCENT);
                col++;
                shown++;
                if (col >= perRow) { col = 0; dy += gh + (int)(12 * s); }
            }
            if (col > 0) dy += gh + (int)(12 * s);
            if (nfil > 7)
                UIText(TextFormat("+%d mas en la categoria", nfil - 7),
                       px + (int)(12 * s), dy, (int)(10 * s), GRAY);
        }
        if (v && v->editMode) {
            dy += (int)(8 * s);
            UIText("flechas: mover   S/A: escala", px + (int)(12 * s), dy,
                   (int)(11 * s), GRAY);
            dy += (int)(16 * s);
            UIText("R: rotar 90   F: reflejar", px + (int)(12 * s), dy,
                   (int)(11 * s), GRAY);
            dy += (int)(16 * s);
            if (VinylCount() <= 0)
                UIText("sin PNGs: ponlos en vinilos/ o VINYL_DIR",
                       px + (int)(12 * s), dy, (int)(11 * s), ORANGE);
        }
        }
    } else {
        int inst = (carIdx >= 0 && slots[carIdx].loaded)
                 ? slots[carIdx].tuning.wheelSet : 0;
        int rimN = ModelRimStyleCount();
        for (int i = 0; i <= TUNING_WHEELSET_COUNT + 2 + rimN; i++) {
            Rectangle rr = GarageRimRowRect(i, s, pn);
            bool sel = (i == s_item);
            const char *name;
            int precio = -1;
            if (i == 0) name = "Llantas originales";
            else if (i <= TUNING_WHEELSET_COUNT) {
                name = TextFormat("Juego de llantas %d", i);
                precio = kWsetPrecio[i];
            } else if (i == TUNING_WHEELSET_COUNT + 1 + rimN) {
                int src = SaveGetCarWheelFrom(carIdx >= 0 ? CarIdOf(carIdx) : "?");
                name = TextFormat("Llantas de otro coche: %s",
                                  (src > 0 && src < MODEL_COUNT)
                                      ? ModelDisplayName(src) : "originales");
            } else if (i == TUNING_WHEELSET_COUNT + 2 + rimN) {
                name = TextFormat("Color de rines: %s",
                                  (carIdx >= 0 && slots[carIdx].loaded)
                                      ? PaintName(PaintWheelsGet(carIdx)) : "-");
            } else {
                int r = i - (TUNING_WHEELSET_COUNT + 1);
                name = TextFormat("Rin procedural: %s", TuningWheelName(i));
                precio = kRimPrecio[r];
            }
            bool owned = (precio >= 0) && GarageWsetOwned(carIdx, i);
            bool mounted = (i == inst);
            if (sel) DrawRectangleRec(rr, Fade(UI_ACCENT, 0.22f));
            else if (mounted) DrawRectangleRec(rr, Fade(WHITE, 0.05f));
            UIText(name, (int)rr.x + (int)(14 * s), (int)rr.y + (int)(3 * s),
                   (int)(13 * s), sel ? UI_ACCENT
                                      : (mounted ? Fade(RAYWHITE, 0.55f)
                                                 : LIGHTGRAY));
            const char *tag = mounted ? "MONTADO"
                            : (precio < 0 ? "IZQ/DER"
                            : (owned ? "tuyo - ENTER monta"
                                     : TextFormat("$ %d", precio)));
            int tw = UIMeasureText(tag, (int)(11 * s));
            Color tc = mounted ? Fade(GRAY, 0.8f)
                     : (precio < 0 ? SKYBLUE
                     : (owned ? LIME
                     : (SaveGetMoney() >= precio ? LIME : ORANGE)));
            UIText(tag, (int)rr.x + (int)rr.width - tw - (int)(10 * s),
                   (int)rr.y + (int)(4 * s), (int)(11 * s), tc);
            if (sel) UIText(">", (int)rr.x + (int)(2 * s),
                            (int)rr.y + (int)(3 * s), (int)(13 * s),
                            UI_ACCENT);
        }
    }
}
