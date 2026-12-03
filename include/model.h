#ifndef MODEL_H
#define MODEL_H

#include "raylib.h"

#define MODEL_COUNT 18

typedef struct {
    Model model;
    bool  loaded;
    bool  attempted;
    float scale;
    float yOffset;
    float yawOffset;
    float ox, oy, oz;
} ModelSlot;

void ModelInitSlots(ModelSlot *slots);
bool ModelLoadPreferred(ModelSlot *slots, int *curSlot);
void ModelCycle(ModelSlot *slots, int *curSlot);
bool ModelTryLoadRel(const char *rel, Model *out);
void ModelHandleAdjust(ModelSlot *slots, int curSlot, float dt);
void ModelUnloadAll(ModelSlot *slots);
const char *ModelStatus(void);

#endif
