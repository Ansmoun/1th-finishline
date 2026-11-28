/*
 * Fisicas de coche "simcade" basadas en el modelo de Marco Monster:
 *   "Car Physics for Games" - Marco Monster (Monstrous Software)
 *   C original:  marco/Cardemo.c
 *   Adaptacion refinada (MIT): https://github.com/spacejack/carphysics2d
 * Modelo: slip angles por eje, transferencia de peso, stiffness de
 * esquina delantero/trasero, freno de mano con perdida de agarre
 * trasero, resistencia aerodinamica y de rodadura. Convencion local:
 * +x adelante, +y lateral derecha, yawRate positivo gira hacia +y.
 */
#include "car.h"
#include "rlgl.h"
#include <math.h>

#define CAR_GRAVITY           9.81f
#define CAR_MASS              1200.0f
#define CAR_INERTIA_SCALE     2.0f
#define CAR_CG_TO_FRONT_AXLE  1.25f
#define CAR_CG_TO_REAR_AXLE   1.25f
#define CAR_CG_HEIGHT         0.55f
#define CAR_TIRE_GRIP         2.0f
#define CAR_LOCK_GRIP         0.7f
#define CAR_ENGINE_FORCE      8000.0f
#define CAR_BRAKE_FORCE       12000.0f
#define CAR_EBRAKE_FORCE      4800.0f
#define CAR_WEIGHT_TRANSFER   0.2f
#define CAR_MAX_STEER         0.6f
#define CAR_STIFFNESS_FRONT   5.0f
#define CAR_STIFFNESS_REAR    5.2f
#define CAR_AIR_RESIST        2.5f
#define CAR_ROLL_RESIST       8.0f
#define CAR_MAX_REVERSE       12.0f
#define CAR_STEER_IN_RATE     3.0f
#define CAR_STEER_OUT_RATE    4.0f
#define CAR_STEER_SPEED_DIV   40.0f
#define CAR_STEER_SPEED_MAX   0.72f
#define CAR_STEER_GRIP_BUDGET 14.0f
#define CAR_YAW_DAMP          720.0f
#define CAR_STOP_SPEED        0.5f
#define CAR_DRIFT_SLIP_RAD    0.20f

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float signf(float v) {
    return (v > 0.0f) - (v < 0.0f);
}

void CarInit(Car *c) {
    float wb = CAR_CG_TO_FRONT_AXLE + CAR_CG_TO_REAR_AXLE;

    *c = (Car){
        .position = {0.0f, 0.5f, 0.0f},
        .velocity = {0.0f, 0.0f, 0.0f},
        .yaw = 0.0f, .yawRate = 0.0f,
        .velocityLocal = {0.0f, 0.0f},
        .accelLocal = {0.0f, 0.0f},
        .absVel = 0.0f,
        .steer = 0.0f, .steerAngle = 0.0f, .steerCurrent = 0.0f,
        .inertia = CAR_MASS * CAR_INERTIA_SCALE,
        .wheelBase = wb,
        .axleWeightRatioFront = CAR_CG_TO_REAR_AXLE / wb,
        .axleWeightRatioRear  = CAR_CG_TO_FRONT_AXLE / wb,
        .throttleInput = 0.0f, .brakeInput = 0.0f, .ebrakeInput = 0.0f,
        .drifting = false,
        .driftTime = 0.0f,
        .currentGrip = 1.0f,
        .t_vF = 0.0f, .t_vR = 0.0f, .t_slipDeg = 0.0f,
    };
}

Vector3 CarForward(const Car *c) { return (Vector3){ -sinf(c->yaw), 0.0f, -cosf(c->yaw) }; }
Vector3 CarRight  (const Car *c) { return (Vector3){  cosf(c->yaw), 0.0f, -sinf(c->yaw) }; }

static void CarPhysicsStep(Car *c, float dt) {
    Vector3 fwd = CarForward(c);
    Vector3 rgt = CarRight(c);

    float vx = c->velocity.x * fwd.x + c->velocity.z * fwd.z;
    float vy = c->velocity.x * rgt.x + c->velocity.z * rgt.z;

    float wFront = CAR_MASS * (c->axleWeightRatioFront * CAR_GRAVITY
                   - CAR_WEIGHT_TRANSFER * c->accelLocal.x * CAR_CG_HEIGHT / c->wheelBase);
    float wRear  = CAR_MASS * (c->axleWeightRatioRear * CAR_GRAVITY
                   + CAR_WEIGHT_TRANSFER * c->accelLocal.x * CAR_CG_HEIGHT / c->wheelBase);
    wFront = clampf(wFront, 0.0f, CAR_MASS * CAR_GRAVITY);
    wRear  = clampf(wRear,  0.0f, CAR_MASS * CAR_GRAVITY);

    float yawSpeedFront =  CAR_CG_TO_FRONT_AXLE * c->yawRate;
    float yawSpeedRear  = -CAR_CG_TO_REAR_AXLE  * c->yawRate;

    float absVx = fabsf(vx);
    float slipAngleFront = atan2f(vy + yawSpeedFront, absVx) - signf(vx) * c->steerAngle;
    float slipAngleRear  = atan2f(vy + yawSpeedRear,  absVx);

    float gripRear = CAR_TIRE_GRIP * (1.0f - c->ebrakeInput * (1.0f - CAR_LOCK_GRIP));

    float fLatFront = clampf(-CAR_STIFFNESS_FRONT * slipAngleFront,
                             -CAR_TIRE_GRIP, CAR_TIRE_GRIP) * wFront;
    float fLatRear  = clampf(-CAR_STIFFNESS_REAR * slipAngleRear,
                             -gripRear, gripRear) * wRear;

    float tractionX = c->throttleInput * CAR_ENGINE_FORCE;
    float brakeForce = fminf(c->brakeInput * CAR_BRAKE_FORCE
                       + c->ebrakeInput * CAR_EBRAKE_FORCE, CAR_BRAKE_FORCE);

    if (c->brakeInput > 0.0f && vx < 0.5f && c->throttleInput <= 0.0f) {
        tractionX = (vx > -CAR_MAX_REVERSE)
                  ? -c->brakeInput * CAR_ENGINE_FORCE * 0.5f
                  : 0.0f;
        brakeForce = 0.0f;
    }

    tractionX -= brakeForce * signf(vx);

    float forceX = -CAR_ROLL_RESIST * vx - CAR_AIR_RESIST * vx * fabsf(vx) + tractionX;
    float forceY = -CAR_ROLL_RESIST * vy - CAR_AIR_RESIST * vy * fabsf(vy)
                 + cosf(c->steerAngle) * fLatFront + fLatRear;

    c->accelLocal.x = forceX / CAR_MASS;
    c->accelLocal.y = forceY / CAR_MASS;

    float absVel = sqrtf(vx * vx + vy * vy);
    float angularTorque = fLatFront * CAR_CG_TO_FRONT_AXLE - fLatRear * CAR_CG_TO_REAR_AXLE
                        - CAR_YAW_DAMP * c->yawRate;

    if (fabsf(tractionX) < 1.0f && absVel < CAR_STOP_SPEED) {
        c->velocity.x = 0.0f;
        c->velocity.z = 0.0f;
        c->velocityLocal.x = 0.0f;
        c->velocityLocal.y = 0.0f;
        c->accelLocal.x = 0.0f;
        c->accelLocal.y = 0.0f;
        c->absVel = 0.0f;
        c->yawRate = 0.0f;
        angularTorque = 0.0f;
    }

    c->velocity.x += (c->accelLocal.x * fwd.x + c->accelLocal.y * rgt.x) * dt;
    c->velocity.z += (c->accelLocal.x * fwd.z + c->accelLocal.y * rgt.z) * dt;
    c->absVel = sqrtf(c->velocity.x * c->velocity.x + c->velocity.z * c->velocity.z);

    c->yawRate += (angularTorque / c->inertia) * dt;
    c->yaw -= c->yawRate * dt;

    c->position.x += c->velocity.x * dt;
    c->position.z += c->velocity.z * dt;

    c->velocityLocal.x = vx;
    c->velocityLocal.y = vy;
    c->t_vF = vx;
    c->t_vR = vy;
    c->t_slipDeg = atan2f(vy, fabsf(vx)) * RAD2DEG;

    bool driftingNow = fabsf(slipAngleRear) > CAR_DRIFT_SLIP_RAD && absVel > 5.0f;
    if (driftingNow) {
        c->drifting = true;
        c->driftTime += dt;
    } else {
        c->drifting = false;
        c->driftTime = 0.0f;
    }
    c->currentGrip = (gripRear * wRear > 0.0f)
                   ? fabsf(fLatRear) / (gripRear * wRear)
                   : 0.0f;
}

void CarUpdate(Car *c, float dt) {
    float steerInput = 0.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) steerInput += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  steerInput -= 1.0f;

    if (fabsf(steerInput) > 0.001f) {
        c->steer = clampf(c->steer + steerInput * CAR_STEER_IN_RATE * dt, -1.0f, 1.0f);
    } else if (c->steer > 0.0f) {
        c->steer = fmaxf(c->steer - CAR_STEER_OUT_RATE * dt, 0.0f);
    } else if (c->steer < 0.0f) {
        c->steer = fminf(c->steer + CAR_STEER_OUT_RATE * dt, 0.0f);
    }

    float speedFactor = 1.0f - fminf(CAR_STEER_SPEED_MAX, c->absVel / CAR_STEER_SPEED_DIV);
    float steerMax = CAR_MAX_STEER * speedFactor;
    float v2 = fmaxf(c->absVel * c->absVel, 10.0f);
    float gripCap = atanf(c->wheelBase * CAR_STEER_GRIP_BUDGET / v2);
    if (gripCap < steerMax) steerMax = gripCap;
    c->steerAngle = c->steer * steerMax;
    c->steerCurrent = c->steer;

    c->throttleInput = (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))   ? 1.0f : 0.0f;
    c->brakeInput    = (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) ? 1.0f : 0.0f;
    c->ebrakeInput   = IsKeyDown(KEY_SPACE) ? 1.0f : 0.0f;

    const float h = 1.0f / 120.0f;
    int steps = (int)ceilf(dt / h);
    if (steps < 1) steps = 1;
    if (steps > 8) steps = 8;
    float sub = dt / (float)steps;
    for (int i = 0; i < steps; i++) CarPhysicsStep(c, sub);
}

void CarDraw(const Car *car) {
    const float w = 1.8f, hgt = 1.0f, len = 4.0f;

    rlPushMatrix();
    rlTranslatef(car->position.x, car->position.y, car->position.z);
    rlRotatef(car->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);

    DrawCube((Vector3){0, 0, 0}, w, hgt, len, RED);
    DrawCubeWires((Vector3){0, 0, 0}, w, hgt, len, MAROON);
    DrawCube((Vector3){0, 0, -len * 0.5f - 0.2f}, 0.3f, 0.3f, 0.3f, YELLOW);
    DrawCube((Vector3){0, 0,  len * 0.5f + 0.2f}, 0.3f, 0.3f, 0.3f, BLUE);

    rlPopMatrix();
}
