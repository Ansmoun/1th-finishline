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
void    TrackModelSlopeAt(float x, float z, float *sX, float *sZ);
bool    TrackModelOnRoad(float x, float z);
bool    TrackModelWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 TrackModelStartPos(void);
float   TrackModelStartYaw(void);

#endif
float   TrackModelProgressAt(float x, float z, float *distOut);
void    TrackModelProgressReset(void);
float   TrackModelLapLength(void);
