#ifndef CAMERA_H
#define CAMERA_H

#include "raylib.h"
#include "car.h"

typedef struct {
    Camera3D cam;
    float    dist;
    float    height;
    float    lookAhead;
    float    smoothK;
    float    heading;
    /* pulido de game-feel (BRAVO): FOV dinamico, roll con G lateral,
     * sacudida de impacto y vibracion fuera de pista */
    float    fov;          /* FOV actual suavizado */
    float    roll;         /* roll actual suavizado (rad) */
    float    shake;        /* amplitud de sacudida pendiente (m) */
} ChaseCam;

void ChaseCamInit(ChaseCam *cc);
void ChaseCamUpdate(ChaseCam *cc, const Car *car, float dt);
void ChaseCamSnap(ChaseCam *cc, const Car *car);
/* sacudida de impacto: llamar al chocar (gancho para main.c/ALFA, p.ej.
 * despues de JaponWallHit con penetration > 0: ChaseCamKick(&cc, 0.35f)).
 * La amplitud decae exponencialmente sola */
void ChaseCamKick(ChaseCam *cc, float mag);

#endif
