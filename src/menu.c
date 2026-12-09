#include "menu.h"
#include "input.h"
#include "track.h"
#include "ui_core.h"
#include "credits.h"
#include "capitulos.h"
#include "eventos.h"
#include "codigos.h"
#include "liga.h"
#include "save.h"
#include "audio_sys.h"
#include "dialog_ui.h"
#include <stdio.h>
#include "raylib.h"
#include <math.h>
#include <string.h>

#define FRASES_MAX 40
#define FRASE_LEN 128

static int currentMainLine = MAIN_MENU_QUICK_RACE;
static float logoTimer = 0.0f;
static bool showExitConfirm = false;
static int pauseLine = PAUSE_CONTINUE;

static char frases[FRASES_MAX][FRASE_LEN];
static int fraseCount = 0;
static int fraseIdx = 0;
static bool fraseLoaded = false;

static void LoadFrases(void) {
    if (fraseLoaded) return;
    fraseLoaded = true;
    char *text = LoadFileText("assets/data/frases.txt");
    if (text == NULL) {
        TextCopy(frases[0], "Bienvenido a 1th-finishline");
        fraseCount = 1;
        return;
    }
    fraseCount = 0;
    char *line = strtok(text, "\n");
    while (line != NULL && fraseCount < FRASES_MAX) {
        while (*line == ' ' || *line == '\r') line++;
        if (strlen(line) > 2) {
            TextCopy(frases[fraseCount], line);
            fraseCount++;
        }
        line = strtok(NULL, "\n");
    }
    UnloadFileText(text);
    if (fraseCount == 0) {
        TextCopy(frases[0], "Bienvenido a 1th-finishline");
        fraseCount = 1;
    }
    fraseIdx = GetRandomValue(0, fraseCount - 1);
}

void UpdateLogoState(GameState *state, float dt) {
    logoTimer += dt;
    if (logoTimer >= 3.0f || IsMenuConfirmPressed()) {
        if (logoTimer < 3.0f) AudioSysUiConfirm();
        *state = GAME_STATE_MENU;
    }
}

void DrawLogoState(void) {
    UIDrawMenuBackground();
    float s = UIGetScale();
    int sw = GetScreenWidth();
    float pulse = UIGetPulse();
    (void)pulse;
    UIDrawLogo("1TH-FINISHLINE", "JUEGO DE CARRERAS ARCADE", sw/2, (int)(210*s), 64*s, 20*s);
    UIDrawFooter("[ENTER] Continuar");
}

void UpdateMenuState(GameState *state) {
    LoadFrases();
    if (showExitConfirm) {
        if (IsMenuConfirmPressed()) { *state = GAME_STATE_QUIT; }
        if (IsKeyPressed(KEY_ESCAPE)) { AudioSysUiBack(); showExitConfirm = false; }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) { showExitConfirm = true; return; }
    if (IsMenuDownPressed()) { currentMainLine = (currentMainLine+1) % MAIN_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuUpPressed())   { currentMainLine = (currentMainLine-1+MAIN_MENU_COUNT) % MAIN_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        fraseIdx = GetRandomValue(0, fraseCount-1);
        switch (currentMainLine) {
            case MAIN_MENU_STORY:      *state = GAME_STATE_STORY; break;
            case MAIN_MENU_QUICK_RACE: *state = GAME_STATE_MODE_SELECT; break;
            case MAIN_MENU_GARAGE:     *state = GAME_STATE_GARAGE; break;
            case MAIN_MENU_EXTRAS:     *state = GAME_STATE_EXTRAS; break;
            case MAIN_MENU_OPTIONS:    *state = GAME_STATE_OPTIONS; break;
            case MAIN_MENU_EXIT:       *state = GAME_STATE_QUIT; break;
            default:                   break;
        }
    }
}

void DrawMenuState(void) {
    UIDrawMenuBackground();
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float pulse = UIGetPulse(), time = (float)GetTime();

    const char *cinta = ">>> 1TH-FINISHLINE >>> ARCADE RACING >>> ";
    int textW = UIMeasureText(cinta, (int)(18*s));
    float offset = fmodf(time * 80.0f, textW);
    DrawRectangle(0, 6, sw, (int)(24*s), UI_ACCENT);
    DrawRectangle(0, 6 + (int)(24*s), sw, (int)(3*s), UI_ACCENT_DIM);
    for (float x = -textW + offset; x < sw + textW; x += textW)
        UIText(cinta, (int)x, 10, (int)(18*s), BLACK);

    UIDrawLogo("1TH-FINISHLINE", "ARCADE RACING", sw/2, (int)(42*s), 46*s, 17*s);

    int fraseFont = (int)(13*s);
    /* frases.txt es data-driven: recortar la frase al ancho de pantalla */
    char frase[FRASE_LEN + 4];
    snprintf(frase, sizeof(frase), "%s", frases[fraseIdx]);
    int maxFraseW = sw - (int)(64*s);
    while (frase[0] && UIMeasureText(frase, fraseFont) > maxFraseW) {
        int len = (int)strlen(frase);
        frase[len - 1] = '\0';
    }
    int fraseW = UIMeasureText(frase, fraseFont) + (int)(24*s);
    if (fraseW < 200) fraseW = 200;
    int fraseX = sw/2 - fraseW/2, fraseY = (int)(142*s), fraseH = (int)(28*s);
    DrawRectangle(fraseX, fraseY, fraseW, fraseH, Fade(BLACK, 0.5f));
    DrawRectangle(fraseX, fraseY, (int)(3*s), fraseH, UI_ACCENT);
    DrawRectangleLines(fraseX, fraseY, fraseW, fraseH, Fade(UI_ACCENT, 0.35f));
    UIText(frase, fraseX + (int)(12*s), fraseY + (int)(8*s), fraseFont, Fade(WHITE, 0.85f));

    int panelW = (int)(500*s), panelH = (int)(330*s);
    int panelX = (sw-panelW)/2, panelY = (int)(185*s);
    DrawRectangle(panelX, panelY, panelW, panelH, UI_BG_PANEL);
    DrawRectangle(panelX, panelY, (int)(5*s), panelH, UI_ACCENT);
    DrawRectangleLines(panelX, panelY, panelW, panelH, Fade(UI_ACCENT_DIM, 0.8f));

    const char *labels[] = {"MODO HISTORIA","CARRERA RAPIDA","TALLER","EXTRAS","OPCIONES","SALIR"};
    const char *descs[] = {"Campana por capitulos: la noche y sus retos","Elige modo, pista y condiciones","Piezas, pintura y vinilos con tu dinero","Estadisticas, codigos, creditos","Video, audio, controles","Cerrar el juego"};
    int startY = panelY + (int)(20*s);
    for (int i = 0; i < MAIN_MENU_COUNT; i++) {
        int y = startY + i * (int)(50*s);
        bool sel = (i == currentMainLine);
        bool isExit = (i == MAIN_MENU_EXIT);
        if (sel) {
            Color mark = isExit ? UI_DANGER : UI_ACCENT;
            DrawRectangle(panelX+10, y-5, panelW-20, (int)(40*s), Fade(mark, 0.10f+pulse*0.08f));
            DrawRectangle(panelX+10, y-5, (int)(4*s), (int)(40*s), mark);
            DrawRectangleLines(panelX+10, y-5, panelW-20, (int)(40*s), Fade(mark, 0.6f));
            int arrowOff = (int)(sinf(time*6.0f)*3.0f);
            UIText(">>", panelX+20+arrowOff, y, (int)(24*s), mark);
        }
        Color c = sel ? RAYWHITE : Fade(LIGHTGRAY, 0.78f);
        static const UIIcon icons[MAIN_MENU_COUNT] = {
            UI_ICON_CHART, UI_ICON_FLAG, UI_ICON_WRENCH, UI_ICON_CHART, UI_ICON_GEAR, UI_ICON_EXIT
        };
        UIDrawIcon(icons[i], panelX+(int)(30*s), y+(int)(2*s), (int)(20*s),
                   sel ? (isExit ? UI_DANGER : UI_ACCENT) : Fade(GRAY, 0.9f));
        UIText(labels[i], panelX+(int)(55*s), y, (int)(22*s), c);
        UIText(descs[i], panelX+(int)(55*s), y+(int)(20*s), (int)(11*s), Fade(GRAY, 0.7f));
    }

    if (showExitConfirm) {
        DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.75f));
        int bw = (int)(350*s), bh = (int)(130*s), bx = (sw-bw)/2, by = (sh-bh)/2;
        DrawRectangle(bx, by, bw, bh, UI_BG_PANEL);
        DrawRectangle(bx, by, bw, (int)(4*s), UI_DANGER);
        DrawRectangleLines(bx, by, bw, bh, Fade(UI_DANGER, 0.7f));
        UITextDisplay("SALIR DEL JUEGO", bx+bw/2-(int)(80*s), by+(int)(18*s), (int)(20*s), UI_ACCENT);
        UIText("Se perdera el progreso no guardado.", bx+bw/2-(int)(130*s), by+(int)(50*s), (int)(13*s), LIGHTGRAY);
        UIText("[ENTER] Salir    [ESC] Cancelar", bx+bw/2-(int)(120*s), by+(int)(85*s), (int)(13*s), LIME);
    }

    UIDrawFooter("[FLECHAS] Navegar    [ENTER] Seleccionar    [ESC] Salir");
}

void UpdatePauseState(GameState *state, bool *restart) {
    if (IsGameplayExitPressed()) {
        AudioSysUiConfirm();
        *state = GAME_STATE_GAMEPLAY;
        return;
    }
    if (IsMenuDownPressed()) { pauseLine = (pauseLine + 1) % PAUSE_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuUpPressed())   { pauseLine = (pauseLine - 1 + PAUSE_MENU_COUNT) % PAUSE_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        switch (pauseLine) {
            case PAUSE_CONTINUE:
                *state = GAME_STATE_GAMEPLAY;
                break;
            case PAUSE_RESTART:
                *restart = true;
                *state = GAME_STATE_GAMEPLAY;
                break;
            case PAUSE_MENU:
                *state = GAME_STATE_MENU;
                break;
            default:
                break;
        }
    }
}

void DrawPauseState(void) {
    int sw = GetScreenWidth();
    /* U13: pausa escalada (antes fija: el cheat-sheet se cortaba en
       ventanas pequenas) */
    float ps = UIGetScale();
    int titleFS = (int)(40 * ps);
    UIText("PAUSA", sw / 2 - UIMeasureText("PAUSA", titleFS) / 2,
           (int)(120 * ps), titleFS, UI_ACCENT);
    UIPanel panel = { (Rectangle){ sw/2.0f - 140.0f * ps, 200.0f * ps,
                                   280.0f * ps, 190.0f * ps },
                      Fade(BLACK, 0.75f), UI_ACCENT_DIM, 1.0f };
    UIDrawPanel(panel);
    const char *labels[] = { "CONTINUAR", "REINICIAR PISTA", "MENU PRINCIPAL" };
    int startY = (int)(220 * ps);
    for (int i = 0; i < PAUSE_MENU_COUNT; i++) {
        Color textColor = (i == pauseLine) ? UI_ACCENT : LIGHTGRAY;
        if (i == pauseLine)
            UIText(">>", sw/2 - (int)(120 * ps), startY + (int)(i * 44 * ps),
                   (int)(20 * ps), UI_ACCENT);
        UIText(labels[i], sw/2 - (int)(90 * ps), startY + (int)(i * 44 * ps),
               (int)(20 * ps), textColor);
    }
    /* H1: objetivo de campana vigente, para saber que se busca */
    {
        const CapituloDef *cur = CapitulosCurrent();
        int oy = startY + (int)(3 * 44 * ps);
        if (cur != NULL)
            UIText(TextFormat("OBJETIVO: %.36s", cur->titulo),
                   sw/2 - (int)(130 * ps), oy, (int)(13 * ps), SKYBLUE);
        else
            UIText("CAMPANA COMPLETADA - la montana es tuya",
                   sw/2 - (int)(130 * ps), oy, (int)(13 * ps), LIME);
        /* Pulido del bucle: el sprint armado tambien se recuerda en pausa */
        const EventoDef *aev = EventosArmada();
        if (aev != NULL && strcmp(aev->pista, TrackName(TrackCurrent())) == 0) {
            int mn = (int)(aev->objetivo / 60.0f);
            float sc = aev->objetivo - 60.0f * mn;
            UIText(TextFormat("RETO ARMADO: %.32s - objetivo %d:%05.2f",
                              aev->desc[0] ? aev->desc : aev->id, mn, sc),
                   sw/2 - (int)(130 * ps), oy + (int)(20 * ps),
                   (int)(13 * ps), UI_ACCENT);
        }
    }
    /* cheat-sheet de controles (U2): fuera de carrera, vive en pausa */
    {
        int cy = (int)(396 * ps);
        UIPanel ctrl = { (Rectangle){ sw/2.0f - 260.0f * ps, (float)cy,
                                      520.0f * ps, 118.0f * ps },
                         Fade(BLACK, 0.70f), (Color){ 90, 90, 110, 255 }, 1.0f };
        UIDrawPanel(ctrl);
        int x = sw/2 - (int)(246 * ps);
        int fs = (int)(15 * ps);
        int lh = (int)(22 * ps);
        UIText("W/S A/D conducir   ESPACIO freno de mano   SHIFT nitro", x, cy + (int)(12*ps), fs, LIGHTGRAY);
        UIText("R reset   C color   TAB modelo   M pasar cancion   F1 telemetria", x, cy + (int)(12*ps) + lh, fs, LIGHTGRAY);
        UIText("1-9/0 pista   PG-UP/DN escala   HOME/END altura   INS/DEL giro", x, cy + (int)(12*ps) + 2*lh, fs, LIGHTGRAY);
        UIText("F9 marcar bug   F10 volcar bugs (mundo japon)   F7 uv-flip", x, cy + (int)(12*ps) + 3*lh, fs, LIGHTGRAY);
    }
    UIDrawFooter("[ENTER] Seleccionar    [ESC] Continuar");
}

static bool s_creditsOpen = false;
static bool s_eventosOpen = false;
static int s_eventosSel = 0;
static float s_eventosScroll = 0.0f;
static bool s_statsOpen = false;
static bool s_codeOpen = false;
static char s_codeBuf[CODIGO_INPUT_MAX + 1];
static char s_codeMsg[96];
static bool s_codeMsgOk = false;
static bool s_ligaOpen = false;
static int s_ligaSel = 0;
static int s_creditsTop = 0;
static float s_creditsRepeat = 0.0f;

/* A8: tutoriales de sistemas (escenas del motor de dialogos). */
static bool s_tutOpen = false;
static int s_tutSel = 0;
static const char *kTutNames[3] = {
    "EL TALLER: pestanas y compras",
    "TUNING: ajustes por coche",
    "LIGA NOCTURNA: duelos y SP",
};
static const char *kTutScenes[3] = {
    "assets/dialogos/tutorial_garage.txt",
    "assets/dialogos/tutorial_tuning.txt",
    "assets/dialogos/tutorial_liga.txt",
};

#define CREDITS_VISIBLE 18

/* Segundos -> "m:ss.hh" para objetivos de eventos y records. */
static const char *FormatoReloj(float t)
{
    static char buf[16];
    if (t <= 0.0f) return "--:--";
    int min = (int)(t / 60.0f);
    snprintf(buf, sizeof(buf), "%d:%05.2f", min, t - 60.0f * min);
    return buf;
}

/* Hook de verificacion (tools/uisnap_extras): abre una subpantalla de
   EXTRAS sin input; para la pantalla de codigos permite prefijar texto
   y mensaje de feedback. screen: 0 menu, 1 eventos, 2 stats, 3 liga,
   4 codigo, 5 creditos. */
void MenuExtrasSnapOpen(int screen, const char *codePrefill, bool codeOk)
{
    s_creditsOpen = s_eventosOpen = s_statsOpen = s_codeOpen = s_ligaOpen = false;
    s_tutOpen = false;
    s_eventosSel = 0;
    s_eventosScroll = 0.0f;
    s_ligaSel = 0;
    switch (screen) {
    case 1: s_eventosOpen = true; break;
    case 2: s_statsOpen = true; break;
    case 3: s_ligaOpen = true; s_ligaSel = 0; break;
    case 4:
        s_codeOpen = true;
        s_codeBuf[0] = '\0';
        s_codeMsg[0] = '\0';
        s_codeMsgOk = false;
        if (codePrefill) {
            snprintf(s_codeBuf, sizeof(s_codeBuf), "%s", codePrefill);
            snprintf(s_codeMsg, sizeof(s_codeMsg), codeOk ?
                     "CODIGO ACEPTADO: +$500" : "CODIGO NO VALIDO");
            s_codeMsgOk = codeOk;
        }
        break;
    case 5: s_creditsOpen = true; break;
    case 6: s_tutOpen = true; s_tutSel = 0; break;
    default: break;
    }
}

void UpdateExtrasState(GameState *state) {
    EventosDisarm();
    if (s_tutOpen) {
        if (IsMenuDownPressed()) { s_tutSel = (s_tutSel + 1) % 3; AudioSysUiNavigate(); }
        if (IsMenuUpPressed())   { s_tutSel = (s_tutSel + 2) % 3; AudioSysUiNavigate(); }
        if (IsMenuConfirmPressed()) {
            AudioSysUiConfirm();
            DialogUiSetReturnState(GAME_STATE_EXTRAS);
            DialogUiLoad(kTutScenes[s_tutSel]);
            s_tutOpen = false;
            *state = GAME_STATE_DIALOG;
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_T)) {
            AudioSysUiBack();
            s_tutOpen = false;
        }
        return;
    }
    if (s_ligaOpen) {
        int n = LigaCount();
        if (IsMenuDownPressed() && n > 0) { s_ligaSel = (s_ligaSel + 1) % n; AudioSysUiNavigate(); }
        if (IsMenuUpPressed() && n > 0)   { s_ligaSel = (s_ligaSel - 1 + n) % n; AudioSysUiNavigate(); }
        if (IsMenuConfirmPressed() && n > 0 && s_ligaSel < n) {
            const LigaEntry *e = LigaGet(s_ligaSel);
            for (int i = 0; i < TrackCount(); i++) {
                if (strcmp(TrackName(i), e->pista) == 0) {
                    AudioSysUiConfirm();
                    TrackSelect(i);
                    *state = GAME_STATE_CAR_SELECT;
                    return;
                }
            }
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_L)) {
            AudioSysUiBack();
            s_ligaOpen = false;
        }
        return;
    }
    if (s_statsOpen) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_S)) {
            AudioSysUiBack();
            s_statsOpen = false;
        }
        return;
    }
    if (s_eventosOpen) {
        int nev = EventosCount();
        if (nev > 0) {
            if (IsMenuDownPressed()) { s_eventosSel = (s_eventosSel + 1) % nev; AudioSysUiNavigate(); }
            if (IsMenuUpPressed())   { s_eventosSel = (s_eventosSel - 1 + nev) % nev; AudioSysUiNavigate(); }
            if (IsMenuConfirmPressed()) {
                const EventoDef *ev = EventosGet(s_eventosSel);
                for (int i = 0; i < TrackCount(); i++) {
                    if (strcmp(TrackName(i), ev->pista) == 0) {
                        AudioSysUiConfirm();
                        EventosArm(ev->id);
                        TrackSelect(i);
                        s_eventosOpen = false;
                        *state = GAME_STATE_CAR_SELECT;
                        return;
                    }
                }
            }
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_E)) {
            AudioSysUiBack();
            s_eventosOpen = false;
        }
        return;
    }
    if (s_codeOpen) {
        int ch = GetCharPressed();
        while (ch > 0) {
            if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) {
                int n = (int)strlen(s_codeBuf);
                if (n < CODIGO_INPUT_MAX) {
                    s_codeBuf[n] = (char)ch;
                    s_codeBuf[n + 1] = '\0';
                    s_codeMsg[0] = '\0';
                }
            }
            ch = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && s_codeBuf[0])
            s_codeBuf[strlen(s_codeBuf) - 1] = '\0';
        if (IsMenuConfirmPressed()) {
            s_codeMsgOk = CodigosRedeem(s_codeBuf, s_codeMsg, (int)sizeof(s_codeMsg));
            if (s_codeMsgOk) s_codeBuf[0] = '\0';
        }
        /* BACKSPACE solo borra; G es una letra mas del codigo: se sale con
           ESC (o con G solo si el buffer esta vacio) */
        if (IsKeyPressed(KEY_ESCAPE) || (IsKeyPressed(KEY_G) && s_codeBuf[0] == '\0')) {
            AudioSysUiBack();
            s_codeOpen = false;
        }
        return;
    }
    if (!s_creditsOpen) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
            AudioSysUiBack();
            *state = GAME_STATE_MENU;
        }
        if (IsKeyPressed(KEY_C)) {
            if (CreditsCount() <= 0) CreditsLoad("assets/data/creditos.txt");
            s_creditsOpen = true;
            s_creditsTop = 0;
        }
        if (IsKeyPressed(KEY_E)) {
            s_eventosOpen = true;
            s_eventosSel = 0;
        }
        if (IsKeyPressed(KEY_S))
            s_statsOpen = true;
        if (IsKeyPressed(KEY_T)) {
            s_tutOpen = true;
            s_tutSel = 0;
        }
        if (IsKeyPressed(KEY_L)) {
            s_ligaOpen = true;
            s_ligaSel = 0;
        }
        if (IsKeyPressed(KEY_G)) {
            s_codeOpen = true;
            s_codeBuf[0] = '\0';
            s_codeMsg[0] = '\0';
        }
        if (IsMenuConfirmPressed()) {
            /* H6: repite la intro del ultimo capitulo completado (recap);
               si no hay ninguno, la intro general. */
            char escena[160] = "assets/dialogos/intro.txt";
            const CapituloDef *cur = CapitulosCurrent();
            if (cur != NULL) {
                int idx = (int)(cur - CapitulosGet(0));
                if (idx > 0 && CapitulosGet(idx - 1)->intro[0] != '\0')
                    snprintf(escena, sizeof(escena), "%s",
                             CapitulosGet(idx - 1)->intro);
            } else if (CapitulosCount() > 0) {
                snprintf(escena, sizeof(escena), "%s",
                         CapitulosGet(CapitulosCount() - 1)->intro);
            }
            DialogUiSetReturnState(GAME_STATE_EXTRAS);
            DialogUiLoad(escena);
            *state = GAME_STATE_DIALOG;
        }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_C)) {
        AudioSysUiBack();
        s_creditsOpen = false;
        return;
    }
    int max = CreditsCount() - CREDITS_VISIBLE;
    if (max < 0) max = 0;
    float dt = GetFrameTime();
    s_creditsRepeat -= dt;
    int dir = 0;
    if (IsMenuDownPressed() || IsKeyPressed(KEY_PAGE_DOWN)) dir = 1;
    else if (IsMenuUpPressed() || IsKeyPressed(KEY_PAGE_UP)) dir = -1;
    else if (IsKeyDown(KEY_DOWN) && s_creditsRepeat <= 0.0f) { dir = 1; s_creditsRepeat = 0.06f; }
    else if (IsKeyDown(KEY_UP) && s_creditsRepeat <= 0.0f) { dir = -1; s_creditsRepeat = 0.06f; }
    if (dir != 0) {
        s_creditsTop += dir * (IsKeyDown(KEY_LEFT_SHIFT) ? 8 : 1);
        if (s_creditsTop < 0) s_creditsTop = 0;
        if (s_creditsTop > max) s_creditsTop = max;
    }
}

void DrawExtrasState(void) {
    float s = UIGetScale();
    if (s_tutOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("TUTORIALES DE SISTEMAS",
               sw/2 - UIMeasureText("TUTORIALES DE SISTEMAS", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(90*s);
        for (int i = 0; i < 3; i++) {
            bool sel = (i == s_tutSel);
            if (sel)
                UIText(">", (int)(90*s), y, (int)(18*s), UI_ACCENT);
            UIText(kTutNames[i], (int)(120*s), y, (int)(18*s),
                   sel ? UI_ACCENT : RAYWHITE);
            y += (int)(44*s);
        }
        y += (int)(20*s);
        UIText("Cada tutorial es una escena de dialogo del motor de historia.",
               (int)(90*s), y, (int)(14*s), SKYBLUE);
        UIDrawFooter("[ARRIBA/ABAJO] elegir   [ENTER] ver   [T/ESC] Volver");
        return;
    }
    if (s_ligaOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("LIGA NOCTURNA",
               sw/2 - UIMeasureText("LIGA NOCTURNA", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(70*s);
        char buf[160];
        int n = LigaCount(), done = LigaDoneCount();
        snprintf(buf, sizeof(buf), "TEMPORADA: %d/%d rivales vencidos", done, n);
        UIText(buf, (int)(24*s), y, (int)(18*s), done >= n && n > 0 ? LIME : UI_ACCENT);
        y += (int)(36*s);
        for (int i = 0; i < n; i++) {
            const LigaEntry *e = LigaGet(i);
            if (i == s_ligaSel)
                UIText(">", (int)(24*s), y, (int)(16*s), UI_ACCENT);
            snprintf(buf, sizeof(buf), "%d. %s", i + 1, e->nombre);
            UIText(buf, (int)(40*s), y, (int)(16*s),
                   e->done ? LIME : (i == s_ligaSel ? UI_ACCENT : RAYWHITE));
            snprintf(buf, sizeof(buf), "%s", e->pista);
            UIText(buf, (int)(260*s), y, (int)(14*s), GRAY);
            float best = SaveGetBestRecordForTrack(e->pista);
            if (best > 0.0f) {
                int min = (int)(best / 60.0f);
                snprintf(buf, sizeof(buf), "%d:%05.2f", min, best - 60.0f * min);
                UIText(buf, (int)(430*s), y, (int)(14*s), LIGHTGRAY);
            }
            UIText(e->done ? "[VENCIDO]" : "[PENDIENTE]", (int)(530*s), y,
                   (int)(14*s), e->done ? LIME : (Color){ 255, 90, 90, 255 });
            y += (int)(28*s);
        }
        y += (int)(16*s);
        if (n > 0 && done >= n)
            UIText("CAMPEON DE LA TEMPORADA. La montana es tuya.",
                   (int)(24*s), y, (int)(15*s), LIME);
        else
            UIText("Vence el duelo de cada pista para subir en la liga.",
                   (int)(24*s), y, (int)(14*s), SKYBLUE);
        UIDrawFooter("[ARRIBA/ABAJO] elegir   [ENTER] correr   [L/ESC] Volver");
        return;
    }
    if (s_statsOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("ESTADISTICAS",
               sw/2 - UIMeasureText("ESTADISTICAS", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(70*s);
        char buf[160];
        int nev = EventosCount();
        int hev = 0;
        for (int i = 0; i < nev; i++)
            if (EventosGet(i)->done) hev++;
        snprintf(buf, sizeof(buf), "Dinero: $%d    Slot: %d/%d",
                 SaveGetMoney(), SaveGetSlot() + 1, SaveSlotCount());
        UIText(buf, (int)(24*s), y, (int)(18*s), UI_ACCENT);
        y += (int)(30*s);
        snprintf(buf, sizeof(buf), "Vueltas totales: %d", CapitulosTotalLaps());
        UIText(buf, (int)(24*s), y, (int)(16*s), RAYWHITE);
        y += (int)(24*s);
        snprintf(buf, sizeof(buf), "Campana: %d/%d capitulos    Eventos: %d/%d",
                 CapitulosDoneCount(), CapitulosCount(), hev, nev);
        UIText(buf, (int)(24*s), y, (int)(16*s), RAYWHITE);
        y += (int)(24*s);
        snprintf(buf, sizeof(buf), "Liga nocturna: %d/%d rivales    Codigos: %d/%d canjeados",
                 LigaDoneCount(), LigaCount(), CodigosDoneCount(), CodigosCount());
        UIText(buf, (int)(24*s), y, (int)(16*s), RAYWHITE);
        y += (int)(36*s);
        UIText("RECORDS POR PISTA", (int)(24*s), y, (int)(16*s), SKYBLUE);
        y += (int)(26*s);
        for (int i = 0; i < TrackCount(); i++) {
            float best = SaveGetBestRecordForTrack(TrackName(i));
            char tbuf[16];
            if (best > 0.0f) {
                int min = (int)(best / 60.0f);
                snprintf(tbuf, sizeof(tbuf), "%d:%05.2f", min, best - 60.0f * min);
            } else {
                snprintf(tbuf, sizeof(tbuf), "--:--");
            }
            snprintf(buf, sizeof(buf), "%-24s %s", TrackName(i), tbuf);
            UIText(buf, (int)(24*s), y, (int)(15*s), best > 0.0f ? LIGHTGRAY : GRAY);
            y += (int)(22*s);
        }
        UIDrawFooter("[S/ESC] Volver");
        return;
    }
    if (s_eventosOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("EVENTOS SANDBOX",
               sw/2 - UIMeasureText("EVENTOS SANDBOX", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int nev = EventosCount();
        if (nev <= 0) {
            UIText("no hay eventos (assets/data/eventos.txt)",
                   (int)(24*s), (int)(70*s), (int)(14*s), GRAY);
        }
        /* F1: scroll auto-siguiente; con 16+ eventos la lista desborda la
           pantalla y sin scroll los ultimos eslabones eran inalcanzables. */
        float viewTop = 70.0f * s;
        float viewBot = (float)sh - 40.0f * s;
        float top[EVENTO_MAX];
        float cy = 70.0f * s;
        for (int i = 0; i < nev && i < EVENTO_MAX; i++) {
            top[i] = cy;
            cy += (44.0f + (!EventosReqCumplido(EventosGet(i)) ? 20.0f : 0.0f)) * s;
        }
        float hintY = cy + 10.0f * s;
        float contentBot = hintY + 18.0f * s;
        int sel = (s_eventosSel >= 0 && s_eventosSel < nev) ? s_eventosSel : 0;
        if (top[sel] - s_eventosScroll < viewTop)
            s_eventosScroll = top[sel] - viewTop;
        if (top[sel] + 48.0f * s - s_eventosScroll > viewBot)
            s_eventosScroll = top[sel] + 48.0f * s - viewBot;
        float maxScroll = contentBot - viewBot;
        if (maxScroll < 0.0f) maxScroll = 0.0f;
        if (s_eventosScroll < 0.0f) s_eventosScroll = 0.0f;
        if (s_eventosScroll > maxScroll) s_eventosScroll = maxScroll;
        for (int i = 0; i < nev && i < EVENTO_MAX; i++) {
            const EventoDef *ev = EventosGet(i);
            float ty = top[i] - s_eventosScroll;
            if (ty > viewBot || ty + 64.0f * s < viewTop) continue;
            int y = (int)ty;
            Color tagCol = LIGHTGRAY;
            const char *tag = ev->tipo;
            if (!strcmp(ev->tipo, "duelo")) { tag = "DUELO"; tagCol = (Color){ 255, 120, 90, 255 }; }
            else if (!strcmp(ev->tipo, "tiempo")) { tag = "CRONO"; tagCol = SKYBLUE; }
            else if (!strcmp(ev->tipo, "entrega")) { tag = "ENTREGA"; tagCol = ORANGE; }
            else if (!strcmp(ev->tipo, "sprint")) { tag = "SPRINT"; tagCol = UI_ACCENT; }
            /* F1: los eventos bloqueados por requisito se muestran sin
               acento ni resaltado, con su cadena indicada. */
            bool locked = !EventosReqCumplido(ev);
            Color col = locked ? GRAY : (ev->done ? GRAY : (i == s_eventosSel ? RAYWHITE : tagCol));
            char buf[192];
            if (i == s_eventosSel && !locked) UIText(">", (int)(14*s), y, (int)(15*s), UI_ACCENT);
            snprintf(buf, sizeof(buf), "%s[%s]  %s  ($%d)",
                     locked ? "[BLOQUEADO] " : (ev->done ? "[HECHO] " : ""), tag,
                     ev->desc[0] ? ev->desc : ev->id, ev->recompensa);
            UIText(buf, (int)(24*s), y, (int)(15*s), col);
            y += (int)(20*s);
            if (!strcmp(ev->tipo, "sprint")) {
                int pct = (int)(ev->meta * 100.0f + 0.5f);
                snprintf(buf, sizeof(buf), "    %s   meta al %d%% de la ruta   objetivo %s",
                         ev->pista, pct, FormatoReloj(ev->objetivo));
            } else if (!strcmp(ev->tipo, "duelo")) {
                snprintf(buf, sizeof(buf), "    %s   rival: %s   objetivo %s",
                         ev->pista, ev->rivalName[0] ? ev->rivalName : "?",
                         FormatoReloj(ev->objetivo));
            } else {
                snprintf(buf, sizeof(buf), "    %s   objetivo %s",
                         ev->pista, FormatoReloj(ev->objetivo));
            }
            UIText(buf, (int)(24*s), y, (int)(13*s), ev->done ? GRAY : GRAY);
            y += (int)(20*s);
            if (locked) {
                snprintf(buf, sizeof(buf), "    requiere: %s",
                         ev->req[0] ? ev->req : "?");
                UIText(buf, (int)(24*s), y, (int)(13*s), GRAY);
            }
            y += (int)(24*s);
        }
        UIText("ENTER corre el evento en su pista (pasando por el garaje)",
               (int)(24*s), (int)(hintY - s_eventosScroll), (int)(13*s), SKYBLUE);
        UIDrawFooter("[ARRIBA/ABAJO] elegir   [ENTER] correr   [E/ESC] Volver");
        return;
    }
    if (s_creditsOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("CREDITOS DE ASSETS",
               sw/2 - UIMeasureText("CREDITOS DE ASSETS", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(66*s);
        int lineH = (int)(21*s);
        int n = CreditsCount();
        if (n <= 0) {
            UIText("creditos no disponibles (assets/data/creditos.txt)",
                   sw/2 - UIMeasureText("creditos no disponibles", (int)(14*s))/2,
                   sh/2, (int)(14*s), GRAY);
        } else {
            for (int k = 0; k < CREDITS_VISIBLE; k++) {
                int idx = s_creditsTop + k;
                if (idx >= n) break;
                const char *txt = CreditsLine(idx);
                if (!txt) break;
                bool hdr = CreditsLineIsHeader(idx);
                int fs = (int)((hdr ? 16.0f : 14.0f) * s);
                UIText(txt, (int)(24*s), y, fs, hdr ? UI_ACCENT : LIGHTGRAY);
                y += lineH + (hdr ? (int)(8*s) : 0);
            }
        }
        UIDrawFooter("[ARRIBA/ABAJO] scroll   [SHIFT] rapido   [C/ESC] Volver");
        return;
    }
    UIDrawOptionsBackground();
    UIDrawTitle("EXTRAS", "Estadisticas, codigos y mas", 28, 14);
    UIText("HISTORIA / CAMPANA - [ENTER] (repite la ultima intro)", 100, (int)(180*s), (int)(22*s), UI_ACCENT);
    UIText("EVENTOS SANDBOX - [E]", 100, (int)(240*s), (int)(22*s), UI_ACCENT);
    UIText("ESTADISTICAS - [S]", 100, (int)(270*s), (int)(22*s), UI_ACCENT);
    UIText("LIGA NOCTURNA - [L]", 100, (int)(300*s), (int)(22*s), UI_ACCENT);
    UIText("INGRESAR CODIGO - [G]", 100, (int)(330*s), (int)(22*s), UI_ACCENT);
    UIText("TUTORIALES DE SISTEMAS - [T]", 100, (int)(360*s), (int)(22*s), UI_ACCENT);
    UIText("CREDITOS DE ASSETS - [C]", 100, (int)(390*s), (int)(22*s), LIGHTGRAY);
    if (s_codeOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("INGRESAR CODIGO",
               sw/2 - UIMeasureText("INGRESAR CODIGO", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(110*s);
        UIText("Escribe el codigo (A-Z, 0-9):", (int)(24*s), y, (int)(16*s), LIGHTGRAY);
        y += (int)(34*s);
        DrawRectangleLines((int)(24*s), y, (int)(420*s), (int)(40*s), UI_ACCENT);
        float t = GetTime();
        char cursor[4];
        snprintf(cursor, sizeof(cursor), ((int)(t * 2.0f) % 2) ? "_" : " ");
        char shown[CODIGO_INPUT_MAX + 4];
        snprintf(shown, sizeof(shown), "%s%s", s_codeBuf, cursor);
        UIText(shown, (int)(34*s), y + (int)(9*s), (int)(20*s), RAYWHITE);
        y += (int)(70*s);
        if (s_codeMsg[0])
            UIText(s_codeMsg, (int)(24*s), y, (int)(16*s), s_codeMsgOk ? LIME : (Color){ 255, 90, 90, 255 });
        y += (int)(40*s);
        UIText("ENTER canjear   [BACKSPACE] borrar   [ESC] Volver", (int)(24*s), y, (int)(14*s), SKYBLUE);
        return;
    }

    /* H1/H6: progreso de la campana por capitulos */
    {
        CapitulosLoad();
        const CapituloDef *cur = CapitulosCurrent();
        char buf[160];
        snprintf(buf, sizeof(buf), "CAMPANA: %d/%d capitulos",
                 CapitulosDoneCount(), CapitulosCount());
        UIText(buf, 100, (int)(410*s), (int)(18*s), UI_ACCENT);
        if (cur) {
            snprintf(buf, sizeof(buf), "OBJETIVO ACTUAL: %s", cur->titulo);
            UIText(buf, 100, (int)(436*s), (int)(14*s), RAYWHITE);
            snprintf(buf, sizeof(buf), "vueltas totales: %d", CapitulosTotalLaps());
            UIText(buf, 100, (int)(456*s), (int)(13*s), LIGHTGRAY);
        } else {
            UIText("CAMPANA COMPLETADA. La montana es tuya.", 100,
                   (int)(436*s), (int)(14*s), LIME);
        }

        int nev = EventosCount();
        int hev = 0;
        for (int i = 0; i < nev; i++)
            if (EventosGet(i)->done) hev++;
        snprintf(buf, sizeof(buf), "EVENTOS: %d/%d completados", hev, nev);
        UIText(buf, 100, (int)(480*s), (int)(15*s), SKYBLUE);
        const EventoDef *ev = NULL;
        for (int i = 0; i < nev && !ev; i++)
            if (!EventosGet(i)->done) ev = EventosGet(i);
        if (ev) {
            snprintf(buf, sizeof(buf), "disponible: %s ($%d)",
                     ev->desc[0] ? ev->desc : ev->id, ev->recompensa);
            UIText(buf, 100, (int)(500*s), (int)(12*s), LIGHTGRAY);
        }
    }

    UIDrawFooter("[ESC] Volver");
}
/* ---- MODO HISTORIA (campana por capitulos, separada de carrera rapida) ---- */

static int s_storySel = 0;

void UpdateStoryState(GameState *state)
{
    int n = CapitulosCount();
    if (n > 0) {
        if (IsMenuDownPressed()) { s_storySel = (s_storySel + 1) % n; AudioSysUiNavigate(); }
        if (IsMenuUpPressed())   { s_storySel = (s_storySel - 1 + n) % n; AudioSysUiNavigate(); }
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        *state = GAME_STATE_MENU;
        return;
    }
    if (IsMenuConfirmPressed() && n > 0) {
        AudioSysUiConfirm();
        /* Lanza la escena de intro del capitulo seleccionado (o la intro
           general si no tiene escena propia). Al cerrar vuelve al menu. */
        const CapituloDef *cap = CapitulosGet(s_storySel);
        char escena[160] = "assets/dialogos/intro.txt";
        if (cap != NULL && cap->intro[0] != '\0')
            snprintf(escena, sizeof(escena), "%s", cap->intro);
        DialogUiSetReturnState(GAME_STATE_MENU);
        DialogUiLoad(escena);
        *state = GAME_STATE_DIALOG;
    }
}

static void StoryTriggerDesc(const CapituloDef *cap, char *buf, int bufN)
{
    if (strcmp(cap->triggerTipo, "record") == 0)
        snprintf(buf, bufN, "Objetivo: record en %.60s <= %d.%02d s",
                 cap->triggerClave, cap->triggerValor / 100,
                 cap->triggerValor % 100);
    else if (strcmp(cap->triggerTipo, "dinero") == 0)
        snprintf(buf, bufN, "Objetivo: acumular $%d", cap->triggerValor);
    else if (strcmp(cap->triggerTipo, "vueltas") == 0)
        snprintf(buf, bufN, "Objetivo: completar %d vueltas", cap->triggerValor);
    else if (strcmp(cap->triggerTipo, "liga") == 0)
        snprintf(buf, bufN, "Objetivo: vencer %d rivales de la liga", cap->triggerValor);
    else
        snprintf(buf, bufN, "Objetivo: %s %d", cap->triggerTipo, cap->triggerValor);
}

void DrawStoryState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    UIDrawMenuBackground();

    UIText("1TH-FINISHLINE", sw/2 - UIMeasureText("1TH-FINISHLINE", (int)(15*s))/2,
           (int)(26*s), (int)(15*s), LIGHTGRAY);
    UIText("MODO HISTORIA", sw/2 - UIMeasureText("MODO HISTORIA", (int)(40*s))/2,
           (int)(48*s), (int)(40*s), UI_ACCENT);

    int n = CapitulosCount();
    float pulse = UIGetPulse();
    int listX = (int)(70*s), listY = (int)(126*s), rowStep = (int)(46*s);
    int visible = 7;
    if (s_storySel < 0) s_storySel = 0;
    if (n > 0 && s_storySel >= n) s_storySel = n - 1;
    int scroll = 0;
    if (n > visible) {
        scroll = s_storySel - visible / 2;
        if (scroll < 0) scroll = 0;
        if (scroll > n - visible) scroll = n - visible;
    }
    int shown = n - scroll;
    if (shown > visible) shown = visible;
    const CapituloDef *cur = CapitulosCurrent();
    for (int row = 0; row < shown; row++) {
        int i = scroll + row;
        int y = listY + row * rowStep;
        const CapituloDef *cap = CapitulosGet(i);
        bool done = CapitulosIsDone(cap->id);
        bool isCur = (cur != NULL && strcmp(cur->id, cap->id) == 0);
        bool isSel = (i == s_storySel);
        Color marca = done ? LIME : (isCur ? UI_ACCENT : Fade(GRAY, 0.5f));
        if (isSel) {
            DrawRectangle(listX - (int)(12*s), y - (int)(9*s), (int)(560*s), (int)(40*s),
                          Fade(UI_ACCENT, 0.18f + pulse * 0.10f));
            DrawRectangle(listX - (int)(12*s), y - (int)(9*s), (int)(4*s), (int)(40*s), marca);
            DrawRectangleLines(listX - (int)(12*s), y - (int)(9*s), (int)(560*s), (int)(40*s),
                               Fade(marca, 0.55f));
            UIText(">>", listX - (int)(46*s), y, (int)(20*s), marca);
        }
        UIText(cap->titulo, listX, y, (int)(19*s),
               isSel ? RAYWHITE : (done ? Fade(LIME, 0.75f) : Fade(LIGHTGRAY, 0.75f)));
        if (done)
            UIText("COMPLETADO", listX + (int)(470*s), y + (int)(2*s), (int)(12*s), Fade(LIME, 0.9f));
        else if (isCur)
            UIText("EN CURSO", listX + (int)(470*s), y + (int)(2*s), (int)(12*s), UI_ACCENT);
        else
            UIText("PENDIENTE", listX + (int)(470*s), y + (int)(2*s), (int)(12*s), Fade(GRAY, 0.7f));
        if (isSel) {
            char tbuf[128];
            StoryTriggerDesc(cap, tbuf, sizeof(tbuf));
            UIText(tbuf, listX + (int)(14*s), y + (int)(19*s), (int)(12*s), Fade(UI_ACCENT_SOFT, 0.95f));
        }
    }

    const CapituloDef *capSel = (n > 0) ? CapitulosGet(s_storySel) : NULL;
    if (capSel != NULL) {
        const char *foot = TextFormat("[ENTER] Ver intro del capitulo   -   [ESC] Volver");
        UIText(foot, sw/2 - UIMeasureText(foot, (int)(15*s))/2, sh - (int)(36*s),
               (int)(15*s), Fade(WHITE, 0.8f));
    } else {
        UIText("Campana vacia", sw/2, sh - (int)(36*s), (int)(15*s), GRAY);
    }
}
