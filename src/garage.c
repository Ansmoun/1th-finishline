#include "garage.h"
#include "ui_core.h"
#include "input.h"
#include "parts.h"
#include "save.h"
#include "vinyl.h"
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

/* Rines: 8 juegos (0 = originales, gratis). */
static const int kWsetPrecio[TUNING_WHEELSET_COUNT] = {
    0, 350, 420, 500, 560, 640, 720, 800
};

static GarageTab s_tab = GAR_TAB_RENDIMIENTO;
static int s_item = 0;
static int s_perfCand[GAR_PERF_COUNT] = { 0, 0, 0 };
static int s_wsetSel = 0;
static float s_yaw = 0.0f;
static char s_msg[96] = "";
static float s_msgClock = 0.0f;
static bool s_msgBad = false;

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

static void PersistVisual(int carIndex, const ModelSlot *sl)
{
    if (!sl || !sl->loaded) return;
    SaveSetCarTuning(CarIdOf(carIndex), sl->tuning.spoiler,
                     sl->tuning.colorIdx, sl->tuning.wheelSet);
}

static void PersistVinyl(int carIndex, const VinylState *v)
{
    if (!v) return;
    const char *carId = CarIdOf(carIndex);
    if (v->decal < 0) {
        SaveSetCarVinyl(carId, "", 0.0f, 0.0f, 0.0f, 0, 0);
        return;
    }
    SaveSetCarVinyl(carId, v->name, v->x, v->y, v->scale,
                    v->rotSteps, v->flipH ? 1 : 0);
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

void UpdateGarageState(GameState *state, ModelSlot *slots, int *curSlot, float dt)
{
    ModelSlot *sl = (*curSlot >= 0) ? &slots[*curSlot] : NULL;
    VinylState *v = (sl && sl->loaded) ? &sl->vinyl : NULL;
    bool vinylEdit = (v && v->editMode);
    if (!vinylEdit) s_yaw += dt * 0.5f;

    if (s_msgClock > 0.0f) s_msgClock -= dt;

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        if (vinylEdit) { v->editMode = false; PersistVinyl(*curSlot, v); return; }
        *state = GAME_STATE_MENU;
        return;
    }

    if (IsKeyPressed(KEY_TAB)) {
        s_tab = (GarageTab)((s_tab + 1) % GAR_TAB_COUNT);
        s_item = 0;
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
        if (s_item >= 3) s_item = 2;
        if (!vinylEdit && sl && sl->loaded) {
            if (s_item == 0 && (IsMenuLeftPressed() || IsMenuRightPressed()))
                ModelCycleTint(slots, carIdx);
            if (s_item == 1 && (IsMenuLeftPressed() || IsMenuRightPressed()))
                TuningCycleSpoiler(sl);
            if (s_item == 2 && (IsMenuLeftPressed() || IsMenuRightPressed()))
                TuningCycleSpoilerColor(sl);
            if (IsMenuLeftPressed() || IsMenuRightPressed() || IsMenuConfirmPressed())
                PersistVisual(carIdx, sl);
        }
        break;
    }
    case GAR_TAB_VINILOS: {
        if (s_item >= 2) s_item = 1;
        if (v && !vinylEdit && sl && sl->loaded) {
            if (s_item == 0 && (IsMenuLeftPressed() || IsMenuRightPressed())) {
                VinylCycle(v, &sl->model);
                PersistVinyl(carIdx, v);
            }
            if (s_item == 1 && IsMenuConfirmPressed()) {
                if (VinylCount() <= 0) VinylScan();
                v->editMode = true;
            }
        }
        if (v && vinylEdit && sl && sl->loaded) {
            VinylHandleInput(v, &sl->model);
            PersistVinyl(carIdx, v);
        }
        break;
    }
    case GAR_TAB_RINES: {
        if (s_item >= TUNING_WHEELSET_COUNT) s_item = TUNING_WHEELSET_COUNT - 1;
        s_wsetSel = s_item;
        if (!vinylEdit && sl && sl->loaded) {
            if (IsMenuConfirmPressed()) {
                int idx = s_item;
                if (GarageWsetOwned(carIdx, idx)) {
                    sl->tuning.wheelSet = idx;
                    TuningRebakeWheels(sl);
                    PersistVisual(carIdx, sl);
                    Msg("Montadas las llantas %d", idx);
                } else {
                    int precio = kWsetPrecio[idx];
                    if (SaveGetMoney() < precio) {
                        MsgBad("Dinero insuficiente: faltan %d",
                               precio - SaveGetMoney());
                    } else {
                        SaveAddMoney(-precio);
                        AudioSysUiCash();
                        SaveSetOptionInt(WsetOwnKey(carIdx, idx), 1);
                        sl->tuning.wheelSet = idx;
                        TuningRebakeWheels(sl);
                        PersistVisual(carIdx, sl);
                        Msg("Compradas las llantas %d (-%d)", idx, precio);
                    }
                }
            }
        }
        break;
    }
    default: break;
    }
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
        DrawCube((Vector3){ 0, 0.55f, 0 }, 1.8f, 0.7f, 4.0f, GRAY);
    }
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
    UIText(buf, x - w - (int)(14 * s), y + (int)(5 * s), (int)(20 * s), GOLD);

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
                          (float)pw, (float)ph }, 1.5f, Fade(GOLD, 0.8f));
    int dx = x - pw + (int)(12 * s), dy = y + (int)(10 * s);
    UIText("RENDIMIENTO", dx, dy, (int)(15 * s), GOLD);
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

    /* Soporte de verificacion (como 1TH_AUTOPLAY en main.c): fuerza la
       pestaña activa para herramientas uisnap headless. */
    {
        const char *gt = getenv("1TH_GARAGE_TAB");
        if (gt && gt[0]) {
            int ti = atoi(gt);
            if (ti >= 0 && ti < GAR_TAB_COUNT) s_tab = (GarageTab)ti;
        }
    }

    DrawRectangle(0, 0, sw, (int)(44 * s), Fade(BLACK, 0.65f));
    UIText("TALLER", (int)(16 * s), (int)(10 * s), (int)(24 * s), RED);
    DrawMoneyTag(s, sw - (int)(10 * s), (int)(8 * s));

    int tabX = (int)(140 * s);
    for (int i = 0; i < GAR_TAB_COUNT; i++) {
        bool on = (i == (int)s_tab);
        int w = UIMeasureText(kTabNames[i], (int)(16 * s)) + (int)(20 * s);
        DrawRectangle(tabX, (int)(8 * s), w, (int)(28 * s),
                      on ? Fade(RED, 0.8f) : Fade(BLACK, 0.55f));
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
                         1.5f, Fade(RED, 0.8f));

    int dy = py + (int)(12 * s);
    char line[160];

    if (s_tab == GAR_TAB_RENDIMIENTO) {
        for (int i = 0; i < GAR_PERF_COUNT; i++) {
            int inst = GaragePerfStage(carIdx, i);
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(4 * s),
                                   pw - (int)(12 * s), (int)(30 * s), Fade(RED, 0.25f));
            snprintf(line, sizeof(line), "%s", kPerfCat[i]);
            UIText(line, px + (int)(12 * s), dy, (int)(15 * s),
                   sel ? GOLD : LIGHTGRAY);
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
        const char *items[3] = { "Tinte", "Aleron", "Color del aleron" };
        char vals[3][64];
        if (carIdx >= 0 && slots[carIdx].loaded) {
            const ModelSlot *sl = &slots[carIdx];
            snprintf(vals[0], sizeof(vals[0]), "%s", sl->tintName);
            snprintf(vals[1], sizeof(vals[1]), "%s", TuningSpoilerName(sl->tuning.spoiler));
            snprintf(vals[2], sizeof(vals[2]), "%s",
                     TuningSpoilerColorName(sl->tuning.colorIdx));
        } else {
            snprintf(vals[0], sizeof(vals[0]), "-");
            snprintf(vals[1], sizeof(vals[1]), "-");
            snprintf(vals[2], sizeof(vals[2]), "-");
        }
        for (int i = 0; i < 3; i++) {
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(4 * s),
                                   pw - (int)(12 * s), (int)(30 * s), Fade(RED, 0.25f));
            snprintf(line, sizeof(line), "%s%s: %s", sel ? "> " : "  ",
                     items[i], vals[i]);
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? GOLD : LIGHTGRAY);
            dy += (int)(30 * s);
        }
        UIText("IZQ/DER: cambiar   (gratis)",
               px + (int)(12 * s), py + ph - (int)(22 * s), (int)(11 * s),
               Fade(SKYBLUE, 0.9f));
    } else if (s_tab == GAR_TAB_VINILOS) {
        const VinylState *v = (carIdx >= 0 && slots[carIdx].loaded)
                            ? &slots[carIdx].vinyl : NULL;
        const char *items[2] = { "Decal", "Editar en el coche" };
        char vals[2][96];
        if (v) {
            snprintf(vals[0], sizeof(vals[0]), "%s",
                     v->decal >= 0 ? v->name : "(ninguno)");
            snprintf(vals[1], sizeof(vals[1]), "%s",
                     v->editMode ? "EDITANDO (ESC termina)" : "pulsar ENTER");
        } else {
            snprintf(vals[0], sizeof(vals[0]), "(sin coche)");
            snprintf(vals[1], sizeof(vals[1]), "(sin coche)");
        }
        for (int i = 0; i < 2; i++) {
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(4 * s),
                                   pw - (int)(12 * s), (int)(30 * s), Fade(RED, 0.25f));
            snprintf(line, sizeof(line), "%s%s: %s", sel ? "> " : "  ",
                     items[i], vals[i]);
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? GOLD : LIGHTGRAY);
            dy += (int)(30 * s);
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
            UIText("V aqui o en seleccion de coche",
                   px + (int)(12 * s), py + ph - (int)(22 * s), (int)(11 * s),
                   Fade(SKYBLUE, 0.9f));
        }
    } else {
        int inst = (carIdx >= 0 && slots[carIdx].loaded)
                 ? slots[carIdx].tuning.wheelSet : 0;
        for (int i = 0; i < TUNING_WHEELSET_COUNT; i++) {
            bool sel = (i == s_item);
            if (sel) DrawRectangle(px + (int)(6 * s), dy - (int)(3 * s),
                                   pw - (int)(12 * s), (int)(26 * s), Fade(RED, 0.25f));
            bool owned = GarageWsetOwned(carIdx, i);
            snprintf(line, sizeof(line), "%s%s %d%s%s",
                     sel ? "> " : "  ",
                     i == 0 ? "Llantas originales" : "Juego de llantas",
                     i,
                     owned ? " (tuyas)" : TextFormat("  $ %d", kWsetPrecio[i]),
                     inst == i ? "  [montadas]" : "");
            UIText(line, px + (int)(12 * s), dy, (int)(13 * s),
                   sel ? GOLD : (owned ? LIGHTGRAY : Fade(GRAY, 0.9f)));
            dy += (int)(26 * s);
        }
        UIText("ENTER: comprar o montar",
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
