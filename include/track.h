#ifndef TRACK_H
#define TRACK_H

#include "raylib.h"

void    TrackBuild(void);
void    TrackDraw(void);
void    TrackUnload(void);
float   TrackHeightAt(float x, float z);
void    TrackSlopeAt(float x, float z, float *sX, float *sZ);
bool    TrackOnRoad(float x, float z);
void    TrackSetListener(Vector3 pos);
bool    TrackWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 TrackStartPos(void);
float   TrackStartYaw(void);
bool    TrackIsModelTrack(void);
bool    TrackIsJaponTrack(void);
Vector3 TrackRespawnNearest(float x, float z, float *yawOut);
int     TrackCount(void);
int     TrackCurrent(void);
const char *TrackName(int idx);
void    TrackSelect(int idx);
int     TrackBuildSerial(void);
int     TrackSampleCount(void);
Vector3 TrackSamplePoint(int i);
float   TrackHalfWidth(void);
float   TrackProgressAt(float x, float z, float *distOut);
void    TrackProgressReset(void);
float   TrackLapLength(void);

#endif
