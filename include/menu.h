#ifndef MENU_H
#define MENU_H

#include "common.h"
#include <stdbool.h>

typedef enum {
    MAIN_MENU_SPEED,
    MAIN_MENU_TOUGE,
    MAIN_MENU_OPTIONS,
    MAIN_MENU_EXIT,
    MAIN_MENU_COUNT
} MainMenuLine;

typedef enum {
    PAUSE_CONTINUE,
    PAUSE_RESTART,
    PAUSE_MENU,
    PAUSE_MENU_COUNT
} PauseMenuLine;

void UpdateLogoState(GameState *state, float dt);
void DrawLogoState(void);
void UpdateMenuState(GameState *state);
void DrawMenuState(void);
void UpdatePauseState(GameState *state, bool *restart);
void DrawPauseState(void);

#endif
