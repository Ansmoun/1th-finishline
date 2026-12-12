/* Hito 7 (d): humo ligero de drift. Pool fijo de particulas (sin
 * malloc por frame), billboards con una textura radial generada una
 * vez. Presupuesto Celeron: <= DRIFT_FX_MAX quads/frame. */
#ifndef DRIFT_FX_H
#define DRIFT_FX_H

#include "raylib.h"

#define DRIFT_FX_MAX 64

void DriftFxReset(void);
/* Nace una particula (velocidad heredada del derrape + subida). */
void DriftFxSpawn(Vector3 pos, Vector3 vel, float size0, float life);
void DriftFxUpdate(float dt);
/* Dibuja las particulas vivas orientadas a camara (llamar con la
 * camara de la escena activa). */
void DriftFxDraw(Camera3D cam);
int  DriftFxAlive(void);

/* Hito 7 (d) anexo: marcas de derrape propias (pool fijo de quads en
 * batch rlgl, 1 draw call). TrackSkidMark de BRAVO solo pinta en pista
 * japon; estas cubren Mundo/TORCS. Vida limitada y fade cuadratico. */
#define DRIFT_MARK_MAX 128
void DriftMarkAdd(Vector3 pos, float yaw, float strength);
void DriftMarkDraw(void);
int  DriftMarkAlive(void);

#endif
