#ifndef MENU_H
#define MENU_H

#include "common.h"
#include <stdbool.h>

typedef enum {
    MAIN_MENU_STORY,
    MAIN_MENU_QUICK_RACE,
    MAIN_MENU_GARAGE,
    MAIN_MENU_EXTRAS,
    MAIN_MENU_OPTIONS,
    MAIN_MENU_EXIT,
    MAIN_MENU_COUNT
} MainMenuLine;

typedef enum {
    PAUSE_CONTINUE,
    PAUSE_RESTART,
    PAUSE_OPTIONS,
    PAUSE_MENU,
    PAUSE_MENU_COUNT
} PauseMenuLine;

void UpdateLogoState(GameState *state, float dt);
void DrawLogoState(void);
void UpdateMenuState(GameState *state);
void DrawMenuState(void);
void UpdatePauseState(GameState *state, bool *restart);
void DrawPauseState(void);
void UpdateExtrasState(GameState *state);
void DrawExtrasState(void);
/* MODO HISTORIA: campana por capitulos (capitulos.txt), separada de la
   carrera rapida. ENTER lanza la intro del capitulo en curso. */
void UpdateStoryState(GameState *state);
void DrawStoryState(void);
/* Hook de verificacion (uisnap): abre una subpantalla de EXTRAS sin
   input. screen: 0 menu, 1 eventos, 2 stats, 3 liga, 4 codigo, 5 creditos. */
void MenuExtrasSnapOpen(int screen, const char *codePrefill, bool codeOk);

#endif
