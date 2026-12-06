#ifndef MENU_H
#define MENU_H

#include "common.h"
#include <stdbool.h>

typedef enum {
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
/* Hook de verificacion (uisnap): abre una subpantalla de EXTRAS sin
   input. screen: 0 menu, 1 eventos, 2 stats, 3 liga, 4 codigo, 5 creditos,
   6 elenco (codePrefill = indice inicial como texto, opcional). */
void MenuExtrasSnapOpen(int screen, const char *codePrefill, bool codeOk);
/* Galeria de ELENCO (EXTRAS - [V]): revisor de retratos para los
   veredictos P3/P4. Muestra cada VRM con sus asignaciones (rivales,
   dialogos) o SIN ASIGNAR. */
void MenuElencoOpen(void);
void MenuElencoClose(void);
void MenuElencoSetIndex(int idx);

#endif
