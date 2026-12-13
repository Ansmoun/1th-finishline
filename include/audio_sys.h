#ifndef AUDIO_SYS_H
#define AUDIO_SYS_H

#include <stdbool.h>
#include "raylib.h"

typedef struct Car Car;

bool AudioSysInit(void);
void AudioSysUpdate(const Car *car, int curSlot, float dt);
void AudioSysShutdown(void);
/* U11: volumenes separados por bus (0..1): master (raylib), motor, sfx. */
void AudioSysSetVolumes(float master, float engine, float sfx);

/* A5: sonidos de UI procedurales por el bus sfx. */
void AudioSysUiNavigate(void);
void AudioSysUiConfirm(void);
void AudioSysUiBack(void);
void AudioSysUiCash(void);
void AudioSysUi(int kind);   /* 1 navegar, 2 confirmar, 3 atras, 4 cobrar */

/* A2: golpe contra muro/obstaculo, fuerza 0..1. */
void AudioSysCrash(float strength);
/* A1/A5: arpegio ascendente al aparecer el panel de resultados. */
void AudioSysResultsJingle(void);

/* Duelo: motor del rival audible por distancia (posicion y velocidad). */
void AudioSysSetRival(const Vector3 *rivalPos, float speed, bool active);

/* Orden 2026-12-13 (punto 4): ganchos de test de los sintetizadores
 * (headless, sin dispositivo de audio). Rellenan frames mono 16-bit.
 * Engine: carga 0..1 (mas armonicos y rugido) y freno motor (sordo con
 * sputter). Noise: skid/rumble/whoosh 0..1 (rumble lleva crepitacion de
 * grava). Nota interface ALFA: solo lectura para BRAVO. */
void AudioSysTestEngine(float rpm, float vol, float load, bool engBrake,
                        short *dst, int frames);
void AudioSysTestNoise(float skid, float rumble, float whoosh,
                       short *dst, int frames);

#endif
