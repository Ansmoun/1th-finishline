#ifndef CAR_H
#define CAR_H

#include "raylib.h"

#define CAR_MAX_GEARS 7

typedef struct CarSpec {
    float mass;
    float inertia;
    float wheelBase;
    float cgFrontRatio;
    float cgHeight;
    float wheelRadius;
    float maxSteer;
    float steerRate;
    float steerSpeedFall;
    float tireB;
    float tireC;
    float tireD;
    float tireE;
    float loadSens;
    float maxTorque;
    float redline;
    float idle;
    float shiftUp;
    float shiftDown;
    int   gearCount;
    float gears[CAR_MAX_GEARS];
    float finalDrive;
    float driveEff;
    float driveBias;
    float brakeForce;
    float brakeBias;
    float reverseForce;
    float dragCoef;
    float downforce;
    float rollResist;
    float handbrakeGrip;
    float handbrakeForce;
    float yawDamping;
    float yawFriction;
    float nitroBoost;
    float nitroDrain;
} CarSpec;

typedef struct Car {
    CarSpec spec;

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
    float   steerRad;
    float   wheelSpin;

    float   inertia;
    float   wheelBase;
    float   axleWeightRatioFront;
    float   axleWeightRatioRear;

    float   throttleInput;
    float   brakeInput;
    float   ebrakeInput;
    float   nitroInput;

    float   nitro;
    bool    nitroActive;

    float   slipRear;
    float   roll;
    float   pitch;

    bool    drifting;
    float   driftTime;
    float   driftAmount;

    float   slopeFwd;
    float   slopeRight;
    float   terrainPitch;
    float   terrainRoll;
    bool    offroad;

    int     gear;
    float   rpm;

    float   t_vF, t_vR;
    float   t_slipDeg;
    float   currentGrip;

    bool    reversing;
    float   revHoldTime;
} Car;

void    CarInit(Car *c);
void    CarApplySpec(Car *c, const CarSpec *sp);
Vector3 CarForward(const Car *c);
Vector3 CarRight(const Car *c);
void    CarUpdate(Car *c, float dt);
void    CarSetTerrain(Car *c, float groundY, float slopeFwd, float slopeRight,
                      float terrainPitch, float terrainRoll, bool onRoad);
void    CarDraw(const Car *c);
/* B8/#30: emisivos freno/reversa + cono de luz de los faros de noche.
 * WORLD-SPACE (no llama con matriz del modelo activa): ALFA debe llamarlo
 * desde DrawCarSlot DESPUES de rlPopMatrix, con nightF de JaponSkyPalette
 * (0 = dia, 1 = noche). Presupuesto Celeron: 2-4 cubos + 1 quad por coche. */
void    CarLightsDraw(const Car *c, float nightF);
/* ganchos del harness de fisica (C9): inyectar inputs y integrar sin input
 * de teclado (headless) */
void    CarTestSetInputs(Car *c, float steer, float throttle, float brake,
                         float ebrake);
void    CarTestStep(Car *c, float dt);

#endif
