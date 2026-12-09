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
    if (item >= 0) s_item = item;
}

static void GarageFreeRimPreview(void);

void UpdateGarageState(GameState *state, ModelSlot *slots, int *curSlot, float dt)
{
    GarageApplyDebugEnv();

    ModelSlot *sl = (*curSlot >= 0) ? &slots[*curSlot] : NULL;
    VinylState *v = (sl && sl->loaded) ? &sl->vinyl : NULL;
    bool vinylEdit = (v && v->editMode);
    if (!vinylEdit) s_yaw += dt * 0.5f;

    if (s_msgClock > 0.0f) s_msgClock -= dt;

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        if (vinylEdit) { v->editMode = false; PersistVinyl(*curSlot, v); return; }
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
        GarageFreeRimPreview();
        AudioSysUiNavigate();
    }

    if (!vinylEdit) {
        if (IsKeyPressed(KEY_E) && sl && sl->loaded) ModelCycle(slots, curSlot);
        if (IsKeyPressed(KEY_Q) && sl && sl->loaded) ModelCycleBack(slots, curSlot);
        if (IsMenuUpPressed())   s_item--;
        if (IsMenuDownPressed()) s_item++;
        if (s_item < 0) s_item = 0;
    }

    int carIdx = *curSlot;

    switch (s_tab) {
    case GAR_TAB_RENDIMIENTO: {
        if (s_item >= GAR_PERF_COUNT) s_item = GAR_PERF_COUNT - 1;
        if (!vinylEdit && sl && sl->loaded) {
            if (IsMenuLeftPressed())
                s_perfCand[s_item] = (s_perfCand[s_item] + 3) % 4;
            if (IsMenuRightPressed())
                s_perfCand[s_item] = (s_perfCand[s_item] + 1) % 4;
            if (IsMenuConfirmPressed()) TryInstallPerf(carIdx, s_item);
        }
        break;
    }
    case GAR_TAB_CARROCERIA: {
        if (s_item > 6) s_item = 6;
        if (!vinylEdit && sl && sl->loaded) {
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
            if (s_item == 2 && IsMenuConfirmPressed()) {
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
            if (s_item == 3 && IsMenuConfirmPressed()) {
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
            if (s_item == 4 && IsMenuConfirmPressed() && v->layCount > 0) {
                VinylRemoveActive(v);
                VinylBake(v, &sl->model);
                PersistVinyl(carIdx, v);
                Msg("Capa quitada (%d restantes)", v->layCount);
            }
            if (s_item == 5 && IsMenuConfirmPressed() && v->layCount > 0) {
                VinylClearLayers(v);
                VinylBake(v, &sl->model);
                PersistVinyl(carIdx, v);
                Msg("Vinilos limpios");
            }
        }
        if (v && vinylEdit && sl && sl->loaded) {
            VinylHandleInput(v, &sl->model);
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
            if (IsMenuConfirmPressed() && s_item < lastItem) {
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
    Camera3D cam = { { 4.6f, 2.1f, 4.6f }, { 0.0f, 0.55f, 0.0f }, { 0, 1, 0 }, 45.0f, 0 };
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

static void DrawStatsPanel(float s, int x, int y, int carIdx)
{
    const CarBuild *b = PartsBuildFor(carIdx);
    if (!b) return;
    CarSpec inst, cand;
    PartsCompose(&inst, b);
    cand = inst;
    GarageApplyPerf(carIdx, &inst);
    cand = inst;
    if (s_tab == GAR_TAB_RENDIMIENTO) {
        int cat = (s_item >= 0 && s_item < GAR_PERF_COUNT) ? s_item : 0;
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

    int pw = (int)(250 * s), ph = (int)(160 * s);
    DrawRectangle(x - pw, y, pw, ph, Fade(BLACK, 0.55f));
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

void DrawGarageOverlay(int curSlot, const ModelSlot *slots)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    /* Soporte de verificacion (como 1TH_AUTOPLAY en main.c): pestana/item
       para herramientas uisnap headless. */
    GarageApplyDebugEnv();

    DrawRectangle(0, 0, sw, (int)(44 * s), Fade(BLACK, 0.65f));
    UIText("TALLER", (int)(16 * s), (int)(10 * s), (int)(24 * s), UI_ACCENT);
    DrawMoneyTag(s, sw - (int)(10 * s), (int)(8 * s));

    int tabX = (int)(140 * s);
    for (int i = 0; i < GAR_TAB_COUNT; i++) {
        bool on = (i == (int)s_tab);
        int w = UIMeasureText(kTabNames[i], (int)(16 * s)) + (int)(20 * s);
        DrawRectangle(tabX, (int)(8 * s), w, (int)(28 * s),
                      on ? Fade(UI_ACCENT, 0.9f) : Fade(BLACK, 0.55f));
        UIText(kTabNames[i], tabX + (int)(10 * s), (int)(14 * s), (int)(16 * s),
               on ? RAYWHITE : LIGHTGRAY);
        tabX += w + (int)(6 * s);
    }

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
    UIText(carName, (int)(16 * s), (int)(54 * s), (int)(17 * s), RAYWHITE);

    int px = sw - (int)(330 * s), py = (int)(90 * s);
    int pw = (int)(300 * s), ph = (int)(330 * s);
    DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
    DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                         1.5f, Fade(UI_ACCENT_DIM, 0.9f));

    int dy = py + (int)(12 * s);
    char line[256];

    if (s_tab == GAR_TAB_RENDIMIENTO) {
        for (int i = 0; i < GAR_PERF_COUNT; i++) {
            int inst = GaragePerfStage(carIdx, i);
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(4 * s),
                                   pw - (int)(12 * s), (int)(30 * s), Fade(UI_ACCENT, 0.22f));
            snprintf(line, sizeof(line), "%s", kPerfCat[i]);
            UIText(line, px + (int)(12 * s), dy, (int)(15 * s),
                   sel ? UI_ACCENT : LIGHTGRAY);
            dy += (int)(22 * s);
            int cand = s_perfCand[i];
            int coste = (cand > inst)
                      ? kPerfPrecio[i][cand] - kPerfPrecio[i][inst] : 0;
            snprintf(line, sizeof(line), "%s%s -> %s%s",
                     sel ? "> " : "  ",
                     kPerfEtapa[i][inst],
                     kPerfEtapa[i][cand],
                     cand == inst ? " (montado)" : (coste > 0 ? "" : " (desmontar)"));
            UIText(line, px + (int)(12 * s), dy, (int)(12 * s), RAYWHITE);
            dy += (int)(18 * s);
            if (coste > 0) {
                snprintf(line, sizeof(line), "  precio: $ %d %s", coste,
                         SaveGetMoney() < coste ? "(sin dinero)" : "");
                UIText(line, px + (int)(12 * s), dy, (int)(12 * s),
                       SaveGetMoney() < coste ? ORANGE : LIME);
            }
            dy += (int)(26 * s);
        }
        UIText("IZQ/DER: elegir etapa   ENTER: instalar",
               px + (int)(12 * s), py + ph - (int)(22 * s), (int)(11 * s),
               Fade(SKYBLUE, 0.9f));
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
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(4 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(UI_ACCENT, 0.22f));
            snprintf(line, sizeof(line), "%s%s: %s", sel ? "> " : "  ",
                     items[i], vals[i]);
            UIText(line, px + (int)(12 * s), dy, (int)(12 * s),
                   sel ? UI_ACCENT : LIGHTGRAY);
            dy += (int)(26 * s);
        }
        UIText("IZQ/DER: cambiar   (gratis)",
               px + (int)(12 * s), py + ph - (int)(22 * s), (int)(11 * s),
               Fade(SKYBLUE, 0.9f));
    } else if (s_tab == GAR_TAB_VINILOS) {
        const VinylState *v = (carIdx >= 0 && slots[carIdx].loaded)
                            ? &slots[carIdx].vinyl : NULL;
        if (VinylCount() <= 0) VinylScan();
        char cats[16][24];
        int ncats = VinCats(cats, 16);
        if (s_vinCat >= ncats) s_vinCat = 0;
        int nfil = VinFilteredCount();
        if (s_vinSel >= nfil) s_vinSel = 0;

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
        } else {
            UIText("IZQ/DER: elegir   ENTER: comprar/aplicar (preview en el coche)",
                   px + (int)(12 * s), py + ph - (int)(22 * s), (int)(11 * s),
                   Fade(SKYBLUE, 0.9f));
        }
    } else {
        int inst = (carIdx >= 0 && slots[carIdx].loaded)
                 ? slots[carIdx].tuning.wheelSet : 0;
        int rimN = ModelRimStyleCount();
        for (int i = 0; i <= TUNING_WHEELSET_COUNT; i++) {
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(3 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(UI_ACCENT, 0.22f));
            bool owned = GarageWsetOwned(carIdx, i);
            snprintf(line, sizeof(line), "%s%s %d%s%s",
                     sel ? "> " : "  ",
                     i == 0 ? "Llantas originales" : "Juego de llantas",
                     i,
                     owned ? " (tuyas)" : TextFormat("  $ %d", kWsetPrecio[i]),
                     inst == i ? "  [montadas]" : "");
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? UI_ACCENT : (owned ? LIGHTGRAY : Fade(GRAY, 0.9f)));
            dy += (int)(26 * s);
        }
        /* A4: rines procedurales generados por codigo (sin GLB). */
        for (int r = 0; r < rimN; r++) {
            int idx = TUNING_WHEELSET_COUNT + 1 + r;
            bool sel = (idx == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(3 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(UI_ACCENT, 0.22f));
            bool owned = GarageWsetOwned(carIdx, idx);
            snprintf(line, sizeof(line), "%sRin procedural: %s%s%s",
                     sel ? "> " : "  ",
                     TuningWheelName(idx),
                     owned ? " (tuyos)" : TextFormat("  $ %d", kRimPrecio[r]),
                     inst == idx ? "  [montados]" : "");
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? UI_ACCENT : (owned ? LIGHTGRAY : Fade(GRAY, 0.9f)));
            dy += (int)(26 * s);
        }
        /* A5 (#26): selector de llantas desde otro coche del catalogo. */
        {
            bool sel = (s_item == TUNING_WHEELSET_COUNT + 1 + rimN);
            int src = SaveGetCarWheelFrom(carIdx >= 0 ? CarIdOf(carIdx) : "?");
            const char *srcName = (src > 0 && src < MODEL_COUNT)
                                      ? ModelDisplayName(src) : "originales";
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(3 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(UI_ACCENT, 0.22f));
            snprintf(line, sizeof(line), "%sLlantas de otro coche: %s",
                     sel ? "> " : "  ", srcName);
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? UI_ACCENT : LIGHTGRAY);
            dy += (int)(26 * s);
        }
        /* Color del rin por repintado del albedo (el neumatico se conserva). */
        {
            bool sel = (s_item == TUNING_WHEELSET_COUNT + 2 + rimN);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(3 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(UI_ACCENT, 0.22f));
            snprintf(line, sizeof(line), "%sColor de rines: %s",
                     sel ? "> " : "  ",
                     (carIdx >= 0 && slots[carIdx].loaded)
                         ? PaintName(PaintWheelsGet(carIdx)) : "-");
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? UI_ACCENT : LIGHTGRAY);
            dy += (int)(26 * s);
        }
        UIText("ENTER: comprar o montar   IZQ/DER: elegir",
               px + (int)(12 * s), py + ph - (int)(22 * s), (int)(11 * s),
               Fade(SKYBLUE, 0.9f));
    }

    DrawStatsPanel(s, px - (int)(10 * s), py, carIdx);

    if (s_msgClock > 0.0f) {
        Color c = s_msgBad ? ORANGE : LIME;
        int w = UIMeasureText(s_msg, (int)(15 * s));
        DrawRectangle(sw / 2 - w / 2 - (int)(10 * s), sh - (int)(86 * s),
                      w + (int)(20 * s), (int)(24 * s), Fade(BLACK, 0.7f));
        UIText(s_msg, sw / 2 - w / 2, sh - (int)(82 * s), (int)(15 * s), c);
    }

    UIText("TAB: pestana   Q/E: coche   ESC: volver al menu",
           sw / 2 - UIMeasureText("TAB: pestana   Q/E: coche   ESC: volver al menu",
                                  (int)(14 * s)) / 2,
           sh - (int)(40 * s), (int)(14 * s), Fade(WHITE, 0.8f));
}
