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
    float engineBrake;   /* par de arrastre a pie levantado (N*m al ciguenal) */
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
    float   driftDetT;
    float   driftAmount;
    float   driftBetaDeg;   /* angulo de cuerpo actual (deg), para el HUD */

    float   slopeFwd;
    float   slopeRight;
    float   terrainPitch;
    float   terrainRoll;
    bool    offroad;

    /* A3: suspension quarter-car por eje. sus_heave es la altura absoluta
     * del CG del cuerpo (en reposo = suelo + 0.5); sus_pitchD es el cabeceo
     * DINAMICO de suspension (rad, morro arriba +) sobre el terrainPitch de
     * la via; zwF/zwR son los ejes no suspendidos (llanta). */
    float   sus_heave;
    float   sus_heaveV;
    float   sus_pitchD;
    float   sus_pitchV;
    float   sus_zwF;
    float   sus_vwF;
    float   sus_zwR;
    float   sus_vwR;
    float   sus_pitchA;      /* cabeceo por aceleracion (blend visual) */
    float   sus_pitchS;      /* pendiente ESTATICA de la cuerda entre ejes
                              * (rad): equilibrio de sus_pitchD en rampa
                              * constante; se descuenta en la composicion
                              * del pitch para no contar la rampa dos veces */
    /* A3b: DOF de ROLLO de suspension (1 grado de libertad, integrado en
     * SusStep con la transferencia de carga lateral real: momento
     * m*a_y*h_cg contra muelles+barras via rigidez derivada de KS*via^2).
     * sustituye el roll kinematico falsificado por accelLocal. */
    float   sus_rollD;       /* balanceo DINAMICO de suspension (rad) */
    float   sus_rollV;
    float   sus_rollA;       /* lean estetico de derrape (blend visual) */
    float   sus_deflF;       /* deflexion de muelle por eje (m, via visual
                              * de las ruedas: dy_local = -defl) */
    float   sus_deflR;
    float   sus_groundY;     /* ultimo suelo muestreado (deteccion teleport) */
    bool    sus_airborne;    /* ambos ejes sin contacto */

    int     gear;
    float   rpm;

    float   t_vF, t_vR;
    float   t_slipDeg;
    float   currentGrip;

    bool    reversing;
    float   revHoldTime;

    /* Hito 3: arranque por revoluciones. revving = parrilla (rpm por
     * acelerador en vez de ruedas); launchBoostT = bonus de largada
     * perfecta; wheelspinT = patinada de largada quemada. */
    bool    revving;
    float   launchBoostT;
    float   wheelspinT;
} Car;

void    CarInit(Car *c);
void    CarApplySpec(Car *c, const CarSpec *sp);
Vector3 CarForward(const Car *c);
Vector3 CarRight(const Car *c);
void    CarUpdate(Car *c, float dt);
/* T5: congela el coche en sitio (cinematica de salida: clavado en parrilla). */
void    CarFreeze(Car *c);
void    CarSetTerrain(Car *c, float groundY, float slopeFwd, float slopeRight,
                      float terrainPitch, float terrainRoll, bool onRoad);
/* Hito 7 (b): colision con muros por sondas (morro/centro/cola) en vez
 * del unico circulo central: el morro ya no atraviesa el muro hasta que
 * el CENTRO lo toca. Resuelve empuje, rebote y par de choque excentrico
 * (el golpe en morro/cola gira el coche). Devuelve true si alguna sonda
 * toco muro; out (opcional) trae el golpe mas fuerte para camara/SFX. */
typedef struct {
    bool    hit;
    float   impulse;   /* m/s de velocidad normal cancelada (0 = roce) */
    Vector2 normal;    /* normal del muro del golpe mas fuerte */
    Vector3 hitPos;    /* posicion del golpe en el mundo (sonda) */
    int     probe;     /* 0 = centro, 1 = morro, 2 = cola */
} CarWallInfo;
bool    CarWallResolve(Car *c, CarWallInfo *out);
/* A3: proveedor de altura para la suspension (consulta por eje en cada
 * paso de fisica). Pasar TrackHeightAt (track.c lo instala en
 * TrackSetListener); NULL = linealizar con slopeFwd del ultimo
 * CarSetTerrain (comportamiento de los harness headless). */
void    CarSetTerrainProvider(float (*fn)(float x, float z));
void    CarDraw(const Car *c);
/* B8/#30: emisivos freno/reversa + cono de luz de los faros de noche.
 * WORLD-SPACE (no llama con matriz del modelo activa): ALFA debe llamarlo
 * desde DrawCarSlot DESPUES de rlPopMatrix, con nightF de JaponSkyPalette
 * (0 = dia, 1 = noche). Presupuesto Celeron: 2-4 cubos + 1 quad por coche. */
void    CarLightsDraw(const Car *c, float nightF);
/* Hito 6 (rec. 2 INVEST-ATMOSFERA): 2 billboards aditivos en los faros
 * (necesita la camara para el billboard). Llamar dentro de BeginMode3D
 * con el nightF de JaponSkyPalette; inerte de dia (nightF <= 0.35). */
void    CarFlaresDraw(const Car *c, float nightF, Camera3D cam);
/* ganchos del harness de fisica (C9): inyectar inputs y integrar sin input
 * de teclado (headless) */
void    CarTestSetInputs(Car *c, float steer, float throttle, float brake,
                         float ebrake);
void    CarTestStep(Car *c, float dt);
/* Hito 3: aplica el veredicto de largada (arranque.h ARRANQUE_V_*):
 * PERFECTA = boost de empuje 2 s; QUEMADA = rueda patinando 1.5 s. */
void    CarApplyLaunch(Car *c, int verdict);

#endif
