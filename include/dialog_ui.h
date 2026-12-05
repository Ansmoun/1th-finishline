#ifndef DIALOG_UI_H
#define DIALOG_UI_H

#include "common.h"
#include "dialog.h"
#include <stdbool.h>

void UpdateDialogState(GameState *state, float dt);
void DrawDialogState(void);
void DialogUiLoad(const char *sceneRel);   /* carga/cambia la escena activa */
void DialogUiSetReturnState(GameState st); /* estado al terminar/salir (default EXTRAS) */
bool DialogUiActive(void);                 /* true si hay escena en curso */
DialogState *DialogUiState(void);          /* estado activo (leer flags, tests) */

#endif
