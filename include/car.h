#ifndef CAR_H
#define CAR_H

#include "raylib.h"

typedef struct Car {
    Vector3 position;
    Vector3 velocity;

    float   yaw;
    float   yawRate;

    Vector2 velocityLocal;
    Vector2 accelLocal;
    float   absVel;

    float   steer;
    float   steerAngle;
    float   steerCurrent;

    float   inertia;
    float   wheelBase;
    float   axleWeightRatioFront;
    float   axleWeightRatioRear;

    float   throttleInput;
    float   brakeInput;
    float   ebrakeInput;
    float   nitroInput;

    float   rearGrip;
    float   frontGrip;
    float   slipRear;
    float   wCapSmooth;
    float   roll;
    float   pitch;

    bool    drifting;
    float   driftTime;

    float   nitro;
    bool    nitroActive;

    bool    launchLock;
    float   launchGripTimer;
    float   launchGripMul;

    float   slopeFwd;
    float   slopeRight;
    float   terrainPitch;
    float   terrainRoll;
    bool    offroad;

    float   t_vF, t_vR;
    float   t_slipDeg;
    float   currentGrip;
} Car;

void    CarInit(Car *c);
Vector3 CarForward(const Car *c);
Vector3 CarRight(const Car *c);
void    CarUpdate(Car *c, float dt);
void    CarSetTerrain(Car *c, float groundY, float slopeFwd, float slopeRight,
                      float terrainPitch, float terrainRoll, bool onRoad);
void    CarDraw(const Car *c);

#endif
