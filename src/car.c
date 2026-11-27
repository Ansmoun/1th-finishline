#include "car.h"
#include "rlgl.h"
#include <math.h>

void CarInit(Car *c) {
    *c = (Car){
        .position = {0.0f, 0.5f, 0.0f},
        .velocity = {0.0f, 0.0f, 0.0f},
        .yaw = 0.0f, .yawRate = 0.0f,
        .width = 1.8f, .height = 1.0f, .length = 4.0f,
        .maxSpeed = 35.0f, .maxReverseSpeed = 8.0f,
        .acceleration = 12.0f, .brakeDecel = 20.0f,
        .coastFriction = 0.4f,
        .steerSpeedRef = 20.0f, .steerCurrent = 0.0f,
        .steerRate = 4.0f, .maxYawRate = 1.8f,
        .yawResponse = 8.0f,
        .lateralGrip = 20.0f,
        .currentGrip = 20.0f,
        .drifting = false,
        .driftTime = 0.0f,
    };
}

Vector3 CarForward(const Car *c) { return (Vector3){ -sinf(c->yaw), 0.0f, -cosf(c->yaw) }; }
Vector3 CarRight  (const Car *c) { return (Vector3){  cosf(c->yaw), 0.0f, -sinf(c->yaw) }; }

void CarUpdate(Car *c, float dt) {
    Vector3 fwd = CarForward(c);
    Vector3 rgt = CarRight(c);

    float vF = c->velocity.x * fwd.x + c->velocity.z * fwd.z;
    float vR = c->velocity.x * rgt.x + c->velocity.z * rgt.z;

    float steerTarget = 0.0f;
    if (IsKeyDown(KEY_A)) steerTarget += 1.0f;
    if (IsKeyDown(KEY_D)) steerTarget -= 1.0f;

    float dSteer  = steerTarget - c->steerCurrent;
    float maxStep = c->steerRate * dt;
    if (dSteer >  maxStep) dSteer =  maxStep;
    if (dSteer < -maxStep) dSteer = -maxStep;
    c->steerCurrent += dSteer;

    if (IsKeyDown(KEY_W)) vF += c->acceleration * dt;
    if (IsKeyDown(KEY_S)) vF -= c->brakeDecel * dt;
    if (!IsKeyDown(KEY_W) && !IsKeyDown(KEY_S)) vF *= expf(-c->coastFriction * dt);
    vF = fmaxf(-c->maxReverseSpeed, fminf(c->maxSpeed, vF));

    float vAbs = fabsf(vF);
    float speedFactor = vAbs / (vAbs + c->steerSpeedRef);
    float currentSlipDeg = (vAbs > 0.5f) ? atan2f(fabsf(vR), fabsf(vF)) * RAD2DEG : 0.0f;

    bool handbrakeInput = IsKeyDown(KEY_SPACE);

    if (!c->drifting && handbrakeInput && vAbs > 5.0f && fabsf(c->steerCurrent) > 0.15f) {
        c->drifting = true;
        c->driftTime = 0.0f;
    }

    float grip_target = c->lateralGrip;
    float yawMult = 1.0f;

    if (c->drifting) {
        c->driftTime += dt;

        if (handbrakeInput) {
            if (IsKeyDown(KEY_W))      { grip_target = 3.5f; yawMult = 1.15f; }
            else if (IsKeyDown(KEY_S)) { grip_target = 0.7f; yawMult = 1.60f; }
            else                       { grip_target = 1.3f; yawMult = 1.40f; }
        } else {
            grip_target = c->lateralGrip;
            yawMult = 1.0f + 0.4f * (c->currentGrip / c->lateralGrip);
        }

        if (!handbrakeInput && currentSlipDeg < 5.0f) { c->drifting = false; c->driftTime = 0.0f; }
        if (vAbs < 3.0f)                              { c->drifting = false; c->driftTime = 0.0f; }
    }

    float gripBlendRate;
    if (c->drifting && !handbrakeInput) {
        gripBlendRate = IsKeyDown(KEY_W) ? 5.0f : 2.0f;
    } else {
        gripBlendRate = 15.0f;
    }
    float gripBlend = 1.0f - expf(-gripBlendRate * dt);
    c->currentGrip += (grip_target - c->currentGrip) * gripBlend;

    float targetYaw = c->steerCurrent * c->maxYawRate * speedFactor * yawMult;
    if (vF < 0.0f) targetYaw = -targetYaw;

    float yawBlend = 1.0f - expf(-c->yawResponse * dt);
    c->yawRate += (targetYaw - c->yawRate) * yawBlend;

    vR *= expf(-c->currentGrip * dt);

    // Coste de velocidad por slip: cuanto mas angulo, mas frena
    float slipRad = (vAbs > 0.1f) ? atan2f(fabsf(vR), vAbs) : 0.0f;
    float slipFactor = sinf(slipRad);
    float dragCoeff  = c->drifting ? 0.5f : 0.1f;
    vF -= vAbs * slipFactor * dragCoeff * dt;
    if (vF < 0.0f && !IsKeyDown(KEY_S)) vF = 0.0f;

    c->velocity.x = vF * fwd.x + vR * rgt.x;
    c->velocity.z = vF * fwd.z + vR * rgt.z;
    c->yaw += c->yawRate * dt;

    c->position.x += c->velocity.x * dt;
    c->position.z += c->velocity.z * dt;

    c->t_vF = vF;
    c->t_vR = vR;
    c->t_slipDeg = currentSlipDeg;
}

void CarDraw(const Car *car) {
    rlPushMatrix();
    rlTranslatef(car->position.x, car->position.y, car->position.z);
    rlRotatef(car->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);

    DrawCube((Vector3){0, 0, 0}, car->width, car->height, car->length, RED);
    DrawCubeWires((Vector3){0, 0, 0}, car->width, car->height, car->length, MAROON);
    DrawCube((Vector3){0, 0, -car->length * 0.5f - 0.2f}, 0.3f, 0.3f, 0.3f, YELLOW);
    DrawCube((Vector3){0, 0,  car->length * 0.5f + 0.2f}, 0.3f, 0.3f, 0.3f, BLUE);

    rlPopMatrix();
}
