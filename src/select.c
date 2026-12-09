#define _POSIX_C_SOURCE 200809L
#include "select.h"
#include "ui_core.h"
#include "input.h"
#include "parts.h"
#include "track.h"
#include "save.h"
#include "vinyl.h"
#include "audio_sys.h"
#include "rival.h"
#include "japon.h"
#include "world.h"
#include "eventos.h"
#include "qrsetup.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define SELECT_TRACK_N 10
#define SELECT_THUMB_W 400.0f
#define SELECT_THUMB_H 220.0f

typedef struct {
    const char *name;
    const char *thumbRel;
    const char *diff;
    const char *data[5];
} TrackCard;

static const TrackCard kCards[SELECT_TRACK_N] = {
    /* U8: longitud de vuelta medida con tools/track_len_probe.c
       (TrackLapLength requiere la pista construida, se fijan los valores) */
    { "ALPINA 1 (TORCS)", "assets/tracks/alpine-1_thumb.png", "Dificultad: MEDIA",
      { "Origen: pista alpine-1 de TORCS",
        "Vuelta jugable: 6.35 km",
        "27 mallas fundidas  -  33.257 triangulos",
        "Vallas con colision: 8 mallas",
        "Montana  -  asfalto seco" } },
    { "ALPINA 2 (TORCS)", "assets/tracks/alpine-2_thumb.png", "Dificultad: MEDIA-ALTA",
      { "Origen: pista alpine-2 de TORCS",
        "Vuelta jugable: 3.77 km",
        "60 mallas fundidas  -  48.820 triangulos",
        "Vallas con colision: 11 mallas",
        "Montana  -  variante nevada" } },
    { "MUNDO (PROTOTIPO)", "assets/tracks/mundo_thumb.png", "Dificultad: FACIL",
      { "Origen: generado por codigo (src/world.c)",
        "Vuelta jugable: touge de ~400 m",
        "Terreno 256x256 m  -  muros laterales 1.15 m",
        "Prototipo 1 tile  -  altura analitica",
        "Asfalto seco" } },
    { "JAPON (AKAGI)", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Origen: OSM + DEM Terrarium (src/japon.c)",
        "Vuelta jugable: 46.4 km (ida y vuelta)",
        "Trazada real de la Maebashi-Akagi: 15.0 km",
        "Subida 598 -> 1428 m  -  pendiente <= 12%",
        "Pueblo de Ogo  -  heightmap 1:1" } },
    /* secciones de depuracion: mismo mundo, solo mueven la salida; cada
       una con ghost y records propios (TrackCurrent distinto) */
    { "JAPON S1 SALIDA", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Seccion de depuracion: inicio del bucle (0 km)",
        "Salida por defecto del mundo japon",
        "Pueblo de Ogo  -  heightmap 1:1",
        "Ghost y records propios por seccion",
        "Asfalto seco" } },
    { "JAPON S2 SUBIDA", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Seccion de depuracion: arranca a 1/6 del bucle (~7.7 km)",
        "Tramo de subida hacia la cima",
        "Ghost y records propios por seccion",
        "Mismo mundo que Japon (Akagi)",
        "Asfalto seco" } },
    { "JAPON S3 CIMA", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Seccion de depuracion: arranca a 2/6 del bucle (~15.4 km)",
        "Horquillas de la cima",
        "Ghost y records propios por seccion",
        "Mismo mundo que Japon (Akagi)",
        "Asfalto seco" } },
    { "JAPON S4 BAJADA", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Seccion de depuracion: arranca a 3/6 del bucle (~23.1 km)",
        "Descenso hacia Onuma",
        "Ghost y records propios por seccion",
        "Mismo mundo que Japon (Akagi)",
        "Asfalto seco" } },
    { "JAPON S5 ONUMA", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Seccion de depuracion: arranca a 4/6 del bucle (~30.8 km)",
        "Zona del lago Onuma",
        "Ghost y records propios por seccion",
        "Mismo mundo que Japon (Akagi)",
        "Asfalto seco" } },
    { "JAPON S6 REGRESO", "assets/mundo_japon/preview.png", "Dificultad: DIFICIL",
      { "Seccion de depuracion: arranca a 5/6 del bucle (~38.5 km)",
        "Regreso rural hacia Ogo",
        "Ghost y records propios por seccion",
        "Mismo mundo que Japon (Akagi)",
        "Asfalto seco" } },
};

static Color DiffColor(const char *diff)
{
    if (strstr(diff, "FACIL")) return LIME;
    if (strstr(diff, "MEDIA-ALTA")) return ORANGE;
    if (strstr(diff, "DIFICIL")) return RED;
    return UI_ACCENT;
}

/* F2: hora de salida y clima de la carrera rapida. Consumen la API de
 * BRAVO (JaponSetTimeOfDay/JaponSetClockAuto/JaponSetRain/
 * JaponSetRainAuto, include/japon.h) sin tocar japon.c. AUTO usa los
 * defaults disenados por BRAVO (salida 17.5h, ciclo de clima). */
typedef struct { const char *nombre; float valor; } SetupOpt;
static const SetupOpt kHoras[] = {
    { "AUTO",   -1.0f }, { "MANANA", 8.0f }, { "TARDE", 17.5f }, { "NOCHE", 21.0f },
};
#define SELECT_HORA_N ((int)(sizeof(kHoras) / sizeof(kHoras[0])))
static const SetupOpt kClimas[] = {
    { "AUTO", -1.0f }, { "DESPEJADO", 0.0f }, { "LLUVIA", 0.7f },
};
#define SELECT_CLIMA_N ((int)(sizeof(kClimas) / sizeof(kClimas[0])))
/* F2: trafico NPC del setup (API de BRAVO, JaponTrafficSetEnabled/
 * SetDensity): AUTO = densidad por hora del dia (d<0); OFF = sin
 * trafico; LIGERO/DENSO = densidad manual 0.3/1.0. */
static const SetupOpt kTraficos[] = {
    { "AUTO", -1.0f }, { "OFF", 0.0f }, { "LIGERO", 0.3f }, { "DENSO", 1.0f },
};
#define SELECT_TRAFICO_N ((int)(sizeof(kTraficos) / sizeof(kTraficos[0])))

void SelectApplyRaceAmbience(void)
{
    int hi = SaveGetOptionInt("hora_sel", 0);
    int ci = SaveGetOptionInt("clima_sel", 0);
    if (hi > 0 && hi < SELECT_HORA_N) {
        JaponSetClockAuto(false);
        JaponSetTimeOfDay(kHoras[hi].valor);
    } else {
        JaponSetClockAuto(true);
        JaponSetTimeOfDay(17.5f);
    }
    if (ci > 0 && ci < SELECT_CLIMA_N) {
        JaponSetRainAuto(false);
        JaponSetRain(kClimas[ci].valor);
    } else {
        JaponSetRainAuto(true);
        JaponSetRain(0.0f);
    }
    int tfi = SaveGetOptionInt("trafico_sel", 0);
    if (tfi == 1) {
        JaponTrafficSetEnabled(false);
        WorldTrafficSetEnabled(false);
    } else if (tfi >= 2 && tfi < SELECT_TRAFICO_N) {
        JaponTrafficSetEnabled(true);
        JaponTrafficSetDensity(kTraficos[tfi].valor);
        WorldTrafficSetEnabled(true);
        WorldTrafficSetDensity(kTraficos[tfi].valor);
    } else {
        JaponTrafficSetEnabled(true);
        JaponTrafficSetDensity(-1.0f);
        WorldTrafficSetEnabled(true);
        WorldTrafficSetDensity(-1.0f);
    }
}

static int s_sel = 0;
static Texture2D s_thumbs[SELECT_TRACK_N] = { 0 };
static bool s_thumbTried[SELECT_TRACK_N] = { false };
static float s_showYaw = 0.0f;

static char g_thumbPath[PATH_MAX + 64];

static const char *ResolveRel(const char *rel)
{
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(g_thumbPath, sizeof(g_thumbPath), "%s/%s", exeDir, rel);
        if (FileExists(g_thumbPath)) return g_thumbPath;
        snprintf(g_thumbPath, sizeof(g_thumbPath), "%s/../%s", exeDir, rel);
        if (FileExists(g_thumbPath)) return g_thumbPath;
    }
    if (FileExists(rel)) return rel;
    return NULL;
}

static const Texture2D *ThumbOf(int i)
{
    if (i < 0 || i >= SELECT_TRACK_N) return NULL;
    if (!s_thumbTried[i]) {
        s_thumbTried[i] = true;
        const char *path = ResolveRel(kCards[i].thumbRel);
        if (path) s_thumbs[i] = LoadTexture(path);
    }
    if (s_thumbs[i].id == 0) return NULL;
    return &s_thumbs[i];
}

/* Carrusel horizontal (peticion admin): posicion animada del carrete. */
static float s_carousel = 0.0f;

void UpdateTrackSelectState(GameState *state)
{
    if (IsMenuLeftPressed() || IsMenuUpPressed())
        { s_sel = (s_sel - 1 + SELECT_TRACK_N) % SELECT_TRACK_N; AudioSysUiNavigate(); }
    if (IsMenuRightPressed() || IsMenuDownPressed())
        { s_sel = (s_sel + 1) % SELECT_TRACK_N; AudioSysUiNavigate(); }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        *state = GAME_STATE_MODE_SELECT;
        return;
    }
    /* J1: modo DUELO (con rival) / CONTRARRELOJ (solo record), persistente */
    if (IsKeyPressed(KEY_T)) {
        SaveSetOptionInt("modo", SaveGetOptionInt("modo", 0) == 1 ? 0 : 1);
        AudioSysUiNavigate();
    }
    /* F2: hora de salida y clima de la carrera rapida (persistidos). */
    if (IsKeyPressed(KEY_Y)) {
        int h = SaveGetOptionInt("hora_sel", 0);
        SaveSetOptionInt("hora_sel", (h + 1) % SELECT_HORA_N);
        AudioSysUiNavigate();
    }
    if (IsKeyPressed(KEY_C)) {
        int c = SaveGetOptionInt("clima_sel", 0);
        SaveSetOptionInt("clima_sel", (c + 1) % SELECT_CLIMA_N);
        AudioSysUiNavigate();
    }
    /* F2: trafico NPC (persistido). */
    if (IsKeyPressed(KEY_V)) {
        int t = SaveGetOptionInt("trafico_sel", 0);
        SaveSetOptionInt("trafico_sel", (t + 1) % SELECT_TRAFICO_N);
        AudioSysUiNavigate();
    }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        /* El evento armado es de una sola carrera: si se elige otra pista,
           se desarma para que el HUD no prometa un objetivo que no existe. */
        const EventoDef *aev = EventosArmada();
        if (aev != NULL && strcmp(aev->pista, TrackName(s_sel)) != 0)
            EventosDisarm();
        TrackSelect(s_sel);
        /* Cascada de carrera rapida: las condiciones del evento se eligen
           en la pantalla siguiente (QrConfirmTrack arma el modo). */
        *state = GAME_STATE_EVENT_SETUP;
    }
}

void DrawTrackSelectState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    /* Animacion del carrete: easing exponencial hacia la seleccion. */
    float dt = GetFrameTime();
    if (s_carousel < 0.0f || s_carousel > (float)(SELECT_TRACK_N - 1))
        s_carousel = (float)s_sel;
    s_carousel += ((float)s_sel - s_carousel) * (1.0f - expf(-9.0f * dt));
    if (fabsf((float)s_sel - s_carousel) < 0.002f) s_carousel = (float)s_sel;

    /* Captura de la pista seleccionada A PANTALLA COMPLETA de fondo. */
    const Texture2D *bg = ThumbOf(s_sel);
    if (bg) {
        DrawTexturePro(*bg,
                       (Rectangle){ 0, 0, (float)bg->width, (float)bg->height },
                       (Rectangle){ 0, 0, (float)sw, (float)sh },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangle(0, 0, sw, sh, (Color){ 18, 18, 24, 255 });
    }
    /* Velo para legibilidad + degradado hacia la banda inferior. */
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.45f));
    for (int k = 0; k < 26; k++) {
        float f = (float)k / 26.0f;
        DrawRectangle(0, (int)(sh * (0.55f + 0.45f * f)), sw, 1,
                      Fade(BLACK, 0.15f + 0.75f * f));
    }

    /* Cabecera GT: breadcrumb + titulo + ficha compacta. */
    UITextMenu("CARRERA RAPIDA  >  SELECCION DE PISTA",
               (int)(36*s), (int)(18*s), (int)(17*s), UI_ACCENT_SOFT);
    UITextTech("PISTAS", (int)(34*s), (int)(38*s), (int)(34*s), RAYWHITE);
    const TrackCard *c = &kCards[s_sel];
    {
        /* J1/A2: evento de campana manda; si no, modo de carrera rapida. */
        bool sprintSel = EventosSprintActivo(TrackName(s_sel));
        const QrModo *qm = QrModos();
        const char *modoNombre = sprintSel ? "SPRINT (evento armado)"
                                           : qm[QrGetModo()].nombre;
        int chipW = UIMeasureMenu(modoNombre, (int)(14*s)) + (int)(18*s);
        int chipX = (int)(34*s);
        int chipY = (int)(84*s);
        DrawRectangle(chipX, chipY, chipW, (int)(22*s), Fade(BLACK, 0.65f));
        DrawRectangle(chipX, chipY, (int)(3*s), (int)(22*s), UI_ACCENT);
        UITextMenu(modoNombre, chipX + (int)(10*s), chipY + (int)(2*s),
                   (int)(14*s), UI_ACCENT);
        /* Chip de dificultad + record, a la derecha del modo. */
        int dX = chipX + chipW + (int)(10*s);
        int dW = UIMeasureMenu(c->diff, (int)(14*s)) + (int)(18*s);
        DrawRectangle(dX, chipY, dW, (int)(22*s), Fade(BLACK, 0.65f));
        DrawRectangle(dX, chipY, (int)(3*s), (int)(22*s), DiffColor(c->diff));
        UITextMenu(c->diff, dX + (int)(10*s), chipY + (int)(2*s), (int)(14*s),
                   DiffColor(c->diff));
        float rec = SaveGetBestRecordForTrack(TrackName(s_sel));
        char recBuf[32];
        if (rec > 0.0f) {
            int m = (int)(rec / 60.0f);
            snprintf(recBuf, sizeof(recBuf), "Record: %d:%05.2f", m, rec - 60.0f * m);
        } else {
            snprintf(recBuf, sizeof(recBuf), "Record: --:--.--");
        }
        int rX = dX + dW + (int)(10*s);
        int rW = UIMeasureText(recBuf, (int)(14*s)) + (int)(18*s);
        DrawRectangle(rX, chipY, rW, (int)(22*s), Fade(BLACK, 0.65f));
        UITextTech(recBuf, rX + (int)(9*s), chipY + (int)(2*s), (int)(14*s),
                   UI_ACCENT);
    }

    /* Banda inferior: carrete de tarjetas centrado en la seleccion. */
    int cardW = (int)(150*s), cardH = (int)(84*s), gap = (int)(14*s);
    int stripY = sh - (int)(120*s);
    float t = GetTime();
    for (int i = 0; i < SELECT_TRACK_N; i++) {
        float d = (float)i - s_carousel;
        if (fabsf(d) > 7.5f) continue;
        /* escala y alfa por distancia (foco en la tarjeta elegida) */
        float focus = 1.0f - fminf(fabsf(d), 3.0f) / 3.0f;
        float scale = 0.82f + 0.28f * focus;
        int w = (int)(cardW * scale), h = (int)(cardH * scale);
        int x = sw / 2 + (int)(d * (cardW + gap) * s) - w / 2;
        int y = stripY + (cardH - h) / 2 - (int)(14 * s * focus);
        const Texture2D *th = ThumbOf(i);
        Rectangle dst = { (float)x, (float)y, (float)w, (float)h };
        if (th) {
            DrawTexturePro(*th,
                           (Rectangle){ 0, 0, (float)th->width, (float)th->height },
                           dst, (Vector2){ 0, 0 }, 0.0f,
                           i == s_sel ? WHITE : Fade(WHITE, 0.55f));
        } else {
            DrawRectangleRec(dst, (Color){ 30, 30, 38, 255 });
        }
        Color bcol = (i == s_sel)
            ? UI_ACCENT
            : (fabsf(d) < 1.5f ? Fade(UI_ACCENT_DIM, 0.7f) : Fade(GRAY, 0.4f));
        DrawRectangleLinesEx(dst, i == s_sel ? 2.0f : 1.0f, bcol);
        /* punto de dificultad + nombre corto bajo la tarjeta focal */
        if (i == s_sel) {
            DrawCircle(x + (int)(10*s), y + h + (int)(10*s), (float)(3*s),
                       DiffColor(c->diff));
            UITextMenu(c->name, x + (int)(20*s), y + h + (int)(2*s),
                       (int)(17*s), RAYWHITE);
        } else if (fabsf(d) < 1.5f) {
            DrawCircle(x + (int)(10*s), y + h + (int)(9*s), (float)(3*s),
                       DiffColor(kCards[i].diff));
            UITextMenu(kCards[i].name, x + (int)(20*s), y + h + (int)(1*s),
                       (int)(13*s), Fade(LIGHTGRAY, 0.75f));
        }
    }

    /* Chevrons laterales (mas de una pista). */
    if (SELECT_TRACK_N > 1) {
        float a = 0.35f + 0.35f * sinf(t * 4.0f);
        int cy = stripY + cardH / 2 - (int)(10*s);
        DrawText("<", (int)(26*s), cy - (int)(14*s), (int)(34*s), Fade(UI_ACCENT, a));
        DrawText(">", sw - (int)(26*s) - (int)(20*s), cy - (int)(14*s),
                 (int)(34*s), Fade(UI_ACCENT, a));
    }

    /* Datos de la pista seleccionada (2 lineas clave) + rival de la pista. */
    {
        int dx = (int)(36*s), dy = sh - (int)(52*s);
        UIText(c->data[1], dx, dy, (int)(13*s), UI_ACCENT);
        UIText(c->data[4], dx + (int)(280*s), dy, (int)(13*s), LIGHTGRAY);
        const RivalDef *rv = RivalForTrack(TrackName(s_sel));
        if (rv != NULL && rv->nombre[0] != '\0') {
            const char *vs = TextFormat("Te espera: %s", rv->nombre);
            UIText(vs, sw - (int)(36*s) - UIMeasureText(vs, (int)(13*s)), dy,
                   (int)(13*s), SKYBLUE);
        }
    }

    UIText("< > elegir pista   -   ENTER/ESPACIO: condiciones   -   ESC: volver al modo",
           (int)(36*s), sh - (int)(24*s), (int)(13*s), Fade(WHITE, 0.8f));
}
static void PersistTuning(const ModelSlot *sl, const char *carId)
{
    if (!sl || !carId) return;
    SaveSetCarTuning(carId, sl->tuning.spoiler, sl->tuning.colorIdx,
                     sl->tuning.wheelSet);
}

static void PersistVinyl(const ModelSlot *sl, const char *carId)
{
    if (!sl || !carId) return;
    const VinylState *v = &sl->vinyl;
    if (v->decal < 0) {
        SaveSetCarVinyl(carId, "", 0.0f, 0.0f, 0.0f, 0, 0);
        return;
    }
    SaveSetCarVinyl(carId, v->name, v->x, v->y, v->scale,
                    v->rotSteps, v->flipH ? 1 : 0);
}

void UpdateCarSelectState(GameState *state, ModelSlot *slots, int *curSlot, float dt)
{
    s_showYaw += dt * 0.6f;
    ModelSlot *sl = (*curSlot >= 0) ? &slots[*curSlot] : NULL;
    VinylState *v = (sl && sl->loaded) ? &sl->vinyl : NULL;
    if (v && v->editMode) s_showYaw -= dt * 0.6f; /* coche quieto en modo vinilo */

    if (IsKeyPressed(KEY_F7)) ModelToggleUvFlipV();
    if (IsKeyPressed(KEY_V) && v) {
        v->editMode = !v->editMode;
        if (v->editMode && VinylCount() <= 0) VinylScan();
    }
    if (v && v->editMode) {
        VinylHandleInput(v, &sl->model);
        PersistVinyl(sl, ModelPathOf(*curSlot));
    } else {
        if (IsMenuLeftPressed())  ModelCycleBack(slots, curSlot);
        if (IsMenuRightPressed()) ModelCycle(slots, curSlot);
    }
    /* en modo vinilo las teclas de tuning no aplican: el foco es el decal
       (flechas mueven, S/A escala, R rota, F refleja) y C/T/Y/U podrían
       cambiar el coche sin que el jugador lo note */
    bool vinylEditing = (v && v->editMode);
    if (IsKeyPressed(KEY_C) && sl && sl->loaded && !vinylEditing) {
        ModelCycleTint(slots, *curSlot);
        TuningRebakeWheels(sl);
    }
    if (IsKeyPressed(KEY_T) && sl && sl->loaded && !vinylEditing) {
        TuningCycleSpoiler(sl);
        PersistTuning(sl, ModelPathOf(*curSlot));
    }
    if (IsKeyPressed(KEY_Y) && sl && sl->loaded && !vinylEditing) {
        TuningCycleSpoilerColor(sl);
        PersistTuning(sl, ModelPathOf(*curSlot));
    }
    if (IsKeyPressed(KEY_U) && sl && sl->loaded && !vinylEditing) {
        TuningCycleWheels(sl);
        PersistTuning(sl, ModelPathOf(*curSlot));
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        if (v && v->editMode) {
            v->editMode = false;
            return;
        }
        *state = GAME_STATE_TRACK_SELECT;
        return;
    }
    if (IsMenuConfirmPressed() && !(v && v->editMode)) *state = GAME_STATE_GAMEPLAY;
}

void DrawCarSelectScene(const ModelSlot *slots, int curSlot)
{
    Camera3D cam = { { 4.6f, 2.1f, 4.6f }, { 0.0f, 0.55f, 0.0f }, { 0, 1, 0 }, 45.0f, 0 };
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 24, 24 }, (Color){ 26, 26, 32, 255 });
    DrawGrid(24, 1.0f);
    if (curSlot >= 0 && slots[curSlot].loaded) {
        const ModelSlot *sl = &slots[curSlot];
        rlPushMatrix();
        rlTranslatef(0.0f, 0.55f, 0.0f);
        rlRotatef(s_showYaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(sl->scale, sl->scale, sl->scale);
        ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
        ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f);
        TuningDraw(sl);
        rlPopMatrix();
    } else {
        ModelDrawPlaceholder((Color){ 120, 126, 138, 255 });
    }
    EndMode3D();
}

void DrawCarSelectOverlay(int curSlot, const ModelSlot *slots)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    UIText("SELECCION DE COCHE", sw/2 - UIMeasureText("SELECCION DE COCHE", (int)(36*s))/2,
             (int)(30*s), (int)(36*s), UI_ACCENT);

    /* Continuidad del bucle: recordar el evento armado (sprint) al entrar */
    const EventoDef *aev = EventosArmada();
    if (aev != NULL && strcmp(aev->pista, TrackName(TrackCurrent())) == 0) {
        char d[48];
        snprintf(d, sizeof(d), "%.44s", aev->desc[0] ? aev->desc : aev->id);
        if (strlen(aev->desc) > 44) { d[41] = '\0'; strcat(d, "..."); }
        int mn = (int)(aev->objetivo / 60.0f);
        float sc = aev->objetivo - 60.0f * mn;
        UIText(TextFormat("Evento armado: %s  -  objetivo %d:%05.2f", d, mn, sc),
               sw/2 - UIMeasureText(TextFormat("Evento armado: %s  -  objetivo %d:%05.2f", d, mn, sc),
                                   (int)(15*s))/2,
               (int)(74*s), (int)(15*s), UI_ACCENT);
    }

    char name[160] = "cargando modelo...";
    if (curSlot >= 0 && slots[curSlot].loaded) {
        const char *disp = ModelDisplayName(curSlot);
        if (disp) {
            snprintf(name, sizeof(name), "%s", disp);
        } else {
            const char *path = ModelPathOf(curSlot);
            const char *base = path ? strrchr(path, '/') : NULL;
            base = base ? base + 1 : path;
            snprintf(name, sizeof(name), "%s", base ? base : "?");
            char *dot = strrchr(name, '.');
            if (dot) *dot = '\0';
        }
    }
    UIText(name, sw/2 - UIMeasureText(name, (int)(26*s))/2, sh - (int)(150*s), (int)(26*s), RAYWHITE);

    if (curSlot >= 0 && slots[curSlot].loaded)
        UIText(TextFormat("tinte: %s   (C para cambiar)", slots[curSlot].tintName),
                 sw/2 - UIMeasureText(TextFormat("tinte: %s   (C para cambiar)", slots[curSlot].tintName),
                                    (int)(16*s))/2,
                 sh - (int)(112*s), (int)(16*s), SKYBLUE);

    if (curSlot >= 0 && slots[curSlot].loaded && slots[curSlot].vinyl.editMode) {
        const VinylState *v = &slots[curSlot].vinyl;
        int px = (int)(40*s), py = (int)(90*s);
        int pw = (int)(330*s), ph = (int)(170*s);
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                             1.5f, Fade(SKYBLUE, 0.9f));
        int dy = py + (int)(16*s);
        UIText("MODO VINILO", px + (int)(14*s), dy, (int)(17*s), SKYBLUE);
        /* miniatura del decal seleccionado (o el primero si es -1) */
        int pvIdx = (v->decal >= 0) ? v->decal : (VinylCount() > 0 ? 0 : -1);
        if (pvIdx >= 0) {
            Texture2D pv = VinylGetTexture(pvIdx);
            if (pv.id != 0) {
                int box = (int)(64*s);
                int bx = px + pw - box - (int)(12*s);
                int by = py + (int)(12*s);
                DrawRectangle(bx - 2, by - 2, box + 4, box + 4, Fade(BLACK, 0.7f));
                DrawRectangleLinesEx((Rectangle){ (float)bx - 2, (float)by - 2,
                                      (float)box + 4, (float)box + 4 }, 1.0f,
                                      Fade(SKYBLUE, 0.7f));
                float k = (pv.width > pv.height)
                              ? (float)box / (float)pv.width
                              : (float)box / (float)pv.height;
                int dw = (int)(pv.width * k), dh = (int)(pv.height * k);
                DrawTexturePro(pv,
                               (Rectangle){ 0, 0, (float)pv.width, (float)pv.height },
                               (Rectangle){ (float)(bx + (box - dw)/2),
                                            (float)(by + (box - dh)/2),
                                            (float)dw, (float)dh },
                               (Vector2){ 0, 0 }, 0.0f, WHITE);
            }
        }
        dy += (int)(28*s);
        UIText(TextFormat("decal: %s", v->name), px + (int)(14*s), dy, (int)(14*s), RAYWHITE);
        dy += (int)(22*s);
        UIText(TextFormat("pos %.2f,%.2f  esc %.2f  rot %d  flip %s",
                          v->x, v->y, v->scale, v->rotSteps * 90,
                          v->flipH ? "si" : "no"),
               px + (int)(14*s), dy, (int)(13*s), LIGHTGRAY);
        dy += (int)(22*s);
        if (VinylCount() <= 0)
            UIText("sin PNGs: ponlos en vinilos/ o VINYL_DIR",
                   px + (int)(14*s), dy, (int)(12*s), ORANGE);
        else
            UIText("V: decal   flechas: mover   S/A: escala",
                   px + (int)(14*s), dy, (int)(12*s), GRAY);
        dy += (int)(20*s);
        UIText("R: rotar 90   F: reflejar   ESC: salir",
               px + (int)(14*s), dy, (int)(12*s), GRAY);
    } else {
        UIText("C: tinte   V: vinilos (PNG propios)   T/Y: aleron+color   U: llantas",
               sw/2 - UIMeasureText("C: tinte   V: vinilos (PNG propios)   T/Y: aleron+color   U: llantas",
                                    (int)(14*s))/2,
               sh - (int)(88*s), (int)(14*s), Fade(SKYBLUE, 0.9f));
    }

    if (curSlot >= 0 && slots[curSlot].loaded) {
        const TuningState *tu = &slots[curSlot].tuning;
        UIText(TextFormat("aleron: %s (%s)   llantas: %s", TuningSpoilerName(tu->spoiler),
                          TuningSpoilerColorName(tu->colorIdx),
                          TuningWheelName(tu->wheelSet)),
               sw/2 - UIMeasureText(TextFormat("aleron: %s (%s)   llantas: %s",
                                   TuningSpoilerName(tu->spoiler),
                                   TuningSpoilerColorName(tu->colorIdx),
                                   TuningWheelName(tu->wheelSet)),
                                   (int)(14*s))/2,
               sh - (int)(66*s), (int)(14*s), Fade(UI_ACCENT, 0.9f));
    }

    if (curSlot >= 0 && PartsBuildFor(curSlot)) {
        int px = sw - (int)(430*s), py = (int)(90*s);
        int pw = (int)(390*s), ph = (int)(240*s);
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                             1.5f, UI_ACCENT_DIM);

        const CarBuild *b = PartsBuildFor(curSlot);
        char line[128];
        int dy = py + (int)(18*s);
        UIText("FICHA TECNICA", px + (int)(14*s), dy, (int)(17*s), UI_ACCENT);
        dy += (int)(30*s);

        snprintf(line, sizeof(line), "Motor: %s", PartsEngineName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), ORANGE);
        dy += (int)(22*s);
        snprintf(line, sizeof(line), "  %s", PartsEngineDesc(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(13*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Transmision: %s", PartsGearboxName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s),
                 strcmp(PartsLayout(b), "AWD") == 0 ? SKYBLUE : UI_ACCENT);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Chasis: %s", PartsChassisName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Neumaticos: %s", PartsTireName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Frenos: %s", PartsBrakeName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
    }

    /* U8: barras de stats comparativas entre todos los coches */
    if (curSlot >= 0 && PartsBuildFor(curSlot) && !(slots[curSlot].vinyl.editMode)) {
        float hpMax = 1.0f, massMin = 1e9f, massMax = 1.0f, gripMax = 1.0f;
        for (int i = 0; i < MODEL_COUNT; i++) {
            const CarBuild *bi = PartsBuildFor(i);
            if (!bi) continue;
            CarSpec si;
            PartsCompose(&si, bi);
            float hp = (float)PartsPowerHp(bi);
            if (hp > hpMax) hpMax = hp;
            if (si.mass < massMin) massMin = si.mass;
            if (si.mass > massMax) massMax = si.mass;
            if (si.tireD > gripMax) gripMax = si.tireD;
        }
        CarSpec me;
        PartsCompose(&me, PartsBuildFor(curSlot));
        float hpMe = (float)PartsPowerHp(PartsBuildFor(curSlot));
        char line[96];

        int bx = (int)(40*s), by = (int)(90*s);
        int bw = (int)(270*s), bh = (int)(150*s);
        DrawRectangle(bx, by, bw, bh, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)bx, (float)by,
                              (float)bw, (float)bh }, 1.5f, Fade(UI_ACCENT, 0.8f));
        int dx = bx + (int)(12*s), dyy = by + (int)(10*s);
        UIText("STATS (respecto a la flota)", dx, dyy, (int)(14*s), UI_ACCENT);
        dyy += (int)(24*s);
        const char *nombres[4] = { "Potencia", "Peso", "Agarre", "Kg/CV" };
        float vals[4], frac[4];
        bool lowerBetter[4] = { false, true, false, true };
        vals[0] = hpMe;
        frac[0] = hpMe / hpMax;
        vals[1] = me.mass;
        frac[1] = (me.mass - massMin) / (massMax - massMin + 1.0f);
        vals[2] = me.tireD;
        frac[2] = me.tireD / gripMax;
        vals[3] = me.mass / hpMe;
        float kgcvMin = massMax / hpMax, kgcvMax = massMin / 1.0f;
        kgcvMax = 0.0f;
        for (int i = 0; i < MODEL_COUNT; i++) {
            const CarBuild *bi = PartsBuildFor(i);
            if (!bi) continue;
            CarSpec si;
            PartsCompose(&si, bi);
            float v = si.mass / (float)PartsPowerHp(bi);
            if (v < kgcvMin) kgcvMin = v;
            if (v > kgcvMax) kgcvMax = v;
        }
        frac[3] = (vals[3] - kgcvMin) / (kgcvMax - kgcvMin + 0.0001f);
        for (int i = 0; i < 4; i++) {
            UIText(nombres[i], dx, dyy, (int)(12*s), LIGHTGRAY);
            int barX = dx + (int)(80*s), barW = bw - (int)(104*s);
            DrawRectangle(barX, dyy + 2, barW, (int)(10*s), Fade(BLACK, 0.6f));
            float f = frac[i];
            if (f < 0.02f) f = 0.02f;
            if (f > 1.0f) f = 1.0f;
            Color bc = lowerBetter[i]
                     ? ((f < 0.5f) ? LIME : (f < 0.8f ? UI_ACCENT : ORANGE))
                     : ((f > 0.8f) ? LIME : (f > 0.5f ? UI_ACCENT : ORANGE));
            DrawRectangle(barX, dyy + 2, (int)(barW * f), (int)(10*s), bc);
            dyy += (int)(24*s);
        }
        snprintf(line, sizeof(line), "%.0f CV  -  %.0f kg  -  %.2f kg/CV",
                 hpMe, me.mass, vals[3]);
        UIText(line, dx, dyy, (int)(11*s), RAYWHITE);
    }

    UIText("IZQ/DER: cambiar coche   -   ENTER: correr   -   ESC: volver",
             sw/2 - UIMeasureText("IZQ/DER: cambiar coche   -   ENTER: correr   -   ESC: volver",
                                (int)(15*s))/2,
             sh - (int)(60*s), (int)(15*s), Fade(WHITE, 0.8f));
}
