#include "camera.h"
#include <math.h>

#define CAM_VEL_MIN      3.0f
#define CAM_NOSE_BIAS    0.25f
#define CAM_HEADING_K    5.0f
#define CAM_ZOOM_VEL     0.010f
#define CAM_ZOOM_MAX     0.5f

/* pulido de game-feel (BRAVO) */
#define CAM_FOV_BASE     60.0f
#define CAM_FOV_VEL      0.16f     /* deg por m/s */
#define CAM_FOV_MAX      14.0f     /* tope de apertura por velocidad */
#define CAM_FOV_NITRO    6.0f      /* extra con nitro activo */
#define CAM_FOV_K        4.0f      /* suavizado del FOV */
#define CAM_ROLL_G       0.035f    /* rad por g lateral */
#define CAM_ROLL_MAX     0.06f     /* ~3.4 deg, sutil */
#define CAM_ROLL_K       3.5f
#define CAM_SHAKE_DECAY  6.0f
#define CAM_VIB_OFFROAD  0.014f    /* vibracion fuera de pista a v fundo */

static float WrapAngle(float a) {
    while (a >  PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

static float MixAngle(float a, float b, float t) {
    return a + WrapAngle(b - a) * t;
}

void ChaseCamInit(ChaseCam *cc) {
    cc->dist = 4.1f;
    cc->height = 2.05f;
    cc->lookAhead = 1.2f;
    cc->smoothK = 8.0f;
    cc->heading = 0.0f;
    cc->fov = CAM_FOV_BASE;
    cc->roll = 0.0f;
    cc->shake = 0.0f;
    cc->cam = (Camera3D){
        .position = {0.0f, 2.05f, 4.1f},
        .target = {0.0f, 0.5f, 0.0f},
        .up = {0.0f, 1.0f, 0.0f},
        .fovy = CAM_FOV_BASE,
        .projection = CAMERA_PERSPECTIVE,
    };
}

void ChaseCamKick(ChaseCam *cc, float mag) {
    if (mag < 0.0f) mag = 0.0f;
    if (mag > 1.2f) mag = 1.2f;
    if (mag > cc->shake) cc->shake = mag;
}

static float DesiredHeading(const Car *car) {
    float vAbs = sqrtf(car->velocity.x * car->velocity.x +
                       car->velocity.z * car->velocity.z);
    if (vAbs < CAM_VEL_MIN) return car->yaw;
    float velAng = atan2f(-car->velocity.x, -car->velocity.z);
    return MixAngle(velAng, car->yaw, CAM_NOSE_BIAS);
}

static void Place(const ChaseCam *cc, const Car *car, Vector3 *pos, Vector3 *tgt) {
    Vector3 dir = { -sinf(cc->heading), 0.0f, -cosf(cc->heading) };
    float vAbs = sqrtf(car->velocity.x * car->velocity.x +
                       car->velocity.z * car->velocity.z);
    float dist = cc->dist + fminf(vAbs * CAM_ZOOM_VEL, CAM_ZOOM_MAX);
    *pos = (Vector3){
        car->position.x - dir.x * dist,
        car->position.y + cc->height,
        car->position.z - dir.z * dist
    };
    *tgt = (Vector3){
        car->position.x + dir.x * cc->lookAhead,
        car->position.y + 0.5f,
        car->position.z + dir.z * cc->lookAhead
    };
}

void ChaseCamUpdate(ChaseCam *cc, const Car *car, float dt) {
    float des = DesiredHeading(car);
    float ah = 1.0f - expf(-CAM_HEADING_K * dt);
    cc->heading += WrapAngle(des - cc->heading) * ah;

    Vector3 dp, dtgt;
    Place(cc, car, &dp, &dtgt);

    // X/Z RIGIDOS: con suavizado exponencial la camara queda v/smoothK metros
    // por detras a velocidad v (a fondo el coche se alejaba de la camara).
    // El giro ya lo amortigua el heading; solo la altura se suaviza (baches).
    float ay = 1.0f - expf(-cc->smoothK * dt);
    cc->cam.position.x = dp.x;
    cc->cam.position.z = dp.z;
    cc->cam.position.y += (dp.y - cc->cam.position.y) * ay;

    /* sacudida de impacto: decae sola, ruido direccional por seno doble */
    if (cc->shake > 0.0005f) {
        float t = (float)GetTime();
        cc->shake *= expf(-CAM_SHAKE_DECAY * dt);
        cc->cam.position.x += sinf(t * 47.0f) * cc->shake * 0.35f;
        cc->cam.position.y += sinf(t * 61.0f + 1.7f) * cc->shake * 0.30f;
    }
    /* vibracion fuera de pista proporcional a velocidad */
    if (car->offroad) {
        float vAbs = sqrtf(car->velocity.x * car->velocity.x +
                           car->velocity.z * car->velocity.z);
        float vib = CAM_VIB_OFFROAD * fminf(vAbs / 40.0f, 1.0f);
        float t = (float)GetTime();
        cc->cam.position.y += sinf(t * 83.0f) * vib;
        cc->cam.position.x += sinf(t * 71.0f + 0.9f) * vib * 0.6f;
    }
    cc->cam.target = dtgt;

    /* FOV dinamico: velocidad + nitro, suavizado */
    float vAbs = sqrtf(car->velocity.x * car->velocity.x +
                       car->velocity.z * car->velocity.z);
    float fovDes = CAM_FOV_BASE + fminf(vAbs * CAM_FOV_VEL, CAM_FOV_MAX);
    if (car->nitroActive) fovDes += CAM_FOV_NITRO;
    float af = 1.0f - expf(-CAM_FOV_K * dt);
    cc->fov += (fovDes - cc->fov) * af;
    cc->cam.fovy = cc->fov;

    /* roll sutil con la G lateral (inclinacion del vector up) */
    float gLat = car->accelLocal.x;
    float rollDes = -gLat * CAM_ROLL_G;
    if (rollDes >  CAM_ROLL_MAX) rollDes =  CAM_ROLL_MAX;
    if (rollDes < -CAM_ROLL_MAX) rollDes = -CAM_ROLL_MAX;
    float ar = 1.0f - expf(-CAM_ROLL_K * dt);
    cc->roll += (rollDes - cc->roll) * ar;
    Vector3 dir = { -sinf(cc->heading), 0.0f, -cosf(cc->heading) };
    float cr = cosf(cc->roll), sr = sinf(cc->roll);
    cc->cam.up = (Vector3){ -dir.z * sr, cr, dir.x * sr };
}

void ChaseCamSnap(ChaseCam *cc, const Car *car) {
    cc->heading = DesiredHeading(car);
    Place(cc, car, &cc->cam.position, &cc->cam.target);
    cc->fov = CAM_FOV_BASE;
    cc->cam.fovy = cc->fov;
    cc->roll = 0.0f;
    cc->shake = 0.0f;
    cc->cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
}
