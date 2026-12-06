#include "camera.h"
#include <math.h>

#define CAM_VEL_MIN      3.0f
#define CAM_NOSE_BIAS    0.25f
#define CAM_HEADING_K    5.0f
#define CAM_ZOOM_VEL     0.010f
#define CAM_ZOOM_MAX     0.5f

static float WrapAngle(float a) {
    while (a >  PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

static float MixAngle(float a, float b, float t) {
    return a + WrapAngle(b - a) * t;
}

void ChaseCamInit(ChaseCam *cc) {
    cc->dist = 3.8f;
    cc->height = 2.05f;
    cc->lookAhead = 1.2f;
    cc->smoothK = 8.0f;
    cc->heading = 0.0f;
    cc->cam = (Camera3D){
        .position = {0.0f, 2.05f, 3.8f},
        .target = {0.0f, 0.5f, 0.0f},
        .up = {0.0f, 1.0f, 0.0f},
        .fovy = 60.0f,
        .projection = CAMERA_PERSPECTIVE,
    };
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
    cc->cam.target = dtgt;
}

void ChaseCamSnap(ChaseCam *cc, const Car *car) {
    cc->heading = DesiredHeading(car);
    Place(cc, car, &cc->cam.position, &cc->cam.target);
}
