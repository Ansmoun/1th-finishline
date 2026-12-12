/* Hito 8 (a): deformacion LIGERA de la malla del cuerpo por impactos.
 * Muta los vertices CPU del Model del slot cerca del punto de golpe y
 * sube el buffer UNA vez por impacto (no por frame). Presupuesto
 * Celeron: impacto discreto, nunca por frame. Sonda de aceptacion:
 * CarDamageVertsMoved / CarDamageMaxDisp. */
#ifndef CAR_DAMAGE_H
#define CAR_DAMAGE_H

#include "raylib.h"
#include "model.h"

/* Guarda copia CPU de los vertices del CUERPO (excluye mallas de
 * rueda). Llamar al cargar el coche. false si ya estaba ligado. */
bool CarDamageBind(ModelSlot *slot);
/* Golpe en el espacio del MODELO (front = -Z, right = +X, como los
 * anclajes de model.h) y direccion de la abolladura en ese mismo
 * espacio. strength en m/s de impulso normal. Deforma y sube el
 * buffer. */
void CarDamageApply(ModelSlot *slot, Vector3 hitModel, Vector3 dentDirModel,
                    float strength);
/* Reparacion total (taller): restaura vertices originales (sigue
 * ligado para futuros impactos). */
void CarDamageRestore(ModelSlot *slot);
/* Suelta la copia CPU (al descargar el coche). */
void CarDamageRelease(void);
/* Sondas de aceptacion. */
int   CarDamageVertsMoved(void);
float CarDamageMaxDisp(void);
int   CarDamageDents(void);

#endif
