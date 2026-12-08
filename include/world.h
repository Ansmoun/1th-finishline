#ifndef WORLD_H
#define WORLD_H

#include "raylib.h"
#include <stdbool.h>

bool    WorldBuild(void);
void    WorldDraw(void);
void    WorldUnload(void);
float   WorldHeightAt(float x, float z);
void    WorldSlopeAt(float x, float z, float *sX, float *sZ);
bool    WorldOnRoad(float x, float z);
bool    WorldWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 WorldStartPos(void);
float   WorldStartYaw(void);
float   WorldProgressAt(float x, float z, float *distOut);
void    WorldProgressReset(void);
float   WorldRoadLength(void);
int     WorldTriangleCount(void);
int     WorldRouteCount(void);
int     WorldRailsTris(void); /* tris del guardarraya W-beam (0 si no) */
int     WorldRailVertsNear(float x, float z, float r, Vector3 *out, int maxOut); /* QA: verts del rail cerca de un punto */
int     WorldLineTris(void); /* tris de las marcas viales en geometria (0 si no) */
int     WorldLineVertsNear(float x, float z, float r, Vector3 *out, int maxOut); /* QA: verts de las marcas cerca de un punto */
int     WorldDecorVertsNear(float x, float z, float r, Vector3 *out, int maxOut); /* QA: verts de decoracion cerca de un punto */
int     WorldChevronVertsNear(float x, float z, float r, Vector3 *out, int maxOut); /* QA: verts de chevrones cerca de un punto */
int     WorldEarthworkVerts(void); /* QA: verts de obra de tierra (muros de corte + cunetas) */
int     WorldHairpinVertsNear(float x, float z, float r, Vector3 *out, int maxOut); /* QA: verts de senalizacion de horquillas (bandas/skids/flechas) */
float   WorldBankY(float s, float lat); /* QA: offset de altura del peralte a arco s y lateral lat (positivo = izquierda) */
float   WorldRouteSAt(int i); /* QA: coordenada de arco s del punto i de la trazada */
int     WorldTownHouseCount(void); /* QA/API: casas del pueblo del pie (0 si no hay nucleo) */
Vector3 WorldTownHousePos(int k); /* QA/API: posicion base de la casa k del pueblo ({0} si k invalido) */
float   WorldTerrainNodeY(float x, float z); /* altura EXACTA de nodo del terreno renderizado (WorldSurfaceY + saturacion bajo calzada) */
void    WorldSetListener(Vector3 pos);
Vector3 WorldRoutePoint(int i);

/* #23: trafico NPC del Mundo, patron M7 de japon.c; select.c puenta la
 * opcion TRAFICO aqui. Densidad -1 = automatica por hora del dia. */
void    WorldTrafficSetEnabled(bool on);
bool    WorldTrafficEnabled(void);
void    WorldTrafficSetDensity(float d);
float   WorldTrafficDensity(void);
int     WorldTrafficCount(void);
int     WorldTrafficActiveCount(void);
Vector3 WorldTrafficPos(int i);
void    WorldTrafficTick(float dt); /* publico para QA (patron JaponTrafficTick) */

#endif
