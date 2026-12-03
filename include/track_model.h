#ifndef TRACK_MODEL_H
#define TRACK_MODEL_H

#include "raylib.h"
#include <stdbool.h>

bool    TrackModelBuild(int idx);
void    TrackModelDraw(void);
void    TrackModelUnload(void);
bool    TrackModelActive(void);
float   TrackModelHeightAt(float x, float z);
void    TrackModelSlopeAt(float x, float z, float *sX, float *sZ);
bool    TrackModelOnRoad(float x, float z);
Vector3 TrackModelStartPos(void);
float   TrackModelStartYaw(void);

#endif
