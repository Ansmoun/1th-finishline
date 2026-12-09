#ifndef PAINT_H
#define PAINT_H

#include "raylib.h"
#include "model.h"

/* B1: paleta de pintura por region compartida por el garage y la
 * restauracion en carga (antes vivia solo en garage.c y el save guardaba
 * un indice que nadie resolvía al recargar). Indice 0 = original. */
int PaintCount(void);
const char *PaintName(int idx);
Color PaintColor(int idx);

/* Aplica el color idx de la paleta a una region del coche carId.
 * idx 0 restaura la region original (regionTouched = false). */
void PaintApply(int carId, int region, int idx);

/* Pintura INTELIGENTE (peticion del admin): en vez de teñir la textura
 * entera (las lineas negras del Evo pierden el tono), repinta SOLO los
 * pixeles cercanos al tono dominante del albedo, preservando el sombreado
 * por pixel. Dos tonos por zona (carroceria/interior) y color de rin. */
void PaintRecolorImage(Image *canvas, const Image *base, Color from,
                       Color to, float thresh);
void PaintDominant(const Image *base, Color *d1, Color *d2);

void PaintBodySet(int carId, int which, int idx);      /* which 0/1 */
void PaintInteriorSet(int carId, int which, int idx);  /* which 0/1 */
void PaintWheelsSet(int carId, int idx);
int  PaintBodyGet(int carId, int which);
int  PaintInteriorGet(int carId, int which);
int  PaintWheelsGet(int carId);

/* Restaura la pintura persistida (2 tonos de carroceria/interior, rin,
 * y compatibilidad con el guardado antiguo) sobre un slot recien cargado.
 * Llamada desde LoadSlotModel. */
void PaintRestoreSlot(ModelSlot *slot, const char *carId);

#endif
