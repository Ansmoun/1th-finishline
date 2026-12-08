#ifndef SELECT_H
#define SELECT_H

#include "common.h"
#include "model.h"

void UpdateTrackSelectState(GameState *state);
void DrawTrackSelectState(void);

/* F2: aplica hora/clima de la carrera rapida (opciones persistidas
 * hora_sel/clima_sel) via la API de japon.h. Llamar al arrancar carrera. */
void SelectApplyRaceAmbience(void);

void UpdateCarSelectState(GameState *state, ModelSlot *slots, int *curSlot, float dt);
void DrawCarSelectScene(const ModelSlot *slots, int curSlot);
void DrawCarSelectOverlay(int curSlot, const ModelSlot *slots);

#endif
