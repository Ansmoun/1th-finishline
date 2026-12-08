#ifndef PAINT_H
#define PAINT_H

#include "raylib.h"
#include "model.h"

/* B1: paleta de pintura por region compartida por el garage y la
 * restauracion en carga (antes viva solo en garage.c y el save guardaba
 * un indice que nadie resolvía al recargar). Indice 0 = original. */
int PaintCount(void);
const char *PaintName(int idx);
Color PaintColor(int idx);

/* Aplica el color idx de la paleta a una region del coche carId.
 * idx 0 restaura la region original (regionTouched = false). */
void PaintApply(int carId, int region, int idx);

/* Restaura la pintura persistida (SaveGetCarPaint regiones 0 y 1) sobre
 * un slot recien cargado. Llamada desde LoadSlotModel. */
void PaintRestoreSlot(ModelSlot *slot, const char *carId);

#endif
