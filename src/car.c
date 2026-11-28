/*
 * Fisicas "simcade arcade" estilo NFS Carbon / Juiced 2.
 * Base: modelo de bicicleta de Marco Monster ("Car Physics for Games")
 * con la adaptacion de https://github.com/spacejack/carphysics2d (MIT).
 *   - Modo agarre: asistencia de guinada (el coche ataca curvas como un
 *     monoplaza, rotacion exacta segun volante, limitada por agarre).
 *   - Modo drift: la asistencia se libera; freno de mano inicia el derrape,
 *     el acelerar abre la trazada y el frenar la cierra (circulo de
 *     friccion + transferencia de peso + amortiguacion variable).
 *   - Inclinacion de carroceria (roll/pitch) derivada de la aceleracion real.
 * Convencion local: +x adelante, +y lateral derecha.
 */
#include "car.h"
#include "input.h"
#include "rlgl.h"
#include <math.h>

#define CAR_GRAVITY           9.81f
#define CAR_MASS              1200.0f
#define CAR_INERTIA_SCALE     1.35f
#define CAR_CG_TO_FRONT_AXLE  1.25f
#define CAR_CG_TO_REAR_AXLE   1.25f
#define CAR_CG_HEIGHT         0.55f
#define CAR_TIRE_GRIP         2.8f
#define CAR_GRIP_FRONT        2.6f
#define CAR_GRIP_REAR         3.1f
#define CAR_LOCK_GRIP         0.45f
#define CAR_ENGINE_FORCE      9500.0f
#define CAR_ENGINE_BRAKE      2400.0f
#define CAR_BRAKE_FORCE       14000.0f
#define CAR_EBRAKE_FORCE      6000.0f
#define CAR_WEIGHT_TRANSFER   0.55f
#define CAR_MAX_STEER         0.62f
#define CAR_STIFFNESS_FRONT   18.0f
#define CAR_STIFFNESS_REAR    20.0f
#define CAR_YAW_ASSIST_DRIFT  8.0f
#define CAR_SLIP_GUARD_LO     0.6f
#define CAR_SLIP_GUARD_RANGE  0.3f
#define CAR_SLIP_GUARD_GAIN   10.0f
#define CAR_DRIFT_K_BASE      1.05f
#define CAR_DRIFT_K_THROTTLE  1.5f
#define CAR_DRIFT_K_BRAKE     1.45f
#define CAR_DRIFT_THRUST      3200.0f
#define CAR_DRIFT_LAT_DRAG    0.45f
#define CAR_TRAIL_YAW_BONUS   0.12f
#define CAR_THROTTLE_PUSH     0.10f
#define CAR_WCAP_RISE_FAST    4.0f
#define CAR_WCAP_RISE_SLOW    0.6f
#define CAR_SLIP_RISE_LO      0.18f
#define CAR_DRIFT_WDES_MAX    1.5f
#define CAR_DRIFT_SLIP_LO     0.35f
#define CAR_DRIFT_SLIP_RANGE  0.55f
#define CAR_DRIFT_SLIP_CUT    0.7f
#define CAR_YAW_DAMP_DRIFT    300.0f
#define CAR_SPIN_YAWRATE      2.2f
#define CAR_REAR_SLIP_RECOVER 0.4f
#define CAR_AIR_RESIST        2.6f
#define CAR_ROLL_RESIST       7.0f
#define CAR_MAX_REVERSE       12.0f
#define CAR_STEER_IN_RATE     6.0f
#define CAR_STEER_OUT_RATE    9.0f
#define CAR_STEER_SPEED_DIV   60.0f
#define CAR_STEER_SPEED_MAX   0.5f
#define CAR_GRIP_LAT_G        2.2f
#define CAR_YAW_ASSIST        9.0f
#define CAR_YAW_DAMP          400.0f
#define CAR_YAW_DAMP_SPIN     700.0f
#define CAR_DRIFT_REAR_EBRAKE 0.45f
#define CAR_DRIFT_FRONT_DRIFT 0.72f
#define CAR_DRIFT_FRONT_EBRAKE 0.5f
#define CAR_DRIFT_REAR_THROTT 0.62f
#define CAR_DRIFT_REAR_COAST  0.92f
#define CAR_DRIFT_REAR_BRAKE  0.95f
#define CAR_DRIFT_AUTO_SLIP   0.55f
#define CAR_DRIFT_EXIT_SLIP   0.14f
#define CAR_DRIFT_EXIT_SPD    4.0f
#define CAR_DRIFT_ENTER_SPD   6.0f
#define CAR_GRIP_BLEND        8.0f
#define CAR_ELLIPSE_SOFT      1.0f
#define CAR_ROLL_GAIN         0.008f
#define CAR_DRIFT_ROLL_GAIN   0.25f
#define CAR_PITCH_GAIN        0.009f
#define CAR_MAX_ROLL          0.24f
#define CAR_MAX_PITCH         0.12f
#define CAR_MAX_ROLL_TOTAL    0.60f
#define CAR_MAX_PITCH_TOTAL   0.50f
#define CAR_BODY_BLEND        8.0f
#define CAR_STOP_SPEED        0.5f
#define CAR_NITRO_MAX         100.0f
#define CAR_NITRO_FORCE       6000.0f
#define CAR_NITRO_DRAIN       30.0f
#define CAR_OFFROAD_DRAG      120.0f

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
        .nitroInput = 0.0f,
        .nitro = CAR_NITRO_MAX, .nitroActive = false,
        .rearGrip = CAR_GRIP_REAR,
        .frontGrip = CAR_GRIP_FRONT,
        .slipRear = 0.0f,
        .wCapSmooth = 0.0f,
        .roll = 0.0f, .pitch = 0.0f,
        .drifting = false,
        .driftTime = 0.0f,
        .t_vF = 0.0f, .t_vR = 0.0f, .t_slipDeg = 0.0f,
        .currentGrip = 1.0f,
        .launchLock = false,
        .launchGripTimer = 0.0f,
        .launchGripMul = 1.0f,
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
    wFront = clampf(wFront, 0.15f * CAR_MASS * CAR_GRAVITY, CAR_MASS * CAR_GRAVITY);
    wRear  = clampf(wRear,  0.15f * CAR_MASS * CAR_GRAVITY, CAR_MASS * CAR_GRAVITY);

    float yawSpeedFront =  CAR_CG_TO_FRONT_AXLE * c->yawRate;
    float yawSpeedRear  = -CAR_CG_TO_REAR_AXLE  * c->yawRate;

    float absVx = fabsf(vx);
    float slipAngleFront = atan2f(vy + yawSpeedFront, absVx) - signf(vx) * c->steerAngle;
    float slipAngleRear  = atan2f(vy + yawSpeedRear,  absVx);

    float absVel = sqrtf(vx * vx + vy * vy);

    bool driftEntry = (c->ebrakeInput > 0.0f && fabsf(c->steer) > 0.15f && vx > CAR_DRIFT_ENTER_SPD)
                   || (fabsf(slipAngleRear) > CAR_DRIFT_AUTO_SLIP && absVx > 2.0f * CAR_DRIFT_ENTER_SPD
                       && c->brakeInput <= 0.0f);
    if (!c->drifting && driftEntry) c->drifting = true;
    if (c->drifting && ((!c->ebrakeInput && fabsf(slipAngleRear) < CAR_DRIFT_EXIT_SLIP)
                    || sqrtf(vx * vx + vy * vy) < CAR_DRIFT_EXIT_SPD)) c->drifting = false;

    float rearGripTarget = CAR_GRIP_REAR;
    if (c->ebrakeInput > 0.0f)          rearGripTarget = CAR_GRIP_REAR * CAR_LOCK_GRIP;
    else if (c->drifting) {
        if (c->brakeInput > 0.0f)       rearGripTarget = CAR_GRIP_REAR * CAR_DRIFT_REAR_BRAKE;
        else if (c->throttleInput > 0.0f) rearGripTarget = CAR_GRIP_REAR * CAR_DRIFT_REAR_THROTT;
        else                            rearGripTarget = CAR_GRIP_REAR * CAR_DRIFT_REAR_COAST;
    }
    float slipAbs = fabsf(slipAngleRear);
    rearGripTarget *= 1.0f + 1.5f * clampf((slipAbs - CAR_REAR_SLIP_RECOVER) / 0.4f, 0.0f, 1.0f);
    rearGripTarget = fminf(rearGripTarget, CAR_GRIP_REAR);
    if (c->offroad) rearGripTarget *= 0.85f;
    c->rearGrip += (rearGripTarget - c->rearGrip) * (1.0f - expf(-CAR_GRIP_BLEND * dt));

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
    if (c->throttleInput <= 0.0f && vx > 0.5f) tractionX -= CAR_ENGINE_BRAKE;

    if (!c->nitroActive && c->nitroInput > 0.0f && c->nitro > 1.0f && vx > 1.0f)
        c->nitroActive = true;
    float nitroExtra = 0.0f;
    if (c->nitroActive) {
        nitroExtra = CAR_NITRO_FORCE;
        c->nitro = fmaxf(c->nitro - CAR_NITRO_DRAIN * dt, 0.0f);
        if (c->nitro <= 0.0f) c->nitroActive = false;
    }
    tractionX += nitroExtra;

    float driftThrust = (c->drifting && c->throttleInput > 0.0f && absVel > 5.0f)
                      ? CAR_DRIFT_THRUST * clampf(slipAbs / 0.5f, 0.0f, 1.0f)
                      : 0.0f;
    float latDragScale = c->drifting ? CAR_DRIFT_LAT_DRAG : 1.0f;

    float driveForce = fmaxf(tractionX - 0.5f * nitroExtra, 0.0f);
    float ellipseRatio = 0.0f;
    if (c->rearGrip * wRear > 1.0f)
        ellipseRatio = driveForce / (c->rearGrip * wRear);
    ellipseRatio = fminf(ellipseRatio, 0.92f);
    float gripFrontTarget = c->drifting
                          ? CAR_GRIP_FRONT * (c->ebrakeInput > 0.0f ? CAR_DRIFT_FRONT_EBRAKE : CAR_DRIFT_FRONT_DRIFT)
                          : CAR_GRIP_FRONT;
    if (c->offroad) gripFrontTarget *= 0.85f;
    c->frontGrip += (gripFrontTarget - c->frontGrip) * (1.0f - expf(-CAR_GRIP_BLEND * dt));

    float gripRearEff = c->rearGrip * sqrtf(1.0f - CAR_ELLIPSE_SOFT * ellipseRatio * ellipseRatio);
    if (c->launchGripTimer > 0.0f) gripRearEff *= c->launchGripMul;

    float fLatFront = clampf(-CAR_STIFFNESS_FRONT * slipAngleFront,
                             -c->frontGrip, c->frontGrip) * wFront;
    float fLatRear  = clampf(-CAR_STIFFNESS_REAR * slipAngleRear,
                             -gripRearEff, gripRearEff) * wRear;

    float offDrag = c->offroad ? CAR_OFFROAD_DRAG : 0.0f;
    float slopeForceF = -CAR_GRAVITY * CAR_MASS * c->slopeFwd;
    float slopeForceR = -CAR_GRAVITY * CAR_MASS * c->slopeRight;
    float forceX = -CAR_ROLL_RESIST * vx - CAR_AIR_RESIST * vx * fabsf(vx) - offDrag * vx
                 + tractionX + slopeForceF;
    float forceY = -CAR_ROLL_RESIST * vy * latDragScale - CAR_AIR_RESIST * vy * fabsf(vy) * latDragScale
                 - offDrag * vy
                 + cosf(c->steerAngle) * fLatFront + fLatRear + slopeForceR;
    if (driftThrust > 0.0f) {
        forceX += driftThrust * (vx / absVel);
        forceY += driftThrust * (vy / absVel);
    }

    c->accelLocal.x = forceX / CAR_MASS;
    c->accelLocal.y = forceY / CAR_MASS;

    float yawTorque = fLatFront * CAR_CG_TO_FRONT_AXLE - fLatRear * CAR_CG_TO_REAR_AXLE;

    float wCapRaw = CAR_GRIP_LAT_G * CAR_GRAVITY / fmaxf(fabsf(vx), 5.0f);
    float riseRate = (slipAbs < CAR_SLIP_RISE_LO) ? CAR_WCAP_RISE_FAST : CAR_WCAP_RISE_SLOW;
    if (wCapRaw < c->wCapSmooth || c->drifting) c->wCapSmooth = wCapRaw;
    else c->wCapSmooth = fminf(wCapRaw, c->wCapSmooth + riseRate * dt);
    float wCap = c->wCapSmooth;
    if (!c->drifting)
        wCap *= 1.0f + CAR_TRAIL_YAW_BONUS * c->brakeInput - CAR_THROTTLE_PUSH * c->throttleInput;
    float yawGain = CAR_YAW_ASSIST;
    float yawDamp = CAR_YAW_DAMP;
    float kDrift = 1.0f;

    if (c->drifting) {
        yawGain = CAR_YAW_ASSIST_DRIFT;
        yawDamp = CAR_YAW_DAMP_DRIFT;
        kDrift = CAR_DRIFT_K_BASE;
        if (c->throttleInput > 0.0f) kDrift = CAR_DRIFT_K_THROTTLE;
        if (c->brakeInput > 0.0f)    kDrift = CAR_DRIFT_K_BRAKE;
        kDrift *= 1.0f - CAR_DRIFT_SLIP_CUT * clampf((slipAbs - CAR_DRIFT_SLIP_LO) / CAR_DRIFT_SLIP_RANGE, 0.0f, 1.0f);
    }

    if (absVx > 1.0f) {
        float wKin = vx * tanf(c->steerAngle) / c->wheelBase;
        float wDes = clampf(wKin, -wCap * kDrift, wCap * kDrift);
        if (c->drifting) wDes = clampf(wDes, -CAR_DRIFT_WDES_MAX, CAR_DRIFT_WDES_MAX);
        yawTorque += yawGain * c->inertia * (wDes - c->yawRate);
    }

    yawTorque -= yawDamp * c->yawRate;
    if (slipAbs > CAR_SLIP_GUARD_LO)
        yawTorque -= signf(c->yawRate) * c->inertia * CAR_SLIP_GUARD_GAIN
                   * clampf((slipAbs - CAR_SLIP_GUARD_LO) / CAR_SLIP_GUARD_RANGE, 0.0f, 1.0f);
    if (fabsf(c->yawRate) > CAR_SPIN_YAWRATE)
        yawTorque -= signf(c->yawRate) * c->inertia * 6.0f * (fabsf(c->yawRate) - CAR_SPIN_YAWRATE);

    if (absVel < CAR_STOP_SPEED && c->throttleInput <= 0.0f && c->brakeInput <= 0.0f
        && fabsf(c->slopeFwd) < 0.02f && fabsf(c->slopeRight) < 0.02f) {
        c->velocity.x = 0.0f;
        c->velocity.z = 0.0f;
        c->velocityLocal.x = 0.0f;
        c->velocityLocal.y = 0.0f;
        c->accelLocal.x = 0.0f;
        c->accelLocal.y = 0.0f;
        c->absVel = 0.0f;
        c->yawRate = 0.0f;
        c->drifting = false;
        yawTorque = 0.0f;
    }

    c->velocity.x += (c->accelLocal.x * fwd.x + c->accelLocal.y * rgt.x) * dt;
    c->velocity.z += (c->accelLocal.x * fwd.z + c->accelLocal.y * rgt.z) * dt;
    c->absVel = sqrtf(c->velocity.x * c->velocity.x + c->velocity.z * c->velocity.z);

    c->yawRate += (yawTorque / c->inertia) * dt;
    c->yaw -= c->yawRate * dt;

    c->position.x += c->velocity.x * dt;
    c->position.z += c->velocity.z * dt;

    c->velocityLocal.x = vx;
    c->velocityLocal.y = vy;
    c->t_vF = vx;
    c->t_vR = vy;
    c->t_slipDeg = atan2f(vy, fabsf(vx)) * RAD2DEG;
    c->slipRear = slipAngleRear;
    c->currentGrip = (c->rearGrip > 0.0f) ? gripRearEff / c->rearGrip : 0.0f;
}

void CarUpdate(Car *c, float dt) {
    if (c->launchGripTimer > 0.0f) c->launchGripTimer -= dt;

    if (c->launchLock) {
        c->steer = 0.0f;
        c->steerAngle = 0.0f;
        c->steerCurrent = 0.0f;
        c->throttleInput = 0.0f;
        c->brakeInput = 0.0f;
        c->ebrakeInput = 0.0f;
        c->nitroInput = 0.0f;
        c->velocity.x = 0.0f; c->velocity.y = 0.0f; c->velocity.z = 0.0f;
        c->velocityLocal.x = 0.0f; c->velocityLocal.y = 0.0f;
        c->absVel = 0.0f;
        c->t_vF = 0.0f; c->t_vR = 0.0f; c->t_slipDeg = 0.0f;
        c->yawRate = 0.0f;
        c->drifting = false;
        c->driftTime = 0.0f;
        return;
    }

    float steerInput = 0.0f;
    if (IsActionDown(INPUT_RIGHT)) steerInput += 1.0f;
    if (IsActionDown(INPUT_LEFT))  steerInput -= 1.0f;

    if (fabsf(steerInput) > 0.001f) {
        c->steer = clampf(c->steer + steerInput * CAR_STEER_IN_RATE * dt, -1.0f, 1.0f);
    } else if (c->steer > 0.0f) {
        c->steer = fmaxf(c->steer - CAR_STEER_OUT_RATE * dt, 0.0f);
    } else if (c->steer < 0.0f) {
        c->steer = fminf(c->steer + CAR_STEER_OUT_RATE * dt, 0.0f);
    }

    float speedFactor = 1.0f - fminf(CAR_STEER_SPEED_MAX, c->absVel / CAR_STEER_SPEED_DIV);
    float steerMax = c->drifting ? CAR_MAX_STEER : CAR_MAX_STEER * speedFactor;
    c->steerAngle = c->steer * steerMax;
    c->steerCurrent = c->steer;

    c->throttleInput = IsActionDown(INPUT_ACCELERATE) ? 1.0f : 0.0f;
    c->brakeInput    = IsActionDown(INPUT_BRAKE)      ? 1.0f : 0.0f;
    c->ebrakeInput   = IsActionDown(INPUT_HANDBRAKE)  ? 1.0f : 0.0f;
    c->nitroInput    = IsActionDown(INPUT_NITRO)      ? 1.0f : 0.0f;

    const float h = 1.0f / 120.0f;
    int steps = (int)ceilf(dt / h);
    if (steps < 1) steps = 1;
    if (steps > 8) steps = 8;
    float sub = dt / (float)steps;
    for (int i = 0; i < steps; i++) CarPhysicsStep(c, sub);

    if (c->drifting) c->driftTime += dt; else c->driftTime = 0.0f;

    float rollTarget = clampf(c->accelLocal.y * CAR_ROLL_GAIN, -CAR_MAX_ROLL, CAR_MAX_ROLL);
    if (c->drifting) {
        rollTarget -= c->slipRear * CAR_DRIFT_ROLL_GAIN;
        rollTarget  = clampf(rollTarget, -CAR_MAX_ROLL, CAR_MAX_ROLL);
    }
    float pitchTarget = clampf(c->accelLocal.x * CAR_PITCH_GAIN, -CAR_MAX_PITCH, CAR_MAX_PITCH);
    pitchTarget += c->terrainPitch;
    rollTarget += c->terrainRoll;
    rollTarget  = clampf(rollTarget, -CAR_MAX_ROLL_TOTAL, CAR_MAX_ROLL_TOTAL);
    pitchTarget = clampf(pitchTarget, -CAR_MAX_PITCH_TOTAL, CAR_MAX_PITCH_TOTAL);
    float bodyBlend = 1.0f - expf(-CAR_BODY_BLEND * dt);
    c->roll  += (rollTarget  - c->roll)  * bodyBlend;
    c->pitch += (pitchTarget - c->pitch) * bodyBlend;
}

void CarSetTerrain(Car *c, float groundY, float slopeFwd, float slopeRight,
                   float terrainPitch, float terrainRoll, bool onRoad) {
    c->slopeFwd = slopeFwd;
    c->slopeRight = slopeRight;
    c->terrainPitch = terrainPitch;
    c->terrainRoll = terrainRoll;
    c->offroad = !onRoad;
    c->position.y = groundY + 0.5f;
}

void CarDraw(const Car *car) {
    const float w = 1.8f, hgt = 1.0f, len = 4.0f;

    rlPushMatrix();
    rlTranslatef(car->position.x, car->position.y, car->position.z);
    rlRotatef(car->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlRotatef(car->pitch * RAD2DEG, 1.0f, 0.0f, 0.0f);
    rlRotatef(car->roll * RAD2DEG, 0.0f, 0.0f, 1.0f);

    DrawCube((Vector3){0, 0, 0}, w, hgt, len, RED);
    DrawCubeWires((Vector3){0, 0, 0}, w, hgt, len, MAROON);
    DrawCube((Vector3){0, 0, -len * 0.5f - 0.2f}, 0.3f, 0.3f, 0.3f, YELLOW);
    DrawCube((Vector3){0, 0,  len * 0.5f + 0.2f}, 0.3f, 0.3f, 0.3f, BLUE);

    rlPopMatrix();
}
