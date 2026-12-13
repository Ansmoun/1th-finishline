/* Hito 10: cinematicas ligeras data-driven. Keyframes de camara
 * (tiempo, offset de posicion, offset de objetivo, fov) desde datos
 * (assets/data/cine_<id>.txt); los offsets se rotan por el yaw del
 * coche en la salida, asi la misma cinematica sirve en cualquier
 * pista. Interpolacion smoothstep entre keyframes. Skip con cualquier
 * accion. */
#ifndef CINE_H
#define CINE_H

#include "raylib.h"
#include <stdbool.h>

#define CINE_ID_MAX 32

typedef struct {
    float t;
    Vector3 pos;    /* offset desde el coche (rotado por yaw) */
    Vector3 target; /* offset desde el coche (rotado por yaw) */
    float fov;
} CineKey;

/* Carga los datos de una cinematica (assets/data/cine_<id>.txt).
 * Devuelve false si el archivo no existe o no tiene keyframes. */
bool CineLoad(const char *id);
/* Arranca la reproduccion anclada al coche (posicion + yaw de salida). */
void CinePlay(const char *id, Vector3 carPos, float carYaw);
/* Avanza el reloj; false cuando termina. */
bool CineUpdate(float dt);
/* Skip: corta la reproduccion (idempotente). */
void CineSkip(void);
bool CineActive(void);
const char *CineCurrentId(void);
/* Pose actual de camara (posicion/target/fov en el mundo). */
Camera3D CinePose(void);
/* Duracion total, numero de keyframes y reloj actual (sondas/test). */
float CineDuration(void);
float CineClock(void);
int   CineKeyCount(void);
/* Indice del keyframe cruzado en el ultimo CineUpdate (-1 si ninguno). */
int   CineLastKeyIdx(void);
/* T5 (2026-12-13): micro-vibracion "toma en mano" del cine actual.
 * Header opcional en el .txt: "#shake <amplitud_m> <frecuencia_hz>".
 * Devuelve la amplitud configurada (0 si no hay shake). */
float CineShakeAmp(void);
/* T5: elige un id de cinematica de SALIDA al azar entre las disponibles
 * (assets/data/cine_salida_*.txt); fallback "intro" si no hay ninguna. */
const char *CineSalidaPick(void);

#endif
