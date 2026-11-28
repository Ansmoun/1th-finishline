#ifndef CAMERA_H
#define CAMERA_H

#include "raylib.h"
#include "car.h"

typedef struct {
    Camera3D cam;
    float    dist;
    float    height;
    float    lookAhead;
    float    smoothK;
    float    heading;
} ChaseCam;

void ChaseCamInit(ChaseCam *cc);
void ChaseCamUpdate(ChaseCam *cc, const Car *car, float dt);
void ChaseCamSnap(ChaseCam *cc, const Car *car);

#endif
