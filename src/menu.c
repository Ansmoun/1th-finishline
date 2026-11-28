#include "menu.h"
#include "input.h"
#include "track.h"
#include "raylib.h"

static int currentMainLine = MAIN_MENU_SPEED;
static float logoTimer = 0.0f;
static int pauseLine = PAUSE_CONTINUE;

void UpdateLogoState(GameState *state, float dt) {
    logoTimer += dt;
    if (logoTimer >= 3.0f || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        *state = GAME_STATE_MENU;
    }
}

void DrawLogoState(void) {
    int w = GetScreenWidth();
    DrawText("1TH-FINISHLINE", w / 2 - MeasureText("1TH-FINISHLINE", 44) / 2, 220, 44, RED);
    DrawText("JUEGO DE CARRERAS ARCADE", w / 2 - MeasureText("JUEGO DE CARRERAS ARCADE", 16) / 2, 280, 16, GRAY);
}

void UpdateMenuState(GameState *state) {
    if (IsMenuDownPressed()) currentMainLine = (currentMainLine + 1) % MAIN_MENU_COUNT;
    if (IsMenuUpPressed())   currentMainLine = (currentMainLine - 1 + MAIN_MENU_COUNT) % MAIN_MENU_COUNT;
    if (IsMenuConfirmPressed()) {
        switch (currentMainLine) {
            case MAIN_MENU_SPEED:
                TrackSelect(0);
                *state = GAME_STATE_GAMEPLAY;
                break;
            case MAIN_MENU_TOUGE:
                TrackSelect(1);
                *state = GAME_STATE_GAMEPLAY;
                break;
            case MAIN_MENU_OPTIONS:
                *state = GAME_STATE_OPTIONS;
                break;
            case MAIN_MENU_EXIT:
                *state = GAME_STATE_QUIT;
                break;
            default:
                break;
        }
    }
}

void DrawMenuState(void) {
    DrawText("1TH-FINISHLINE", 180, 120, 44, RED);
    DrawText("CARRERAS ARCADE", 184, 172, 18, GRAY);

    const char *mainLabels[] = {
        "PISTA DE VELOCIDAD",
        "TOUGE - AKINA",
        "OPCIONES",
        "SALIR"
    };
    int startY = 250;
    int spacing = 48;
    for (int i = 0; i < MAIN_MENU_COUNT; i++) {
        Color textColor = (i == currentMainLine) ? GOLD : LIGHTGRAY;
        if (i == currentMainLine) DrawText(">", 150, startY + (i * spacing), 20, GOLD);
        DrawText(mainLabels[i], 180, startY + (i * spacing), 20, textColor);
    }
    DrawText("[Flechas / WASD] Navegar  |  [ENTER / ESPACIO] Confirmar", 160, 490, 14, GRAY);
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
    int w = GetScreenWidth();
    DrawText("PAUSA", w / 2 - MeasureText("PAUSA", 40) / 2, 150, 40, GOLD);
    const char *labels[] = { "CONTINUAR", "REINICIAR PISTA", "MENU PRINCIPAL" };
    int startY = 240;
    for (int i = 0; i < PAUSE_MENU_COUNT; i++) {
        Color textColor = (i == pauseLine) ? GOLD : LIGHTGRAY;
        if (i == pauseLine) DrawText(">", w / 2 - 130, startY + (i * 40), 20, GOLD);
        DrawText(labels[i], w / 2 - 100, startY + (i * 40), 20, textColor);
    }
}
