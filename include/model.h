#ifndef MODEL_H
#define MODEL_H

#include "raylib.h"
#include "vinyl.h"

#define MODEL_COUNT 0
#define MODEL_ARRAY_CAP (MODEL_COUNT > 0 ? MODEL_COUNT : 1)

#define MODEL_TINT_MAX_NAME 24

#define CAR_WHEEL_CORNERS 4
#define CAR_MAX_WHEEL_MESHES 24

/* B6/#24/#25/#26: regiones de pintura por mascara de material/mesh.
 * Contrato fijo §2 de ia-read/ORDEN-BRAVO-2026-12-07.md: ALFA compila su UI
 * contra estas firmas exactas con stubs propios. carId = indice de
 * ModelSlot (0..MODEL_COUNT-1). Clasificacion determinista en carga:
 * nombre de material del GLB (body/carpaint, glass, interior, wheel/tire/
 * brake) + deteccion geometrica de ruedas (ModelSplitWheels) + fallbacks
 * (alpha<200 = cristal; el mesh mas grande siempre es carroceria). */
enum {
    MODEL_REGION_BODY = 0,
    MODEL_REGION_INTERIOR,
    MODEL_REGION_GLASS,
    MODEL_REGION_WHEELS,
    MODEL_REGION_LIGHTS,    /* E1/B1: faros y pilotos, intocables por el
                               tinte de pintura */
    MODEL_REGION_COUNT
};

/* Pinta una region con color propio (sin tintado global). BODY ademas
 * actualiza el tinte persistente del slot. */
void ModelSetPaintRegion(int carId, int region, Color c);
void ModelClearPaintRegion(int carId, int region);
int  ModelBodyMeshNamed(const char *glbPath, const Model *m);

/* Hornea un vinilo (indice en la carpeta de vinilos) SOLO en la carroceria
 * via albedo del material body (vinyl.c). escala = ancho del decal como
 * fraccion del albedo (0 < escala <= 4). Devuelve 0 OK, -1 argumento/
 * estado invalido, -2 region no soportada (solo BODY se hornea). */
int  ModelApplyVinyl(int carId, int vinylId, float escala, int region);

/* Monta la geometria de rueda de srcCarId en carId (comparte buffers del
 * src, NO liberar dos veces). wheelSet 0 = restaurar las originales;
 * >= 1 = ruedas de srcCarId (variante futura de sets). Devuelve 0 OK,
 * -1 error. La posicion/pivote se adapta a las esquinas de carId. */
int  ModelSetWheelFrom(int carId, int srcCarId, int wheelSet);

/* Piezas visuales parametricas (implementacion en src/tuning.c). */
#define TUNING_SPOILER_COUNT 20  /* variantes ademas de oem (0); 5-20 = piezas GLB (1 aleron por opcion) */
#define TUNING_WHEELSET_COUNT 8  /* llantas Kenney CC0 (0 = originales) */
#define TUNING_RIMGLB_COUNT 10   /* sets de rin GLB (DevPoly3D 10/10 celdas), tras los procedurales */
#define TUNING_BUMPERF_COUNT 1   /* parachoques delantero GLB (0 = oem) */
#define TUNING_BUMPERR_COUNT 1   /* parachoques trasero GLB (0 = oem) */
#define TUNING_ESCAPE_COUNT 3    /* escapes GLB (0 = oem) */
#define TUNING_CAPO_COUNT 3      /* capos con toma de aire GLB (0 = oem) */

/* kinds para TuningPartAABB / montaje de piezas GLB universales */
#define TUNING_PART_BUMPERF 0
#define TUNING_PART_BUMPERR 1
#define TUNING_PART_ESCAPE  2
#define TUNING_PART_CAPO    3
#define TUNING_PART_KIND_COUNT 4

typedef struct {
    int   spoiler;        /* 0 = oem (sin pieza), 1..TUNING_SPOILER_COUNT */
    int   colorIdx;
    Mesh  mesh;           /* regenerado al cambiar variante */
    bool  meshBuilt;
    bool  dimsValid;
    Vector3 bmin, bmax;   /* bbox del modelo en espacio del GLB */
    float len, wid, hgt;  /* dimensiones totales */
    int   wheelSet;       /* 0 = originales, 1..TUNING_WHEELSET_COUNT */
    int   bumperF;        /* 0 = oem, 1..TUNING_BUMPERF_COUNT (GLB, no persistido todavia) */
    int   bumperR;        /* 0 = oem, 1..TUNING_BUMPERR_COUNT */
    int   escape;         /* 0 = oem, 1..TUNING_ESCAPE_COUNT */
    int   capo;           /* 0 = oem, 1..TUNING_CAPO_COUNT */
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
    char  path[96];       /* ruta del GLB cargado (para anclajes.json) */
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
    /* B6: mascara de region por mesh + color por region (sin tintado global) */
    unsigned char *meshRegion;
    int    meshRegionCount;
    Color  regionCol[MODEL_REGION_COUNT];
    bool   regionTouched[MODEL_REGION_COUNT];
    /* B6: ruedas prestadas de otro coche (buffers compartidos con src) */
    Vector3 wheelOff[CAR_MAX_WHEEL_MESHES];
    bool   wheelShared[CAR_MAX_WHEEL_MESHES];
    /* E1: bbox solo-carroceria (sin mallas de rueda), placa de bajo */
    Vector3 bminBody, bmaxBody;
    bool    dimsBodyValid;
    VinylState vinyl;
    TuningState tuning;
    /* Pintura inteligente (peticion del admin): albedo original de
       interior/rines en CPU para repintar por similitud de color.
       intMat/whMat = material exclusivo de la zona (-1 si no hay o si
       comparte material con otra region: entonces cae al color plano
       por region de siempre). paintIntIdx/paintWhIdx: indice de paleta
       (0 = original); paintIntIdx[0]/[1] = tono 1/2 del interior. */
    Image  intBase;
    bool   intBaseHas;
    int    intMat;
    int    paintIntIdx[2];
    Image  whBase;
    bool   whBaseHas;
    int    whMat;
    int    paintWhIdx;
} ModelSlot;

void TuningCycleSpoiler(ModelSlot *slot);
void TuningCycleSpoilerColor(ModelSlot *slot);
void TuningCycleBumperF(ModelSlot *slot);
void TuningCycleBumperR(ModelSlot *slot);
void TuningCycleEscape(ModelSlot *slot);
void TuningCycleCapo(ModelSlot *slot);
const char *TuningPartName(int kind, int v);
/* AABB en espacio del coche (tras escala+anclaje) de la pieza kind/v;
   devuelve 0 OK, -1 pieza sin GLB o variante invalida. Para sondas. */
int TuningPartAABB(const ModelSlot *slot, int kind, int v,
                   Vector3 *omin, Vector3 *omax);
void TuningCycleWheels(ModelSlot *slot);
void TuningResetWheels(ModelSlot *slot);
void TuningRebakeWheels(ModelSlot *slot);
int TuningApplyWheelSet(ModelSlot *slot, int set);
void TuningRestore(ModelSlot *slot, const char *carId);
void TuningDraw(const ModelSlot *slot);
const char *TuningWheelName(int v);
int     TuningWheelSetCount(void);
int     TuningWheelSetPrecio(int idx);

void ModelInitSlots(ModelSlot *slots);
bool ModelLoadPreferred(ModelSlot *slots, int *curSlot);
bool ModelLoadSlot(ModelSlot *slots, int i);
void ModelCycle(ModelSlot *slots, int *curSlot);
void ModelCycleBack(ModelSlot *slots, int *curSlot);
const char *ModelPathOf(int i);
const char *ModelDisplayName(int i);
void ModelCycleTint(ModelSlot *slots, int curSlot);
void ModelApplySavedTint(ModelSlot *slot, const char *carId);
void ModelToggleUvFlipV(void);
bool ModelUvFlipActive(void);
bool ModelTryLoadRel(const char *rel, Model *out);
void ModelApplyCarShader(Model *m);
void ModelHandleAdjust(ModelSlot *slots, int curSlot, float dt);
void ModelUnloadAll(ModelSlot *slots);
void ModelUnloadSlot(ModelSlot *slots, int i);
bool ModelSplitWheels(ModelSlot *slot);
/* Estado de vinilo del slot cargado (NULL si no esta cargado). La
   pintura inteligente de la carroceria compone a traves de el. */
VinylState *ModelVinyl(int carId);
ModelSlot *ModelSlotAt(int carId);
/* Repintado por bake del interior (2 tonos) y del rin (tono claro del
   albedo de la rueda; el neumatico oscuro se conserva). idx 0 = original. */
void ModelBakeInteriorRepaint(ModelSlot *s, int idx1, int idx2);
void ModelBakeWheelRepaint(ModelSlot *s, int idx);
void ModelDrawBody(const ModelSlot *slot, Vector3 offset, Color tint);
/* Coche placeholder low-poly (carroceria + cabina + 4 ruedas) para cuando
   el GLB del slot no carga: sustituye al cubo/caja que el admin veia como
   "coche 2D de raylib". Se dibuja en el origen mirando a -Z (misma
   convencion que CarDraw). */
void ModelDrawPlaceholder(Color body);
void ModelDrawWheels(ModelSlot *slot, Vector3 offset, float steerAngle, float spinAngle,
                     float travelF, float travelR);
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

/* C7 (infra): anclas por coche para el pipeline Wings->juego (piezas del
 * admin). Puntos derivados del bbox del GLB en espacio LOCAL del coche
 * (morro = -Z, cola = +Z, igual que ModelSplitWheels/TuningDraw); la
 * transformacion mundial la aplica el draw del coche en main.c. El
 * receptor de piezas usa ModelAnchorGet para colocar
 * cada pieza en su punto sin tocar geometria del coche. */
enum {
    CAR_ANCHOR_FRONT = 0,   /* parachoques delantero, normal -Z */
    CAR_ANCHOR_REAR,        /* parachoques trasero, normal +Z */
    CAR_ANCHOR_LEFT,        /* aleta izquierda, normal -X */
    CAR_ANCHOR_RIGHT,       /* aleta derecha, normal +X */
    CAR_ANCHOR_ROOF,        /* techo, normal +Y */
    CAR_ANCHOR_HOOD,        /* capo, normal +Y */
    CAR_ANCHOR_COUNT
};
typedef struct {
    Vector3 pos;      /* en espacio local del GLB */
    Vector3 normal;   /* outward de la pieza */
} ModelAnchor;
bool ModelAnchorGet(const ModelSlot *slot, int anchor, ModelAnchor *out);
const char *ModelAnchorName(int anchor);

#endif
