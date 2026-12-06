#ifndef RIVAL_CAR_H
#define RIVAL_CAR_H

#include "raylib.h"
#include "rival.h"
#include <stdbool.h>

/* Duelo en pista (criterio 1 de PLAN-PRODUCTO §1: correr contra rivales).
   Coche rival con IA que sigue la centerline de la pista (TrackSamplePoint),
   colocado detras del jugador en la salida. Modulo de ALFA: solo consume
   APIs publicas de track.h/model.h (archivos de BRAVO, sin tocarlos). */

typedef struct {
    char    nombre[48];
    Vector3 pos;
    float   yaw;
    float   speed;      /* m/s */
    float   u;          /* progreso por la centerline, 0..1 */
    float   lapTime;    /* vuelta en curso */
    float   lastLap;
    int     laps;
    bool    active;
    bool    braking;    /* C2: luces de freno (IA legible) */
} RivalCarState;

/* Activa el duelo con el rival de la pista (NULL lo desactiva).
   Carga el modelo del rivales.txt (cache por ruta). */
bool RivalCarStart(const RivalDef *rv);
/* Coloca al rival detras del jugador en la salida y reinicia cronometros. */
void RivalCarReset(void);
/* IA: sigue la centerline. playerPos sirve para gap/duelo en el HUD. */
void RivalCarUpdate(const Vector3 *playerPos, float dt);
void RivalCarDraw(void);
void RivalCarUnload(void);

bool                 RivalCarActive(void);
const RivalCarState *RivalCarGet(void);

#endif /* RIVAL_CAR_H */
