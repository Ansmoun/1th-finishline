#ifndef TRACK_MODEL_H
#define TRACK_MODEL_H

#include "raylib.h"
#include <stdbool.h>

bool    TrackModelBuild(int idx);
void    TrackModelDraw(void);
/* Hito 6: modelo crudo para sondas (tm_aura_probe). */
Model  *TrackModelGet(void);
/* F2: posicion del jugador para lluvia/trafico de pista modelo. */
void    TrackModelSetListener(Vector3 p);
void    TrackModelUnload(void);
bool    TrackModelActive(void);
float   TrackModelHeightAt(float x, float z);
/* H1-3 (queja 2026-12-13): seleccion de capa por cercania. La malla tiene
 * geometrias solapadas a distinta altura (pórticos, puentes, dobles capas
 * de via); TrackModelHeightAt toma el maximo y el coche salta de capa
 * (pitch medido de hasta 49 deg y SusSnap de 3 m bajo el pórtico de
 * aalborg). La variante _Ref elige, entre los triangulos que contienen el
 * punto, el cuya altura este mas cerca de yRef (p.ej. la del coche). */
float   TrackModelHeightAtRef(float x, float z, float yRef);
void    TrackModelSlopeAt(float x, float z, float *sX, float *sZ);
void    TrackModelSlopeAtRef(float x, float z, float yRef, float *sX, float *sZ);
bool    TrackModelOnRoad(float x, float z);
/* QA: resetea la cache de la cinta anti-grietas (tools/ribbon_qa.c) */
void    TrackModelRibbonTestReset(void);
bool    TrackModelWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 TrackModelStartPos(void);
float   TrackModelStartYaw(void);

#endif
float   TrackModelProgressAt(float x, float z, float *distOut);
void    TrackModelProgressReset(void);
float   TrackModelLapLength(void);
