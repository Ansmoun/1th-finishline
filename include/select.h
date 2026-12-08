#ifndef SELECT_H
#define SELECT_H

#include "common.h"
#include "model.h"

void UpdateTrackSelectState(GameState *state);
void DrawTrackSelectState(void);

void UpdateCarSelectState(GameState *state, ModelSlot *slots, int *curSlot, float dt);
void DrawCarSelectScene(const ModelSlot *slots, int curSlot);
void DrawCarSelectOverlay(int curSlot, const ModelSlot *slots);

#endif
