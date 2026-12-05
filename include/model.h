#ifndef MODEL_H
#define MODEL_H

#include "raylib.h"
#include "vinyl.h"

#define MODEL_COUNT 14

#define MODEL_TINT_MAX_NAME 24

#define CAR_WHEEL_CORNERS 4
#define CAR_MAX_WHEEL_MESHES 12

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
    Model  wheelM[CAR_MAX_WHEEL_MESHES];
    Vector3 wheelCtr[CAR_MAX_WHEEL_MESHES];
    bool   wheelFront[CAR_MAX_WHEEL_MESHES];
    int    wheelCount;
    bool  *wheelMask;
    int    wheelMaskCount;
    bool   hasWheels;
    VinylState vinyl;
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
bool ModelSplitWheels(ModelSlot *slot);
void ModelDrawBody(const ModelSlot *slot, Vector3 offset, Color tint);
void ModelDrawWheels(ModelSlot *slot, Vector3 offset, float steerAngle, float spinAngle);
const char *ModelStatus(void);

#endif
