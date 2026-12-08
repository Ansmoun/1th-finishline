#ifndef VINYL_H
#define VINYL_H

#include "raylib.h"

/* M3: vinilos con PNG propios del jugador (nunca en el repo). El decal se
   hornea en CPU sobre el albedo de la carroceria usando las UV existentes
   (plan de vinilos de docs/CARS_PIEZAS.md): transform offset/escala/rotacion
   en pasos de 90/reflexion horizontal. Los PNG se cargan de una carpeta del
   usuario (env VINYL_DIR, <exe>/vinilos, ./vinilos o
   ~/.local/share/1th-finishline/vinilos). */

#define VINYL_MAX_FILES 32
#define VINYL_MAX_NAME  64
#define VINYL_MAX_PATH  512

typedef struct {
    bool   hasBase;      /* copia CPU del albedo original */
    bool   hasCanvas;    /* canvas compuesto actual */
    Image  base;
    Image  canvas;
    int    bodyMat;      /* indice del material de carroceria */
    int    bodyMeshHint; /* B2: mesh de carroceria (ModelBodyMeshNamed);
                          * -1 = heuristica antigua de mesh mayor */
    int    decal;        /* indice en la carpeta escaneada; -1 = ninguno */
    float  x, y;         /* centro del decal en UV (0..1) */
    float  scale;        /* ancho del decal como fraccion del ancho del albedo */
    int    rotSteps;     /* 0..3, rotacion en pasos de 90 grados */
    bool   flipH;
    bool   editMode;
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

#endif
