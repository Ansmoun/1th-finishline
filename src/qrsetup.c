#define _POSIX_C_SOURCE 200809L
#include "qrsetup.h"
#include "ui_core.h"
#include "input.h"
#include "track.h"
#include "save.h"
#include "model.h"
#include "eventos.h"
#include "audio_sys.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* Catalogo de modos (REFERENCIA-EVENTOS-PATRON.md sec.2.7: separados por
   QUE se mide). Objetivos por defecto razonables para carrera rapida. */
static const QrModo kModos[] = {
    { "CIRCUITO", "Carrera libre contra el rival de la zona",
      NULL, 0, 0.0f, 0.0f, 0 },
    { "SPRINT", "Punto a punto: llega a la meta antes del objetivo",
      "sprint", 0, 60.0f, 0.85f, 150 },
    { "CONTRARRELOJ", "Vuelta cronometrada sin rival: bate tu record",
      NULL, 1, 0.0f, 0.0f, 0 },
    { "CHECKPOINT DE VELOCIDAD", "Cruza la puerta del circuito a fondo",
      "velocidad", 0, 130.0f, 0.50f, 120 },
    { "SP-VS", "Duelo cara a cara por la trazada",
      NULL, 0, 0.0f, 0.0f, 0 },
    { "DRIFT", "Acumula puntos de derrape en una vuelta",
      "drift", 0, 800.0f, 0.0f, 150 },
};
#define QR_MODO_N ((int)(sizeof(kModos) / sizeof(kModos[0])))

const QrModo *QrModos(void) { return kModos; }
int  QrModoCount(void) { return QR_MODO_N; }

static int s_modo = 0;
static bool s_storyRun = false;

void QrSetStoryRun(bool on) { s_storyRun = on; }
bool QrStoryRun(void) { return s_storyRun; }

void QrSetModo(int idx)
{
    if (idx >= 0 && idx < QR_MODO_N) {
        s_modo = idx;
        SaveSetOptionInt("qr_modo", idx);
    }
}

int QrGetModo(void)
{
    int v = SaveGetOptionInt("qr_modo", -1);
    if (v >= 0 && v < QR_MODO_N) s_modo = v;
    if (s_modo < 0 || s_modo >= QR_MODO_N) s_modo = 0;
    return s_modo;
}

bool QrArmaEvento(void)
{
    return kModos[QrGetModo()].tipo != NULL;
}

void QrConfirmTrack(int trackIdx)
{
    const QrModo *m = &kModos[QrGetModo()];
    SaveSetOptionInt("modo", m->modoOpt);
    if (m->tipo != NULL && trackIdx >= 0 && trackIdx < TrackCount()) {
        EventoDef ev;
        memset(&ev, 0, sizeof(ev));
        snprintf(ev.id, sizeof(ev.id), "!free");
        snprintf(ev.tipo, sizeof(ev.tipo), "%s", m->tipo);
        snprintf(ev.pista, sizeof(ev.pista), "%.63s", TrackName(trackIdx));
        snprintf(ev.desc, sizeof(ev.desc), "%.127s", m->nombre);
        ev.objetivo = m->objetivo;
        ev.meta = m->meta;
        ev.recompensa = m->recompensa;
        EventosArmFree(&ev);
    } else {
        EventosDisarm();
    }
}

/* ---- SELECTOR DE MODO ---- */

void UpdateModeSelectState(GameState *state)
{
    if (IsMenuUpPressed())   { QrSetModo((QrGetModo() - 1 + QR_MODO_N) % QR_MODO_N); AudioSysUiNavigate(); }
    if (IsMenuDownPressed()) { QrSetModo((QrGetModo() + 1) % QR_MODO_N); AudioSysUiNavigate(); }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        *state = GAME_STATE_MENU;
        return;
    }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        QrSetStoryRun(false);
        EventosDisarm();
        *state = GAME_STATE_TRACK_SELECT;
    }
}

/* Icono geometrico por modo (U6): el selector ya no es una lista de
   texto plano (peticion admin). */
static UIIcon QrModoIcon(int i)
{
    const QrModo *m = &kModos[i];
    if (m->tipo != NULL && strcmp(m->tipo, "sprint") == 0) return UI_ICON_FLAG;
    if (m->tipo != NULL && strcmp(m->tipo, "velocidad") == 0) return UI_ICON_GATE;
    if (m->tipo != NULL && strcmp(m->tipo, "drift") == 0) return UI_ICON_DRIFT;
    if (m->modoOpt == 1) return UI_ICON_TIMER;
    if (strstr(m->nombre, "VS") != NULL) return UI_ICON_CAR;
    return UI_ICON_CHART;
}

void DrawModeSelectState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    UIDrawMenuBackground();

    UIText("CARRERA RAPIDA", (int)(70*s), (int)(26*s), (int)(16*s), LIGHTGRAY);
    UIText("ELIGE EL MODO", (int)(70*s), (int)(48*s), (int)(40*s), UI_ACCENT);

    float pulse = UIGetPulse();
    int listX = (int)(80*s), listY = (int)(136*s), rowStep = (int)(52*s);
    int sel = QrGetModo();
    for (int i = 0; i < QR_MODO_N; i++) {
        int y = listY + i * rowStep;
        bool isSel = (i == sel);
        if (isSel) {
            DrawRectangle(listX - (int)(16*s), y - (int)(10*s), (int)(430*s), (int)(44*s),
                          Fade(UI_ACCENT, 0.20f + pulse * 0.10f));
            DrawRectangle(listX - (int)(16*s), y - (int)(10*s), (int)(4*s), (int)(44*s), UI_ACCENT);
            DrawRectangleLines(listX - (int)(16*s), y - (int)(10*s), (int)(430*s), (int)(44*s),
                               Fade(UI_ACCENT, 0.55f));
        }
        UIDrawIcon(QrModoIcon(i), listX, y + (int)(2*s), (int)(26*s),
                   isSel ? UI_ACCENT : Fade(LIGHTGRAY, 0.7f));
        UIText(kModos[i].nombre, listX + (int)(40*s), y - (int)(2*s), (int)(20*s),
               isSel ? RAYWHITE : Fade(LIGHTGRAY, 0.8f));
        UIText(kModos[i].desc, listX + (int)(40*s), y + (int)(20*s), (int)(12*s),
               isSel ? Fade(UI_ACCENT_SOFT, 0.95f) : Fade(GRAY, 0.65f));
    }

    /* Ficha derecha: QUE se mide, con unidad explicita (patron Initial D) */
    const QrModo *m = &kModos[sel];
    int panelX = sw - (int)(330*s) - (int)(60*s), panelY = (int)(150*s);
    int panelW = (int)(330*s), panelH = (int)(210*s);
    DrawRectangle(panelX, panelY, panelW, panelH, Fade(BLACK, 0.55f));
    DrawRectangle(panelX, panelY, (int)(4*s), panelH, UI_ACCENT);
    DrawRectangleLines(panelX, panelY, panelW, panelH, Fade(UI_ACCENT_DIM, 0.7f));
    UIDrawIcon(QrModoIcon(sel), panelX + (int)(16*s), panelY + (int)(14*s),
               (int)(24*s), UI_ACCENT);
    UITextDisplay(m->nombre, panelX + (int)(50*s), panelY + (int)(16*s),
                  (int)(18*s), UI_ACCENT);
    UIText("QUE SE MIDE", panelX + (int)(16*s), panelY + (int)(52*s),
           (int)(12*s), Fade(GRAY, 0.9f));
    /* cifra grande con unidad: el objetivo de la ficha es EXACTAMENTE el
       que evalua el evento armado en carrera (mismo objetivo/meta) */
    const char *bigVal = NULL;
    const char *objTxt = "Llegar primero";
    if (m->tipo && strcmp(m->tipo, "sprint") == 0) {
        bigVal = TextFormat("< %.0f s", m->objetivo);
        objTxt = "Meta al 85% de la ruta";
    } else if (m->tipo && strcmp(m->tipo, "velocidad") == 0) {
        bigVal = TextFormat("> %.0f km/h", m->objetivo);
        objTxt = "Puerta al 50% de la ruta";
    } else if (m->tipo && strcmp(m->tipo, "drift") == 0) {
        bigVal = TextFormat("> %.0f pts", m->objetivo);
        objTxt = "Acumulado en 1 vuelta";
    } else if (m->modoOpt == 1) {
        bigVal = "TU RECORD";
        objTxt = "Vuelta cronometrada, sin rival";
    }
    if (bigVal != NULL)
        UITextTech(bigVal, panelX + (int)(16*s), panelY + (int)(72*s),
                   (int)(30*s), RAYWHITE);
    UIText(objTxt, panelX + (int)(16*s), panelY + (int)(110*s), (int)(14*s),
           Fade(LIGHTGRAY, 0.95f));
    if (m->recompensa > 0)
        UIText(TextFormat("Recompensa: $%d", m->recompensa),
               panelX + (int)(16*s), panelY + (int)(134*s), (int)(14*s), LIME);
    UIText("Una decision por pantalla", panelX + (int)(16*s), panelY + panelH - (int)(30*s),
           (int)(11*s), Fade(GRAY, 0.7f));

    UIText("ENTER/ESPACIO: elegir pista   -   ESC: volver",
           sw/2 - UIMeasureText("ENTER/ESPACIO: elegir pista   -   ESC: volver", (int)(15*s))/2,
           sh - (int)(36*s), (int)(15*s), Fade(WHITE, 0.8f));
}

/* ---- CONDICIONES DEL EVENTO ---- */

typedef struct { const char *nombre; float valor; } CondOpt;
static const CondOpt kHoras[] = {
    { "AUTO", -1.0f }, { "MANANA", 8.0f }, { "TARDE", 17.5f }, { "NOCHE", 21.0f },
};
static const CondOpt kClimas[] = {
    { "AUTO", -1.0f }, { "DESPEJADO", 0.0f }, { "LLUVIA", 0.7f },
};
static const CondOpt kTraficos[] = {
    { "AUTO", -1.0f }, { "OFF", 0.0f }, { "LIGERO", 0.3f }, { "DENSO", 1.0f },
};
/* Tanda 0.3: coche del rival. 0 = POR PISTA (rival del catalogo),
   1 = ALEATORIO (sorteo por carrera), >=2 = coche (i-2) del catalogo. */
#define COND_RIVAL 3
#define COND_FILAS 4
static const struct {
    const char *titulo; const char *clave; const CondOpt *opts; int n;
} kFilas[COND_FILAS] = {
    { "HORA DEL DIA", "hora_sel",    kHoras,    (int)(sizeof(kHoras)/sizeof(kHoras[0])) },
    { "CLIMA",        "clima_sel",   kClimas,   (int)(sizeof(kClimas)/sizeof(kClimas[0])) },
    { "TRAFICO",      "trafico_sel", kTraficos, (int)(sizeof(kTraficos)/sizeof(kTraficos[0])) },
    { "COCHE DEL RIVAL", "rival_coche_sel", NULL, 2 + MODEL_COUNT },
};
static int s_fila = 0;

const char *QrCondNombre(int fila, int i)
{
    if (fila < 0 || fila >= COND_FILAS || i < 0 || i >= kFilas[fila].n) return "";
    if (fila == COND_RIVAL) {
        if (i == 0) return "POR PISTA";
        if (i == 1) return "ALEATORIO";
        const char *nm = ModelDisplayName(i - 2);
        return nm ? nm : "";
    }
    return kFilas[fila].opts[i].nombre;
}

int QrCondCount(int fila)
{
    return (fila >= 0 && fila < COND_FILAS) ? kFilas[fila].n : 0;
}

void UpdateEventSetupState(GameState *state)
{
    if (IsMenuUpPressed())   { s_fila = (s_fila - 1 + COND_FILAS) % COND_FILAS; AudioSysUiNavigate(); }
    if (IsMenuDownPressed()) { s_fila = (s_fila + 1) % COND_FILAS; AudioSysUiNavigate(); }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) {
        int dir = IsKeyPressed(KEY_RIGHT) ? 1 : -1;
        int v = SaveGetOptionInt(kFilas[s_fila].clave, 0);
        SaveSetOptionInt(kFilas[s_fila].clave, (v + dir + kFilas[s_fila].n) % kFilas[s_fila].n);
        AudioSysUiNavigate();
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        *state = GAME_STATE_TRACK_SELECT;
        return;
    }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        QrConfirmTrack(TrackCurrent());
        *state = GAME_STATE_CAR_SELECT;
    }
}

void DrawEventSetupState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    UIDrawMenuBackground();

    const QrModo *m = &kModos[QrGetModo()];
    const char *ctx = TextFormat("%s  -  %s", m->nombre, TrackName(TrackCurrent()));
    UIText(ctx, sw/2 - UIMeasureText(ctx, (int)(15*s))/2, (int)(26*s), (int)(15*s), LIGHTGRAY);
    UIText("CONDICIONES DEL EVENTO",
           sw/2 - UIMeasureText("CONDICIONES DEL EVENTO", (int)(40*s))/2,
           (int)(48*s), (int)(40*s), UI_ACCENT);

    float pulse = UIGetPulse();
    int rowX = (int)(120*s), rowY = (int)(150*s), rowStep = (int)(64*s);
    for (int f = 0; f < COND_FILAS; f++) {
        int y = rowY + f * rowStep;
        bool isSel = (f == s_fila);
        int v = SaveGetOptionInt(kFilas[f].clave, 0);
        if (isSel) {
            DrawRectangle(rowX - (int)(16*s), y - (int)(12*s), (int)(520*s), (int)(50*s),
                          Fade(UI_ACCENT, 0.16f + pulse * 0.10f));
            DrawRectangle(rowX - (int)(16*s), y - (int)(12*s), (int)(4*s), (int)(50*s), UI_ACCENT);
        }
        UIText(kFilas[f].titulo, rowX, y, (int)(18*s), isSel ? RAYWHITE : Fade(LIGHTGRAY, 0.8f));
        Color vc = isSel ? UI_ACCENT : Fade(GRAY, 0.85f);
        UIText("<", rowX + (int)(250*s), y, (int)(20*s), isSel ? vc : Fade(GRAY, 0.4f));
        UIText(QrCondNombre(f, v), rowX + (int)(285*s), y, (int)(22*s), vc);
        UIText(">", rowX + (int)(470*s), y, (int)(20*s), isSel ? vc : Fade(GRAY, 0.4f));
    }

    const char *foot = "[IZQ/DER] Cambiar   -   [ENTER] Elegir coche   -   [ESC] Volver";
    UIText(foot, sw/2 - UIMeasureText(foot, (int)(14*s))/2,
           sh - (int)(36*s), (int)(14*s), Fade(WHITE, 0.8f));
}
