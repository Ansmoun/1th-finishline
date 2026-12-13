#define _POSIX_C_SOURCE 200809L
#include "select.h"
#include "ui_core.h"
#include "input.h"
#include "parts.h"
#include "track.h"
#include "save.h"
#include "vinyl.h"
#include "garage.h"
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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define SELECT_TRACK_N 14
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
    /* Hito 6 (BRAVO): mismas posiciones que kTracks[10]/[11] de track.c */
    { "AALBORG (TORCS)", "assets/tracks/aalborg_thumb.png", "Dificultad: MEDIA",
      { "Origen: pista aalborg de TORCS",
        "Vuelta jugable: 2.58 km",
        "27 mallas fundidas  -  12.305 triangulos",
        "Vallas con colision: 12 mallas",
        "Circuito entre arboles  -  asfalto seco" } },
    { "OLE ROAD (TORCS)", "assets/tracks/ole-road-1_thumb.png", "Dificultad: MEDIA-ALTA",
      { "Origen: pista ole-road-1 de TORCS",
        "Vuelta jugable: 6.28 km",
        "14 mallas fundidas  -  15.849 triangulos",
        "Vallas con colision: 8 mallas",
        "Costera de montana  -  asfalto seco" } },
    { "RUUDSKOGEN (TORCS)", "assets/tracks/ruudskogen_thumb.png", "Dificultad: MEDIA",
      { "Origen: pista ruudskogen de TORCS",
        "Vuelta jugable: 3.27 km",
        "23 mallas fundidas  -  63.768 triangulos",
        "Sin vallas: borders de gravilla",
        "Colinas boscosas  -  asfalto seco" } },
    { "E-TRACK 4 (TORCS)", "assets/tracks/etrack4_thumb.png", "Dificultad: FACIL",
      { "Origen: pista e-track-4 de TORCS",
        "Vuelta jugable: 7.04 km",
        "16 mallas fundidas  -  19.928 triangulos",
        "Sin vallas: bordes de gravilla",
        "Circuito rapido  -  asfalto seco" } },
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

/* Carrusel horizontal (peticion admin): posicion animada del carrete.
 * La posicion es el PUESTO dentro de la lista de tarjetas visibles, no el
 * indice global: las secciones de depuracion japonesas (S1-S6) estan
 * ocultas del carrusel por defecto (pendiente de acuerdo sobre la queja
 * del admin); SHAKOTAN_SECCIONES=1 las vuelve a mostrar. Los indices
 * kTracks/kCards no cambian: historia, eventos y records siguen
 * alcanzando esas pistas por su indice. */
static float s_carousel = 0.0f;

static bool CardVisible(int i)
{
    if (i >= 4 && i <= 9 && getenv("SHAKOTAN_SECCIONES") == NULL)
        return false;
    return true;
}

static int VisibleCount(void)
{
    int n = 0;
    for (int i = 0; i < SELECT_TRACK_N; i++)
        if (CardVisible(i)) n++;
    return n;
}

static int CardAtRank(int rank)
{
    if (rank < 0) return -1;
    for (int i = 0; i < SELECT_TRACK_N; i++)
        if (CardVisible(i) && rank-- == 0) return i;
    return -1;
}

static int RankOfCard(int idx)
{
    if (idx < 0 || idx >= SELECT_TRACK_N || !CardVisible(idx)) return -1;
    int rank = 0;
    for (int i = 0; i < idx; i++)
        if (CardVisible(i)) rank++;
    return rank;
}

int SelectVisibleCards(int *out, int max)
{
    if (out == NULL || max <= 0) return 0;
    int n = 0;
    for (int i = 0; i < SELECT_TRACK_N && n < max; i++)
        if (CardVisible(i)) out[n++] = i;
    return n;
}

int SelectTrackCardCount(void) { return SELECT_TRACK_N; }

const char *SelectTrackCardName(int idx)
{
    if (idx < 0 || idx >= SELECT_TRACK_N) return NULL;
    return kCards[idx].name;
}

const char *SelectTrackCardThumb(int idx)
{
    if (idx < 0 || idx >= SELECT_TRACK_N) return NULL;
    return kCards[idx].thumbRel;
}

void SelectTrackCardFocus(int idx)
{
    if (idx < 0 || idx >= SELECT_TRACK_N) return;
    s_sel = idx;
    int rank = RankOfCard(idx);
    s_carousel = (float)(rank >= 0 ? rank : 0);
}

void UpdateTrackSelectState(GameState *state)
{
    int nVis = VisibleCount();
    int rank = RankOfCard(s_sel);
    if (rank < 0) rank = 0;
    if (IsMenuLeftPressed() || IsMenuUpPressed())
        { rank = (rank - 1 + nVis) % nVis; s_sel = CardAtRank(rank); AudioSysUiNavigate(); }
    if (IsMenuRightPressed() || IsMenuDownPressed())
        { rank = (rank + 1) % nVis; s_sel = CardAtRank(rank); AudioSysUiNavigate(); }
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
    int nVis = VisibleCount();
    int selRank = RankOfCard(s_sel);
    if (selRank < 0) selRank = 0;
    if (s_carousel < 0.0f || s_carousel > (float)(nVis - 1))
        s_carousel = (float)selRank;
    s_carousel += ((float)selRank - s_carousel) * (1.0f - expf(-9.0f * dt));
    if (fabsf((float)selRank - s_carousel) < 0.002f) s_carousel = (float)selRank;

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
    for (int r = 0; r < nVis; r++) {
        int i = CardAtRank(r);
        if (i < 0) continue;
        float d = (float)r - s_carousel;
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
    if (v->layCount <= 0) {
        SaveSetCarVinylLayers(carId, "");
        SaveSetCarVinyl(carId, "", 0.0f, 0.0f, 0.0f, 0, 0);
        return;
    }
    char packed[640];
    VinylPackLayers(v, packed, (int)sizeof(packed));
    SaveSetCarVinylLayers(carId, packed);
    /* Espejo de la capa 1 en el formato antiguo (compatibilidad con
       herramientas y saves previos). */
    const VinylLayer *l = &v->lay[0];
    if (l->decal >= 0)
        SaveSetCarVinyl(carId, VinylNameOf(l->decal), l->x, l->y, l->scale,
                        l->rotSteps, l->flipH ? 1 : 0);
}

/* --- Selector por grupos (peticion del admin): los coches tuneados por
   el jugador se separan de los STOCK, con chips de grupo y carrusel de
   tarjetas abajo (mismo easing exponencial que el carrusel de pistas). -- */
enum { CARSEL_TODOS = 0, CARSEL_MIOS, CARSEL_STOCK, CARSEL_GROUP_N };
static const char *kGroupNames[CARSEL_GROUP_N] = { "TODOS", "MIS COCHES", "STOCK" };
static int   s_group = CARSEL_TODOS;
static bool  s_fichaVisible = false;

static const char *SelectCarId(int ci, char *buf, size_t n)
{
    const char *p = ModelPathOf(ci);
    const char *base = p ? strrchr(p, '/') : NULL;
    base = base ? base + 1 : p;
    snprintf(buf, n, "%s", base ? base : "?");
    char *dot = strrchr(buf, '.');
    if (dot) *dot = '\0';
    return buf;
}

static Texture2D SelectCarThumb(int ci, bool *ok)
{
    static Texture2D tex[MODEL_COUNT];
    static bool tried[MODEL_COUNT];
    static bool have[MODEL_COUNT];
    *ok = false;
    if (ci < 0 || ci >= MODEL_COUNT) return (Texture2D){ 0 };
    if (!tried[ci]) {
        tried[ci] = true;
        char id[64], path[192];
        SelectCarId(ci, id, sizeof(id));
        snprintf(path, sizeof(path), "assets/cars/thumbs/%s.png", id);
        if (FileExists(path)) {
            tex[ci] = LoadTexture(path);
            have[ci] = (tex[ci].id != 0);
        }
    }
    *ok = have[ci];
    return tex[ci];
}
static int   s_list[MODEL_COUNT];
static int   s_listN = 0;
static int   s_selPos = 0;
static float s_carCar = 0.0f;

/* Un coche es "tuneado" si el jugador toco algo en el save: aleron/llantas,
   color, pintura (1 o 2 tonos, rin), llantas de otro coche, vinilos o
   etapas de rendimiento. */
static bool SelectCarTuned(int carIdx)
{
    const char *id = ModelPathOf(carIdx);
    if (id == NULL) return false;
    int sp = 0, spc = 0, ws = 0;
    SaveGetCarTuning(id, &sp, &spc, &ws);
    if (sp != 0 || spc != 0 || ws != 0) return true;
    if (SaveGetCarColor(id) > 0) return true;
    if (SaveGetCarPaint(id, 0) > 0 || SaveGetCarPaint(id, 1) > 0) return true;
    if (SaveGetCarPaint2(id, 0) > 0 || SaveGetCarPaint2(id, 1) > 0
        || SaveGetCarPaint2(id, 2) > 0) return true;
    if (SaveGetCarWheelFrom(id) > 0) return true;
    for (int c = 0; c < GAR_PERF_COUNT; c++)
        if (GaragePerfStage(carIdx, c) > 0) return true;
    for (int w = 1; w <= TUNING_WHEELSET_COUNT + ModelRimStyleCount(); w++)
        if (GarageWsetOwned(carIdx, w)) return true;
    char buf[640];
    if (SaveGetCarVinylLayers(id, buf, (int)sizeof(buf)) > 0 && buf[0]) return true;
    char png[160];
    float x, y, sc;
    int rot, flip;
    if (SaveGetCarVinyl(id, png, (int)sizeof(png), &x, &y, &sc, &rot, &flip)
        && png[0]) return true;
    return false;
}

static void SelectRebuildList(int curSlot)
{
    (void)curSlot;
    s_listN = 0;
    for (int i = 0; i < MODEL_COUNT; i++) {
        bool tuned = SelectCarTuned(i);
        if (s_group == CARSEL_MIOS && !tuned) continue;
        if (s_group == CARSEL_STOCK && tuned) continue;
        s_list[s_listN++] = i;
    }
    s_selPos = 0;
    for (int k = 0; k < s_listN; k++)
        if (s_list[k] == curSlot) { s_selPos = k; break; }
}

static int SelectPosOf(int carIdx)
{
    for (int k = 0; k < s_listN; k++)
        if (s_list[k] == carIdx) return k;
    return -1;
}

static void SelectGotoPos(ModelSlot *slots, int *curSlot, int pos)
{
    if (s_listN <= 0) return;
    if (pos < 0) pos = s_listN - 1;
    if (pos >= s_listN) pos = 0;
    int idx = s_list[pos];
    if (idx != *curSlot) {
        if (idx >= 0 && !slots[idx].attempted)
            slots[idx].loaded = ModelLoadSlot(slots, idx);
        if (slots[idx].loaded) *curSlot = idx;
    }
    s_selPos = pos;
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
        SelectRebuildList(*curSlot);
        if (IsKeyPressed(KEY_TAB)) {
            s_group = (s_group + 1) % CARSEL_GROUP_N;
            SelectRebuildList(*curSlot);
            if (s_listN > 0 && s_list[s_selPos] != *curSlot)
                SelectGotoPos(slots, curSlot, s_selPos);
            s_carCar = (float)s_selPos;
            AudioSysUiNavigate();
        }
        int pos = SelectPosOf(*curSlot);
        if (pos < 0) pos = (s_selPos < s_listN) ? s_selPos : 0;
        if (IsMenuLeftPressed())  SelectGotoPos(slots, curSlot, pos - 1);
        if (IsMenuRightPressed()) SelectGotoPos(slots, curSlot, pos + 1);
        s_selPos = SelectPosOf(*curSlot);
        if (s_selPos < 0) s_selPos = 0;
    }
    if (!(v && v->editMode)) {
        s_carCar += ((float)s_selPos - s_carCar) * (1.0f - expf(-9.0f * dt));
        if (fabsf(s_carCar - (float)s_selPos) < 0.002f)
            s_carCar = (float)s_selPos;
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
    if (IsKeyPressed(KEY_F) && !vinylEditing) {
        s_fichaVisible = !s_fichaVisible;
        AudioSysUiNavigate();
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
        ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f, 0.0f, 0.0f);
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

    bool vinEdit = (curSlot >= 0 && slots[curSlot].loaded
                    && slots[curSlot].vinyl.editMode);

    if (!vinEdit) {
        /* Breadcrumb + titulo (jerarquia del CONTRATO-UI: regla de tercios). */
        UIText("CARRERA RAPIDA  >  SELECCION DE COCHE", (int)(24*s), (int)(22*s),
               (int)(13*s), Fade(LIGHTGRAY, 0.85f));
        UITextTech("COCHE", (int)(24*s), (int)(38*s), (int)(34*s), UI_ACCENT);

        /* Chips de grupo: TODOS / MIS COCHES (tuneados) / STOCK. */
        int chipY = (int)(88*s), cx = (int)(24*s);
        for (int g = 0; g < CARSEL_GROUP_N; g++) {
            int n = 0;
            for (int i = 0; i < MODEL_COUNT; i++) {
                bool t = SelectCarTuned(i);
                if (g == CARSEL_TODOS || (g == CARSEL_MIOS && t)
                    || (g == CARSEL_STOCK && !t)) n++;
            }
            char lab[48];
            snprintf(lab, sizeof(lab), "%s (%d)", kGroupNames[g], n);
            int fs = (int)(15*s);
            int wd = UIMeasureText(lab, fs) + (int)(20*s);
            bool act = (g == s_group);
            Rectangle r = { (float)cx, (float)chipY, (float)wd, (float)(26*s) };
            DrawRectangleRec(r, act ? UI_ACCENT : Fade(BLACK, 0.55f));
            if (!act) DrawRectangleLinesEx(r, 1.0f, Fade(WHITE, 0.35f));
            UITextMenu(lab, cx + (int)(10*s), chipY + (int)(3*s), fs,
                       act ? BLACK : Fade(RAYWHITE, 0.85f));
            cx += wd + (int)(8*s);
        }
        UIText("TAB: grupo", cx + (int)(4*s), chipY + (int)(6*s),
               (int)(12*s), Fade(GRAY, 0.95f));
    }

    /* Continuidad del bucle: recordar el evento armado (sprint) al entrar */
    const EventoDef *aev = EventosArmada();
    if (!vinEdit && aev != NULL && strcmp(aev->pista, TrackName(TrackCurrent())) == 0) {
        char d[48];
        snprintf(d, sizeof(d), "%.44s", aev->desc[0] ? aev->desc : aev->id);
        if (strlen(aev->desc) > 44) { d[41] = '\0'; strcat(d, "..."); }
        int mn = (int)(aev->objetivo / 60.0f);
        float sc = aev->objetivo - 60.0f * mn;
        UIText(TextFormat("Evento armado: %s  -  objetivo %d:%05.2f", d, mn, sc),
               (int)(24*s), (int)(124*s), (int)(14*s), UI_ACCENT);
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

    /* Carrusel de tarjetas abajo (easing exponencial, como el de pistas). */
    if (s_listN <= 0) {
        SelectRebuildList(curSlot);
        s_carCar = (float)s_selPos;
    }
    int posCur = SelectPosOf(curSlot);
    float cw = 132*s, chh = 84*s, gap = 10*s;
    float yTop = (float)sh - 148*s;
    float cx0 = (float)sw/2.0f - cw/2.0f;
    for (int k = 0; k < s_listN; k++) {
        float off = (float)k - s_carCar;
        if (fabsf(off) > 4.5f) continue;
        bool act = (k == posCur);
        float aoff = (off < 0.0f) ? -off : off;
        float lift = aoff * 6.0f * s;
        float a2 = (aoff > 2.0f) ? 2.0f : aoff;
        float w = cw * (1.0f - 0.06f * a2), hh = chh * (1.0f - 0.06f * a2);
        Rectangle r = { cx0 + off * (cw + gap) + (cw - w) * 0.5f, yTop + lift,
                        w, hh };
        DrawRectangleRec(r, act ? Fade(BLACK, 0.78f) : Fade(BLACK, 0.45f));
        DrawRectangleLinesEx(r, act ? 2.0f : 1.0f,
                             act ? UI_ACCENT : Fade(WHITE, 0.28f));
        int ci = s_list[k];
        bool tuned = SelectCarTuned(ci);
        const char *disp = ModelDisplayName(ci);
        char nm[64] = "?";
        if (disp) snprintf(nm, sizeof(nm), "%.60s", disp);
        int nfs = (int)(13*s);
        while (nfs > 8 && UIMeasureText(nm, nfs) > (int)(w - 12*s)) nfs -= 1;
        UITextMenu(nm, (int)(r.x + 6*s), (int)(r.y + 8*s), nfs,
                   act ? RAYWHITE : Fade(RAYWHITE, 0.7f));
        bool hasThumb = false;
        Texture2D th = SelectCarThumb(ci, &hasThumb);
        if (hasThumb) {
            float tw = w - 14*s, thh = 34*s;
            float k = ((float)th.width / th.height > tw / thh)
                          ? tw / (float)th.width : thh / (float)th.height;
            float dw = (float)th.width * k, dh = (float)th.height * k;
            Rectangle dst = { r.x + (w - dw) * 0.5f, r.y + 24*s, dw, dh };
            DrawTexturePro(th,
                           (Rectangle){ 0, 0, (float)th.width, (float)th.height },
                           dst, (Vector2){ 0, 0 }, 0.0f,
                           act ? WHITE : Fade(WHITE, 0.75f));
        }
        const CarBuild *bi = PartsBuildFor(ci);
        if (bi) {
            UITextTech(TextFormat("%d CV", PartsPowerHp(bi)),
                       (int)(r.x + 6*s), (int)(r.y + r.height - 22*s),
                       (int)(13*s), act ? UI_ACCENT : Fade(UI_ACCENT, 0.7f));
        }
        if (tuned) {
            const char *tag = "TUNEADO";
            int tw = UIMeasureText(tag, (int)(10*s));
            DrawRectangle((int)(r.x + r.width) - tw - (int)(12*s),
                          (int)(r.y + r.height) - (int)(18*s),
                          tw + (int)(8*s), (int)(14*s), Fade(UI_ACCENT, 0.9f));
            UIText(tag, (int)(r.x + r.width) - tw - (int)(8*s),
                   (int)(r.y + r.height) - (int)(17*s), (int)(10*s), BLACK);
        }
    }
    if (s_listN > 1) {
        char nb[24];
        snprintf(nb, sizeof(nb), "%d / %d", posCur + 1, s_listN);
        UIText(nb, sw/2 - UIMeasureText(nb, (int)(12*s))/2,
               (int)(yTop - (int)(16*s)), (int)(12*s), Fade(LIGHTGRAY, 0.9f));
    }
    UITextTech(name, sw/2 - UIMeasureText(name, (int)(24*s))/2,
               sh - (int)(200*s), (int)(24*s), RAYWHITE);

    if (curSlot >= 0 && slots[curSlot].loaded) {
        const TuningState *tu = &slots[curSlot].tuning;
        char sub[256];
        snprintf(sub, sizeof(sub), "tinte: %s   |   aleron: %s (%s)   |   llantas: %s",
                 slots[curSlot].tintName, TuningSpoilerName(tu->spoiler),
                 TuningSpoilerColorName(tu->colorIdx), TuningWheelName(tu->wheelSet));
        UIText(sub, sw/2 - UIMeasureText(sub, (int)(14*s))/2,
               sh - (int)(224*s), (int)(14*s), Fade(SKYBLUE, 0.95f));
    }

    if (curSlot >= 0 && slots[curSlot].loaded && slots[curSlot].vinyl.editMode) {
        const VinylState *v = &slots[curSlot].vinyl;
        int px = (int)(40*s), py = (int)(90*s);
        int pw = (int)(330*s), ph = (int)(170*s);
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                             1.5f, Fade(SKYBLUE, 0.9f));
        int dy = py + (int)(16*s);
        UIText("MODO VINILO", px + (int)(14*s), dy, (int)(17*s), SKYBLUE);
        /* miniatura del decal de la capa activa */
        VinylClampActive((VinylState *)v);
        const VinylLayer *lay = &v->lay[v->active];
        int pvIdx = (v->layCount > 0) ? lay->decal
                                      : (VinylCount() > 0 ? 0 : -1);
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
        UIText(TextFormat("capa %d/%d: %s", v->active + 1, v->layCount,
                          (v->layCount > 0 && lay->decal >= 0)
                              ? VinylNameOf(lay->decal) : "(vacia)"),
               px + (int)(14*s), dy, (int)(14*s), RAYWHITE);
        dy += (int)(22*s);
        if (v->layCount > 0)
            UIText(TextFormat("pos %.2f,%.2f  esc %.2f  rot %d  flip %s",
                              lay->x, lay->y, lay->scale, lay->rotSteps * 90,
                              lay->flipH ? "si" : "no"),
                   px + (int)(14*s), dy, (int)(13*s), LIGHTGRAY);
        dy += (int)(22*s);
        if (VinylCount() <= 0)
            UIText("sin PNGs: ponlos en vinilos/ o VINYL_DIR",
                   px + (int)(14*s), dy, (int)(12*s), ORANGE);
        else if (v->layCount > 0)
            UIText("TAB: capa   DEL: borrar   flechas: mover   S/A: escala",
                   px + (int)(14*s), dy, (int)(12*s), GRAY);
        else
            UIText("anade una capa en el TALLER (pestana VINILOS)",
                   px + (int)(14*s), dy, (int)(12*s), ORANGE);
        dy += (int)(20*s);
        UIText("R: rotar 90   F: reflejar   ESC: salir",
               px + (int)(14*s), dy, (int)(12*s), GRAY);
    } else {
        UIText("IZQ/DER: coche   TAB: grupo   ENTER: correr   ESC: volver",
               sw/2 - UIMeasureText("IZQ/DER: coche   TAB: grupo   ENTER: correr   ESC: volver",
                                    (int)(13*s))/2,
               sh - (int)(44*s), (int)(13*s), Fade(LIGHTGRAY, 0.95f));
        UIText("C: tinte   V: vinilos   T/Y: aleron+color   U: llantas   F: ficha tecnica",
               sw/2 - UIMeasureText("C: tinte   V: vinilos   T/Y: aleron+color   U: llantas   F: ficha tecnica",
                                    (int)(12*s))/2,
               sh - (int)(26*s), (int)(12*s), Fade(GRAY, 0.9f));
    }

    if (curSlot >= 0 && PartsBuildFor(curSlot) && s_fichaVisible) {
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

    /* U8: barras de stats comparativas entre todos los coches. Panel
       derecho (libre de los chips de grupo); FICHA TECNICA lo sustituye
       cuando el jugador la pide con F (oculta por defecto). */
    if (curSlot >= 0 && PartsBuildFor(curSlot) && !s_fichaVisible
        && !(slots[curSlot].vinyl.editMode)) {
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

        int bx = sw - (int)(310*s), by = (int)(90*s);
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
}
