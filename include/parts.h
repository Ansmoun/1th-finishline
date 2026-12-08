#ifndef PARTS_H
#define PARTS_H

#include "car.h"

/*
 * Sistema de piezas: cada coche es el producto de sus piezas.
 * Las piezas referencian la mecanica real del coche del que salio el
 * modelo 3D (Toyota 4A-GE del AE86, Honda F20C del S2000, etc). Los
 * valores se calibraron con los datos de los simuladores de origen:
 * curvas de par, relaciones de caja, reparto de frenos y tamano de
 * neumatico de los .car de VDrift, y masa/inercia/traccion de los
 * carsim de Stunt Rally.
 *
 * El orden de CarBuildFor debe coincidir con g_modelPaths de model.c.
 */

typedef struct {
    const char *name;
    const char *realRef;
    float maxTorque;
    int   powerHp;
    float redline;
    float idle;
} EnginePart;

typedef struct {
    const char *name;
    const char *realRef;
    const char *layout;
    int   gearCount;
    float gears[CAR_MAX_GEARS];
    float finalDrive;
    float driveBias;
    float driveEff;
    float reverseForce;
} GearboxPart;

typedef struct {
    const char *name;
    const char *realRef;
    float mass;
    float inertia;
    float wheelBase;
    float cgFrontRatio;
    float cgHeight;
    float dragCoef;
    float downforce;
    float rollResist;
    float yawDamping;
    float yawFriction;
} ChassisPart;

typedef struct {
    const char *name;
    const char *realRef;
    float b, c, d, e;
    float loadSens;
    float wheelRadius;
} TirePart;

typedef struct {
    const char *name;
    float brakeForce;
    float brakeBias;
    float handbrakeForce;
    float handbrakeGrip;
} BrakePart;

typedef struct {
    const char *name;
    float maxSteer;
    float steerRate;
    float steerSpeedFall;
} SteeringPart;

typedef struct {
    int engine;
    int gearbox;
    int chassis;
    int tire;
    int brake;
    int steering;
} CarBuild;

const CarBuild *PartsBuildFor(int carIndex);
void PartsCompose(CarSpec *out, const CarBuild *b);

int   PartsPowerHp(const CarBuild *b);
float PartsMassKg(const CarBuild *b);
const char *PartsLayout(const CarBuild *b);
const char *PartsEngineName(int carIndex);
const char *PartsEngineDesc(int carIndex);
const char *PartsGearboxName(int carIndex);
const char *PartsChassisName(int carIndex);
const char *PartsTireName(int carIndex);
const char *PartsBrakeName(int carIndex);

#endif
