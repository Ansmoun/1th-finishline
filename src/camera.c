#include "camera.h"
#include <math.h>

void ChaseCamInit(ChaseCam *cc) {
    cc->dist = 8.0f;
    cc->height = 4.0f;
    cc->lookAhead = 2.0f;
    cc->smoothK = 8.0f;
    cc->cam = (Camera3D){
        .position = {0.0f, 4.0f, 8.0f},
        .target = {0.0f, 0.5f, 0.0f},
        .up = {0.0f, 1.0f, 0.0f},
        .fovy = 60.0f,
        .projection = CAMERA_PERSPECTIVE,
    };
}

static void desired(const ChaseCam *cc, const Car *car, Vector3 *pos, Vector3 *tgt) {
    Vector3 fwd = CarForward(car);
    Vector3 camDir = { -fwd.x, 0.0f, -fwd.z };

    // Efecto de camara: mezclar hacia el vector velocidad segun slip
    float vAbs = sqrtf(car->velocity.x * car->velocity.x +
                       car->velocity.z * car->velocity.z);
    if (vAbs > 1.0f) {
        Vector3 velDir = { car->velocity.x / vAbs, 0.0f, car->velocity.z / vAbs };
        float slipDeg = fabsf(car->t_slipDeg);
        float blend = fminf(1.0f, slipDeg / 30.0f) * 0.55f;
        camDir.x = camDir.x * (1.0f - blend) + velDir.x * blend;
        camDir.z = camDir.z * (1.0f - blend) + velDir.z * blend;
        float len = sqrtf(camDir.x * camDir.x + camDir.z * camDir.z);
        if (len > 0.01f) { camDir.x /= len; camDir.z /= len; }
    }

    *pos = (Vector3){
        car->position.x + camDir.x * cc->dist,
        car->position.y + cc->height,
        car->position.z + camDir.z * cc->dist
    };
    *tgt = (Vector3){
        car->position.x + fwd.x * cc->lookAhead,
        car->position.y + 0.5f,
        car->position.z + fwd.z * cc->lookAhead
    };
}

void ChaseCamUpdate(ChaseCam *cc, const Car *car, float dt) {
    Vector3 dp, dtgt;
    desired(cc, car, &dp, &dtgt);
    float a = 1.0f - expf(-cc->smoothK * dt);

    cc->cam.position.x += (dp.x - cc->cam.position.x) * a;
    cc->cam.position.y += (dp.y - cc->cam.position.y) * a;
    cc->cam.position.z += (dp.z - cc->cam.position.z) * a;
    cc->cam.target.x   += (dtgt.x - cc->cam.target.x) * a;
    cc->cam.target.y   += (dtgt.y - cc->cam.target.y) * a;
    cc->cam.target.z   += (dtgt.z - cc->cam.target.z) * a;
}

void ChaseCamSnap(ChaseCam *cc, const Car *car) {
    desired(cc, car, &cc->cam.position, &cc->cam.target);
}
