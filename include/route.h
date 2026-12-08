#ifndef ROUTE_H
#define ROUTE_H

#include "raylib.h"
#include <stdbool.h>

bool    RouteLoad(const char *rel);
void    RouteUnload(void);
bool    RouteActive(void);
int     RouteCount(void);
float   RouteLength(void);
Vector3 RoutePointAt(int i);
void    RouteResetHint(void);
float   RouteProgressAt(float x, float z, float *distOut);

#endif
