#ifndef DECOR_H
#define DECOR_H

#include "raylib.h"

void DecorBuild(void);
void DecorDraw(Vector3 camPos);
void DecorUnload(void);
int  DecorInstanceCount(void);
const char *DecorStatus(void);

#endif
