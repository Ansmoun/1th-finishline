#ifndef TRACK_H
#define TRACK_H

#include "raylib.h"

void    TrackBuild(void);
void    TrackDraw(void);
void    TrackUnload(void);
float   TrackHeightAt(float x, float z);
/* H1-3 (queja 2026-12-13): variante con seleccion de capa por cercania a
 * yRef (p.ej. la altura del coche); evita saltar a pórticos/puentes y
 * dobles capas solapadas de la malla. Ver track_model.h */
float   TrackHeightNear(float x, float z, float yRef);
void    TrackSlopeAt(float x, float z, float *sX, float *sZ);
void    TrackSlopeNear(float x, float z, float yRef, float *sX, float *sZ);
bool    TrackOnRoad(float x, float z);
void    TrackSetListener(Vector3 pos);
bool    TrackWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 TrackStartPos(void);
float   TrackStartYaw(void);
bool    TrackIsModelTrack(void);
bool    TrackIsJaponTrack(void);
bool    TrackIsWorldTrack(void); /* gancho ALFA §27 (antes strncmp por nombre) */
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
/* efectos del coche (C6): main.c debe llamarlos cuando el coche derrapa
 * fuera del asfalto/derapa; TrackSkidMark solo pinta en pista japon */
void    TrackSkidMark(float x, float z, float strength);
void    TrackDustPuff(float x, float z);
/* ghost del record (C3): sistema autocontenido en track.c. Graba la mejor
 * vuelta por circuito (build/ghost_<track>.bin) a partir de TrackSetListener
 * y la reproduce translucida en TrackDraw. Para HUD (ALFA, opcional):
 * TrackGhostActive() indica que hay fantasma en pista y TrackGhostBestTime()
 * su tiempo de referencia */
/* fijar el coche activo del ghost (gancho ALFA: llamar al elegir coche en
 * select.c/garage); id 0 = comportamiento legado (un record por circuito) */
void    TrackSetGhostCar(int carId);
bool    TrackGhostActive(void);
float   TrackGhostBestTime(void);
/* coord #18: delta del jugador contra el record en el mismo punto de la
 * ruta. + = jugador por detras del record; valido solo con vuelta en curso
 * y ghost cargado para la pista actual. */
bool    TrackGhostDeltaValid(void);
float   TrackGhostDelta(void);
/* sectores de contrarreloj (J1): 3 sectores en u = 0.25/0.50/0.75, mismos
 * checkpoints que el HUD de main.c. Para el HUD/resultados (ALFA, opcional):
 * TrackSectorLast/Best por sector, TrackSectorDelta (last-best, + = mas
 * lento), TrackLastLapTime/TrackBestLapTime para la pantalla de resultados */
int     TrackSectorCount(void);
float   TrackSectorLast(int k);
float   TrackSectorBest(int k);
float   TrackSectorDelta(int k);
float   TrackLastLapTime(void);
float   TrackBestLapTime(void);

#endif
