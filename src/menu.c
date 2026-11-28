#include "menu.h"
#include "input.h"
#include "track.h"
#include "ui_core.h"
#include "raylib.h"
#include <math.h>
#include <string.h>

#define FRASES_MAX 40
#define FRASE_LEN 128

static int currentMainLine = MAIN_MENU_QUICK_RACE;
static float logoTimer = 0.0f;
static bool quickRaceOpen = false;
static int quickRaceSelection = 0;
static bool showExitConfirm = false;
static float submenuSlide = 0.0f;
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
    if (logoTimer >= 3.0f || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        *state = GAME_STATE_MENU;
    }
}

void DrawLogoState(void) {
    UIDrawMenuBackground();
    float s = UIGetScale();
    int sw = GetScreenWidth();
    float pulse = UIGetPulse();
    Color tc = {(unsigned char)(220+pulse*35), (unsigned char)(40+pulse*30), (unsigned char)(40+pulse*20), 255};
    const char *title = "1TH-FINISHLINE";
    DrawText(title, sw/2 - MeasureText(title, (int)(48*s))/2, (int)(200*s), (int)(48*s), tc);
    const char *sub = "JUEGO DE CARRERAS ARCADE";
    DrawText(sub, sw/2 - MeasureText(sub, (int)(16*s))/2, (int)(260*s), (int)(16*s), LIGHTGRAY);
}

void UpdateMenuState(GameState *state) {
    LoadFrases();
    if (quickRaceOpen) {
        submenuSlide += GetFrameTime()*6.0f;
        if (submenuSlide > 1.0f) submenuSlide = 1.0f;
    } else {
        submenuSlide -= GetFrameTime()*6.0f;
        if (submenuSlide < 0.0f) submenuSlide = 0.0f;
    }

    if (showExitConfirm) {
        if (IsKeyPressed(KEY_ENTER)) { *state = GAME_STATE_QUIT; }
        if (IsKeyPressed(KEY_ESCAPE)) showExitConfirm = false;
        return;
    }
    if (quickRaceOpen) {
        if (IsMenuUpPressed() || IsMenuDownPressed()) quickRaceSelection = (quickRaceSelection+1)%3;
        if (IsMenuConfirmPressed()) {
            TrackSelect(quickRaceSelection);
            quickRaceOpen = false;
            *state = GAME_STATE_GAMEPLAY;
        }
        if (IsKeyPressed(KEY_ESCAPE)) quickRaceOpen = false;
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) { showExitConfirm = true; return; }
    if (IsMenuDownPressed()) currentMainLine = (currentMainLine+1) % MAIN_MENU_COUNT;
    if (IsMenuUpPressed())   currentMainLine = (currentMainLine-1+MAIN_MENU_COUNT) % MAIN_MENU_COUNT;
    if (IsMenuConfirmPressed()) {
        fraseIdx = GetRandomValue(0, fraseCount-1);
        switch (currentMainLine) {
            case MAIN_MENU_QUICK_RACE: quickRaceOpen = true; quickRaceSelection = 0; break;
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
    int textW = MeasureText(cinta, (int)(18*s));
    float offset = fmodf(time * 80.0f, textW);
    DrawRectangle(0, 6, sw, (int)(24*s), RED);
    for (float x = -textW + offset; x < sw + textW; x += textW)
        DrawText(cinta, (int)x, 10, (int)(18*s), BLACK);

    Color tc = {(unsigned char)(220+pulse*35), (unsigned char)(40+pulse*30), (unsigned char)(40+pulse*20), 255};
    DrawText("1TH-FINISHLINE", sw/2 - MeasureText("1TH-FINISHLINE", (int)(48*s))/2, (int)(45*s), (int)(48*s), tc);
    DrawText("ARCADE RACING", sw/2 - MeasureText("ARCADE RACING", (int)(36*s))/2, (int)(95*s), (int)(36*s), GOLD);

    int fraseFont = (int)(13*s);
    int fraseW = MeasureText(frases[fraseIdx], fraseFont) + (int)(24*s);
    if (fraseW < 200) fraseW = 200;
    int fraseX = sw/2 - fraseW/2, fraseY = (int)(142*s), fraseH = (int)(28*s);
    DrawRectangle(fraseX, fraseY, fraseW, fraseH, Fade(BLACK, 0.5f));
    DrawRectangleLines(fraseX, fraseY, fraseW, fraseH, Fade(RED, 0.4f));
    DrawText(frases[fraseIdx], fraseX + (int)(12*s), fraseY + (int)(8*s), fraseFont, Fade(WHITE, 0.85f));

    int panelW = (int)(500*s), panelH = (int)(280*s);
    int panelX = (sw-panelW)/2, panelY = (int)(185*s);
    DrawRectangle(panelX, panelY, panelW, panelH, Fade(BLACK, 0.55f));
    DrawRectangleLines(panelX, panelY, panelW, panelH, RED);

    const char *labels[] = {"CARRERA RAPIDA","EXTRAS","OPCIONES","SALIR"};
    const char *descs[] = {"Elige pista y corre","Estadisticas, codigos, creditos","Video, audio, controles","Cerrar el juego"};
    int startY = panelY + (int)(20*s);
    for (int i = 0; i < MAIN_MENU_COUNT; i++) {
        int y = startY + i * (int)(50*s);
        bool sel = (i == currentMainLine);
        if (sel) {
            DrawRectangle(panelX+10, y-5, panelW-20, (int)(40*s), Fade(RED, 0.25f+pulse*0.15f));
            DrawRectangleLines(panelX+10, y-5, panelW-20, (int)(40*s), RED);
            int arrowOff = (int)(sinf(time*6.0f)*3.0f);
            DrawText(">>", panelX+20+arrowOff, y, (int)(24*s), GOLD);
        }
        Color c = sel ? RAYWHITE : LIGHTGRAY;
        DrawText(labels[i], panelX+(int)(55*s), y, (int)(22*s), c);
        DrawText(descs[i], panelX+(int)(55*s), y+(int)(20*s), (int)(11*s), Fade(GRAY, 0.7f));
    }

    if (submenuSlide > 0.01f) {
        int subW = (int)(230*s), subH = (int)(125*s);
        int subX = panelX + panelW + 5 + (int)((1.0f-submenuSlide)*50);
        int subY = startY + (int)(50*s);
        DrawRectangle(subX, subY, subW, subH, Fade(BLACK, 0.85f));
        DrawRectangleLines(subX, subY, subW, subH, RED);
        const char *qr[] = {"PISTA DE VELOCIDAD","TOUGE - AKINA","MINI CIUDAD"};
        for (int i = 0; i < 3; i++) {
            int yy = subY + (int)(8*s) + i*(int)(35*s);
            if (i == quickRaceSelection) DrawRectangle(subX+4, yy-2, subW-8, (int)(28*s), Fade(RED, 0.3f));
            DrawText(qr[i], subX+(int)(14*s), yy, (int)(15*s), (i==quickRaceSelection)?GOLD:LIGHTGRAY);
        }
    }

    if (showExitConfirm) {
        DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.75f));
        int bw = (int)(350*s), bh = (int)(130*s), bx = (sw-bw)/2, by = (sh-bh)/2;
        DrawRectangle(bx, by, bw, bh, (Color){25,25,35,255});
        DrawRectangleLines(bx, by, bw, bh, RED);
        DrawText("SALIR DEL JUEGO", bx+bw/2-(int)(80*s), by+(int)(20*s), (int)(18*s), GOLD);
        DrawText("Se perdera el progreso no guardado.", bx+bw/2-(int)(130*s), by+(int)(50*s), (int)(13*s), LIGHTGRAY);
        DrawText("[ENTER] Salir    [ESC] Cancelar", bx+bw/2-(int)(120*s), by+(int)(85*s), (int)(13*s), LIME);
    }

    UIDrawFooter("[FLECHAS] Navegar    [ENTER] Seleccionar    [ESC] Salir");
}

void UpdatePauseState(GameState *state, bool *restart) {
    if (IsGameplayExitPressed()) {
        *state = GAME_STATE_GAMEPLAY;
        return;
    }
    if (IsMenuDownPressed()) pauseLine = (pauseLine + 1) % PAUSE_MENU_COUNT;
    if (IsMenuUpPressed())   pauseLine = (pauseLine - 1 + PAUSE_MENU_COUNT) % PAUSE_MENU_COUNT;
    if (IsMenuConfirmPressed()) {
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
    DrawText("PAUSA", sw / 2 - MeasureText("PAUSA", 40) / 2, 120, 40, GOLD);
    UIPanel panel = { (Rectangle){ sw/2.0f - 140.0f, 200.0f, 280.0f, 170.0f }, Fade(BLACK, 0.75f), RED, 1.0f };
    UIDrawPanel(panel);
    const char *labels[] = { "CONTINUAR", "REINICIAR PISTA", "MENU PRINCIPAL" };
    int startY = 220;
    for (int i = 0; i < PAUSE_MENU_COUNT; i++) {
        Color textColor = (i == pauseLine) ? GOLD : LIGHTGRAY;
        if (i == pauseLine) DrawText(">>", sw/2 - 120, startY + (i * 44), 20, GOLD);
        DrawText(labels[i], sw/2 - 90, startY + (i * 44), 20, textColor);
    }
    UIDrawFooter("[ENTER] Seleccionar    [ESC] Continuar");
}

void UpdateExtrasState(GameState *state) {
    if (IsKeyPressed(KEY_ESCAPE) || IsMenuConfirmPressed()) *state = GAME_STATE_MENU;
}

void DrawExtrasState(void) {
    float s = UIGetScale();
    UIDrawOptionsBackground();
    UIDrawTitle("EXTRAS", "Estadisticas, codigos y mas", 28, 14);
    DrawText("ESTADISTICAS (proximamente)", 100, (int)(180*s), (int)(22*s), LIGHTGRAY);
    DrawText("INGRESAR CODIGO (proximamente)", 100, (int)(240*s), (int)(22*s), LIGHTGRAY);
    DrawText("CREDITOS (proximamente)", 100, (int)(300*s), (int)(22*s), LIGHTGRAY);
    UIDrawFooter("[ESC] Volver");
}
