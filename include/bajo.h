#ifndef BAJO_H
#define BAJO_H

#include "raylib.h"
#include "model.h"

/* E1 (FEEDBACK): placa de chasis parametrica. Varios GLB sinteticos
 * dejan el bajo abierto (huecos entre los arcos de rueda: hasta 8% del
 * encuadre visto desde abajo en la auditoria); la placa tapa el hueco
 * sin tocar los GLB. Geometria en espacio GLB (forward = -Z) derivada
 * del bbox de carroceria, cacheada por dimensiones (patron interior.c).
 * Invisible en coches con bajo cerrado (queda dentro del volumen). */

/* Dibuja la placa si procede. LLAMAR DENTRO de la misma transformacion
 * que ModelDrawBody (mismo rlTranslatef), ANTES de las mallas, igual
 * que InteriorDrawMissing. */
void BajoDrawPlate(const ModelSlot *slot);

#endif
