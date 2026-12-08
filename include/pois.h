#ifndef POIS_H
#define POIS_H

#include <stdbool.h>

/*
 * H5: puntos de interes fisicos en el mundo (taller/garaje, puntos de
 * reunion, lineas de salida), definidos por datos en
 * assets/data/pois.txt. Coordenadas relativas a TrackStartPos() de la
 * pista indicada. Baliza 3D + etiqueta proyectada en el HUD; cerca del
 * POI con confirmacion se avisa al juego (p. ej. entrar al taller).
 */

#define POI_NAME_MAX 48
#define POI_TRACK_MAX 64
#define POI_MAX 16

typedef struct {
    char nombre[POI_NAME_MAX];
    char pista[POI_TRACK_MAX];
    char tipo[16];      /* taller | reunion | salida | ... */
    float dx, dz;
    float radio;
} PoiDef;

void PoisLoad(void);
int  PoisCount(void);
const PoiDef *PoisGet(int i);

/* Camara para proyectar etiquetas (llamar dentro de BeginMode3D). */
void PoisSetCamera(void *cam);

/* Baliza 3D de los POIs de la pista activa (dentro de BeginMode3D). */
void PoisDraw3D(void);

/* Etiquetas + prompt de proximidad (fuera de BeginMode3D).
   Devuelve el POI activo si el jugador esta a rango, o NULL. */
const PoiDef *PoisDrawOverlay(float px, float pz);

#endif
