#ifndef SFX_GAME_H
#define SFX_GAME_H

#include <stdbool.h>
#include "raylib.h"

typedef struct Car Car;

/* A5: SFX de juego procedurales (derrape, viento, choques, lluvia) con su
   propio generador de WAVs (tools/gen_sfx.py) y su propio reproductor,
   SIN tocar el bus aprobado audio_sys.c. */
bool SfxGameInit(void);
void SfxGameShutdown(void);
/* Volumen propio de esta capa (0..1), desde OPCIONES "vol_ambiente". */
void SfxGameSetVolume(float v);
/* Tick por frame en carrera: mezcla derrape/viento/lluvia segun estado. */
void SfxGameUpdate(const Car *car, float dt);
/* Evento discreto de choque, fuerza 0..1 (variante aleatoria). */
void SfxGameCrash(float strength);
/* Hito 7b: choque con paneo (-1 izq, 0 centro, +1 der) segun el lado
   del impacto; fuerza 0..1. */
void SfxGameCrashPan(float strength, float pan);

#endif
