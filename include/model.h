#ifndef MODEL_H
#define MODEL_H

#include "raylib.h"

#define MODEL_COUNT 14

#define MODEL_TINT_MAX_NAME 24

typedef struct {
    Model model;
    bool  loaded;
    bool  attempted;
    float scale;
    float yOffset;
    float yawOffset;
    float ox, oy, oz;
    Color tint;
    char  tintName[MODEL_TINT_MAX_NAME];
} ModelSlot;

void ModelInitSlots(ModelSlot *slots);
bool ModelLoadPreferred(ModelSlot *slots, int *curSlot);
void ModelCycle(ModelSlot *slots, int *curSlot);
void ModelCycleBack(ModelSlot *slots, int *curSlot);
const char *ModelPathOf(int i);
const char *ModelDisplayName(int i);
void ModelCycleTint(ModelSlot *slots, int curSlot);
void ModelToggleUvFlipV(void);
bool ModelUvFlipActive(void);
bool ModelTryLoadRel(const char *rel, Model *out);
void ModelHandleAdjust(ModelSlot *slots, int curSlot, float dt);
void ModelUnloadAll(ModelSlot *slots);
const char *ModelStatus(void);

#endif
