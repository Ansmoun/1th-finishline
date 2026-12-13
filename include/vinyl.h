#ifndef VINYL_H
#define VINYL_H

#include "raylib.h"

/* M3: vinilos con PNG propios del jugador (nunca en el repo). El decal se
   hornea en CPU sobre el albedo de la carroceria usando las UV existentes
   (plan de vinilos de docs/CARS_PIEZAS.md): transform offset/escala/rotacion
   en pasos de 90/reflexion horizontal. Los PNG se cargan de una carpeta del
   usuario (env VINYL_DIR, <exe>/vinilos, ./vinilos o
   ~/.local/share/ShakoTan/vinilos; migrado desde 1th-finishline sin perder
   datos).

   Multi-capa (peticion del admin): hasta VINYL_MAX_LAYERS pegatinas
   compuestas en orden sobre el mismo canvas; la capa activa es la que se
   edita (mover/escalar/rotar/reflejar) y la que borra DEL. La pintura
   inteligente de la carroceria (PaintRecolorImage, src/paint.c) entra en
   la misma composicion: base -> tono 1 -> tono 2 -> capas -> GPU. */

#define VINYL_MAX_FILES 32
#define VINYL_MAX_NAME  64
#define VINYL_MAX_PATH  512
#define VINYL_MAX_LAYERS 8

typedef struct {
    int   decal;      /* indice en la carpeta escaneada; -1 = vacia */
    float x, y;       /* centro del decal en UV (0..1) */
    float scale;      /* ancho del decal como fraccion del ancho del albedo */
    float scaleY;     /* deformacion vertical: <=0 = uniforme (usa scale);
                       * 1.0 = alto proporcional al aspecto del PNG */
    int   rotSteps;   /* 0..3, rotacion en pasos de 90 grados */
    bool  flipH;      /* espejo horizontal */
} VinylLayer;

typedef struct {
    bool   hasBase;      /* copia CPU del albedo original */
    bool   hasCanvas;    /* canvas compuesto actual */
    Image  base;
    Image  canvas;
    int    bodyMat;      /* indice del material de carroceria */
    int    bodyMeshHint; /* B2: mesh de carroceria (ModelBodyMeshNamed);
                          * -1 = heuristica antigua de mesh mayor */
    VinylLayer lay[VINYL_MAX_LAYERS];
    int    layCount;     /* 0 = sin vinilos */
    int    active;       /* capa en edicion (0..layCount-1) */
    bool   editMode;
    /* Pintura inteligente de la carroceria (indice en la paleta, 0 =
       original); se compone antes de las capas. */
    int    paintIdx[2];
    /* Tonos dominantes del albedo base (cache; (0,0,0,0) = sin calcular). */
    bool   domDone;
    Color  dom1, dom2;
    /* Hito 7 (perf): resultado cacheado de la pintura sobre el base
       (antes de las capas). Evita re-tiltar 2 x 1024^2 px por frame
       mientras se arrastra un vinilo. */
    bool   paintedValid;
    Image  painted;
    /* Hito 7 (perf): memoria de la verificacion de subida (1 = UpdateTexture
       llega al sampler, -1 = recargar entera, 0 = sin verificar). */
    signed char uploadVerified;
    /* Hito 7 (perf): decal YA escalado (cache del editor: arrastrar no
       re-muestrea el PNG cada frame) y rect sucio pendiente de subir. */
    Image  decalScaled;
    int    dsIdx, dsRot;
    bool   dsFlip;
    int    dsW, dsH;
    bool   dirtyValid;
    Rectangle dirty;
    char   name[VINYL_MAX_NAME];
} VinylState;

void        VinylInit(VinylState *v);
bool        VinylScan(void);
int         VinylCount(void);
const char *VinylNameOf(int i);
const char *VinylDir(void);

/* A4 (#31): tienda del catalogo integrado (assets/vinilos). Los PNG del
   jugador siguen siendo gratis; los del catalogo se compran en el garage
   (venta persistida en el save) y solo los comprados se pueden aplicar. */
bool        VinylEsTienda(int i);
int         VinylPrecio(int i);
const char *VinylCatOf(int i);   /* categoria = prefijo del nombre */
bool        VinylComprado(int i);
bool        VinylComprar(int i); /* false = dinero insuficiente */
bool        VinylEnsureBase(VinylState *v, Model *m);
void        VinylBake(VinylState *v, Model *m);
void        VinylCycle(VinylState *v, Model *m);
void        VinylRestore(VinylState *v, Model *m, const char *carId);
void        VinylUnload(VinylState *v);
Texture2D   VinylGetTexture(int i);   /* miniatura cacheada para la UI */
void        VinylHandleInput(VinylState *v, Model *m);

/* Multi-capa: capa activa (clampa al rango valido), anadir la capa con
   el decal/transform dados, borrar la activa, borrar todas y empaquetado
   para el save ("nom|x|y|esc|rot|flip;..."). */
void        VinylClampActive(VinylState *v);
bool        VinylAddLayer(VinylState *v, int decal);
void        VinylRemoveActive(VinylState *v);
void        VinylClearLayers(VinylState *v);
int         VinylPackLayers(const VinylState *v, char *out, int outMax);
int         VinylUnpackLayers(VinylState *v, const char *packed);

#endif
