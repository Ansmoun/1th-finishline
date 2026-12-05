#ifndef JAPON_H
#define JAPON_H

#include "raylib.h"
#include <stdbool.h>

bool    JaponLoadData(void);
void    JaponDataUnload(void);
bool    JaponBuild(void);
void    JaponDraw(void);
void    JaponUnload(void);
float   JaponHeightAt(float x, float z);
float   JaponHeightFar(float x, float z);
bool    JaponLoadWorld(const char *dir);
void    JaponWorldUnload(void);
void    JaponEnsureTiles(float x, float z, float radius);
int     JaponWorldTileCount(void);
int     JaponWorldResidentCount(void);
void    JaponSlopeAt(float x, float z, float *sX, float *sZ);
bool    JaponOnRoad(float x, float z);
bool    JaponWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 JaponStartPos(void);
float   JaponStartYaw(void);
float   JaponProgressAt(float x, float z, float *distOut);
void    JaponProgressReset(void);
float   JaponRoadLength(void);
int     JaponTriangleCount(void);
int     JaponSignCount(void);
void    JaponSetListener(Vector3 pos);
void    JaponSetDrawDistance(float d);
float   JaponGetDrawDistance(void);
const char *JaponPerfLine(void);
Vector3 JaponRespawnNearest(float x, float z, float *yawOut);

#endif
