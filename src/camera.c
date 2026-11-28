#include "camera.h"
#include <math.h>

#define CAM_VEL_MIN      3.0f
#define CAM_NOSE_BIAS    0.25f
#define CAM_HEADING_K    5.0f

static float WrapAngle(float a) {
    while (a >  PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

static float MixAngle(float a, float b, float t) {
    return a + WrapAngle(b - a) * t;
}

void ChaseCamInit(ChaseCam *cc) {
    cc->dist = 8.0f;
    cc->height = 4.0f;
    cc->lookAhead = 2.0f;
    cc->smoothK = 8.0f;
    cc->heading = 0.0f;
    cc->cam = (Camera3D){
        .position = {0.0f, 4.0f, 8.0f},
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
    *pos = (Vector3){
        car->position.x - dir.x * cc->dist,
        car->position.y + cc->height,
        car->position.z - dir.z * cc->dist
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
    float a = 1.0f - expf(-cc->smoothK * dt);

    cc->cam.position.x += (dp.x - cc->cam.position.x) * a;
    cc->cam.position.y += (dp.y - cc->cam.position.y) * a;
    cc->cam.position.z += (dp.z - cc->cam.position.z) * a;
    cc->cam.target.x   += (dtgt.x - cc->cam.target.x) * a;
    cc->cam.target.y   += (dtgt.y - cc->cam.target.y) * a;
    cc->cam.target.z   += (dtgt.z - cc->cam.target.z) * a;
}

void ChaseCamSnap(ChaseCam *cc, const Car *car) {
    cc->heading = DesiredHeading(car);
    Place(cc, car, &cc->cam.position, &cc->cam.target);
}
