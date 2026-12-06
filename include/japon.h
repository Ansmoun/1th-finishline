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
/* ciclo dia/noche (M5): horas 0-24; por defecto 20.5 (noche, identidad del
 * juego). JaponGetSkyColor es para que main.c lo use en ClearBackground;
 * JaponSetTimeOfDay invalida chunks si cambia la franja de niebla */
void    JaponSetTimeOfDay(float hours);
float   JaponGetTimeOfDay(void);
void    JaponSkyPalette(float hours, Color *sky, Color *ambient, float *night);
Color   JaponGetSkyColor(void);
float   JaponGetNightFactor(void);
bool    JaponIsNight(void);
float   JaponGetDrawDistance(void);
const char *JaponPerfLine(void);
Vector3 JaponRespawnNearest(float x, float z, float *yawOut);
/* trafico NPC (M7): 14 coches en dos sentidos (mano japonesa) sobre la ruta;
 * JaponTrafficTick avanza la simulacion (JaponSetListener ya lo llama cada
 * frame con GetFrameTime) y JaponWallHit los colisiona salvo ghost=true */
void    JaponTrafficTick(float dt);
void    JaponTrafficSetGhost(bool ghost);
bool    JaponTrafficGhost(void);
int     JaponTrafficCount(void);
Vector3 JaponTrafficPos(int i);
/* peatones NPC (M8): 12 figuras low-poly en nucleos urbanos (sin colision,
 * decoracion viva); se actualizan con JaponTrafficTick */
int     JaponPedCount(void);
Vector3 JaponPedPos(int i);
/* efectos C6: marcas de derrape (anillo 512, se desvanecen en 12 s) y
 * polvo fuera de pista (64 puffs); wrappers TrackSkidMark/TrackDustPuff */
void    JaponSkidAdd(float x, float z, float strength);
void    JaponDustAdd(float x, float z);
int     JaponSkidCount(void);
/* mobiliario urbano (M10): farolas y tiendas del pueblo del pie; las farolas
 * brillan de noche (shader de ventanas, alpha 254) */
int     JaponFurnitureCount(void);
/* lluvia ligera (M12): 260 gotas alrededor del oyente; nivel 0 = seco,
 * 1 = maximo. JaponRainLevel es para el hook de sonido de M11 (ALFA) */
void    JaponSetRain(float level);
float   JaponRainLevel(void);
/* rivales IA (C2): 3 coches con fisica real, pure pursuit sobre la ruta y
 * rubber-banding +-250 m; colision coche-coche via JaponWallHit (C4) */
int     JaponRivalCount(void);
Vector3 JaponRivalPos(int i);
float   JaponRivalProgress(int i);

#endif
