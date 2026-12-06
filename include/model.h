#ifndef MODEL_H
#define MODEL_H

#include "raylib.h"
#include "vinyl.h"

#define MODEL_COUNT 14

#define MODEL_TINT_MAX_NAME 24

#define CAR_WHEEL_CORNERS 4
#define CAR_MAX_WHEEL_MESHES 12

/* Piezas visuales parametricas (implementacion en src/tuning.c). */
#define TUNING_SPOILER_COUNT 3   /* variantes ademas de oem (0) */
#define TUNING_WHEELSET_COUNT 8  /* llantas Kenney CC0 (0 = originales) */

typedef struct {
    int   spoiler;        /* 0 = oem (sin pieza), 1..TUNING_SPOILER_COUNT */
    int   colorIdx;
    Mesh  mesh;           /* regenerado al cambiar variante */
    bool  meshBuilt;
    bool  dimsValid;
    Vector3 bmin, bmax;   /* bbox del modelo en espacio del GLB */
    float len, wid, hgt;  /* dimensiones totales */
    int   wheelSet;       /* 0 = originales, 1..TUNING_WHEELSET_COUNT */
    bool  wheelDiaValid;
    float wheelDia[CAR_MAX_WHEEL_MESHES];
    float wheelWid[CAR_MAX_WHEEL_MESHES];
} TuningState;

void        TuningInit(TuningState *t);
void        TuningUnload(TuningState *t);
const char *TuningSpoilerName(int v);
const char *TuningSpoilerColorName(int i);

typedef struct {
    Model model;
    bool  loaded;
    bool  attempted;
    int   uvFlip;
    float scale;
    float yOffset;
    float yawOffset;
    float ox, oy, oz;
    Color tint;
    char  tintName[MODEL_TINT_MAX_NAME];
    Model  wheelM[CAR_MAX_WHEEL_MESHES];
    Model  wheelOrig[CAR_MAX_WHEEL_MESHES]; /* copia de los sub-Modelos originales */
    bool   wheelOrigSaved;
    Vector3 wheelCtr[CAR_MAX_WHEEL_MESHES];
    bool   wheelFront[CAR_MAX_WHEEL_MESHES];
    int    wheelCount;
    bool  *wheelMask;
    int    wheelMaskCount;
    bool   hasWheels;
    VinylState vinyl;
    TuningState tuning;
} ModelSlot;

void TuningCycleSpoiler(ModelSlot *slot);
void TuningCycleSpoilerColor(ModelSlot *slot);
void TuningCycleWheels(ModelSlot *slot);
void TuningResetWheels(ModelSlot *slot);
void TuningRebakeWheels(ModelSlot *slot);
void TuningRestore(ModelSlot *slot, const char *carId);
void TuningDraw(const ModelSlot *slot);
const char *TuningWheelName(int v);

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
void ModelApplyCarShader(Model *m);
void ModelHandleAdjust(ModelSlot *slots, int curSlot, float dt);
void ModelUnloadAll(ModelSlot *slots);
bool ModelSplitWheels(ModelSlot *slot);
void ModelDrawBody(const ModelSlot *slot, Vector3 offset, Color tint);
/* C5: luces emisivas (cola/freno/marcha atras + faros de noche). Llamar
 * DENTRO de la transformacion del coche en DrawCarSlot (main.c) tras
 * ModelDrawWheels: ModelDrawCarLights(s, car->brakeInput > 0.5f,
 * car->reversing, JaponIsNight()); PENDIENTE conectar por ALFA. */
void ModelDrawCarLights(const ModelSlot *slot, bool braking, bool reversing,
                        bool headlights);
void ModelDrawWheels(ModelSlot *slot, Vector3 offset, float steerAngle, float spinAngle);
/* C8: rines procedurales (3 estilos sin GLB, eje X, diametro dia en Y/Z,
 * ancho wid en X, color por vertico con el tinte del coche). Para ALFA:
 * en TuningCycleWheels se puede extender wheelSet por encima de
 * TUNING_WHEELSET_COUNT con ModelRimMake(style = wheelSet -
 * TUNING_WHEELSET_COUNT - 1, dia, wid, tint, &out) sustituyendo cada
 * sub-Modelo de slot->wheelM[k]. PENDIENTE conectar por ALFA. */
int ModelRimStyleCount(void);
const char *ModelRimName(int style);
bool ModelRimBuildMesh(int style, float dia, float wid, Color tint, Mesh *out);
bool ModelRimMake(int style, float dia, float wid, Color tint, Model *out);
const char *ModelStatus(void);

#endif
