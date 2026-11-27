#ifndef CAR_H
#define CAR_H

#include "raylib.h"

typedef struct {
    Vector3 position;
    Vector3 velocity;
    float   yaw;
    float   yawRate;

    float   width, height, length;

    float   maxSpeed;
    float   maxReverseSpeed;
    float   acceleration;
    float   brakeDecel;
    float   coastFriction;

    float   steerSpeedRef;
    float   steerCurrent;
    float   steerRate;
    float   maxYawRate;

    float   yawResponse;
    float   lateralGrip;
    float   currentGrip;

    bool    drifting;
    float   driftTime;

    float   t_vF, t_vR;
    float   t_slipDeg;
} Car;

void    CarInit(Car *c);
Vector3 CarForward(const Car *c);
Vector3 CarRight(const Car *c);
void    CarUpdate(Car *c, float dt);
void    CarDraw(const Car *c);

#endif
