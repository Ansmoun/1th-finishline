#ifndef CAMERA_H
#define CAMERA_H

#include "raylib.h"
#include "car.h"

/* Hito 2: presets de camara ciclables con una tecla, persistidos por
 * partida; editor de la perseguida (altura, distancia/lateral, picada)
 * con preview en vivo y valores persistidos en save. */
typedef enum {
    CAM_PRESET_CHASE = 0,   /* perseguida (la de siempre) */
    CAM_PRESET_HOOD,        /* capo */
    CAM_PRESET_BUMPER,      /* parachoques */
    CAM_PRESET_FAR,         /* arcada lejana */
    CAM_PRESET_CINEMA,      /* cinematica (baja y suelta) */
    CAM_PRESET_N
} CamPreset;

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
    /* Hito 2 */
    int      preset;       /* CamPreset actual */
    float    pitch;        /* picada del morro de la vista (rad, + = abajo) */
    float    lat;          /* desplazamiento lateral de la camara (m) */
    float    editDist;     /* distancia editada sobre el preset (m, 0=base) */
    float    editHeight;   /* altura editada (m) */
    float    fovUser;      /* FOV base elegido en OPCIONES (base del dinamico) */
} ChaseCam;

void ChaseCamInit(ChaseCam *cc);
void ChaseCamUpdate(ChaseCam *cc, const Car *car, float dt);
void ChaseCamSnap(ChaseCam *cc, const Car *car);
/* FOV base del usuario (OPCIONES): el dinamico le suma velocidad/nitro.
 * Sin esto el fovy fijo pisaba el FOV dinamico cada frame. */
void ChaseCamSetFovBase(ChaseCam *cc, float fovUser);
/* sacudida de impacto: llamar al chocar (gancho para main.c/ALFA, p.ej.
 * despues de JaponWallHit con penetration > 0: ChaseCamKick(&cc, 0.35f)).
 * La amplitud decae exponencialmente sola */
void ChaseCamKick(ChaseCam *cc, float mag);

/* Hito 2: ciclo de presets (persistente) y editor de la perseguida
 * (altura/diametro/lateral/picada, persistente). ChaseCamEdit procesa
 * las teclas de edicion (mantener B): devuelve 1 si cambio algo. */
void ChaseCamCycle(ChaseCam *cc);
bool ChaseCamEdit(ChaseCam *cc, float dt);
const char *ChaseCamPresetName(int preset);

#endif
