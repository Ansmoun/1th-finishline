#ifndef OPTIONS_H
#define OPTIONS_H

#include "common.h"

void UpdateOptionsMenu(GameState *state);
void DrawOptionsMenu(void);
/* Gancho de test/QA: fuerza nivel (0 raiz, 1 subpantalla) y categoria
 * activa (0..4). Inerte en juego normal: solo deja capturar el estado. */
void OptionsMenuForce(int level, int section);
/* A donde vuelve ESC/ATRAS de opciones (menu principal por defecto;
   el menu de pausa la abre con retorno a pausa). */
void OptionsSetReturnState(GameState st);
void OptionsApplyPersisted(void);
/* U11: FOV de camara (grados) y correccion de brillo (-2..+2). */
int  OptionsGetFov(void);
int  OptionsGetBrillo(void);
/* A1: volumen del bus de musica (0..1). */
float OptionsGetMusicVolume(void);
/* A1(b): pieza musical elegida. 0 original, 1..3 Bach, 4 rotacion por
   carrera (cada carrera suena la siguiente pieza de la lista). Menu y
   carrera llevan piezas independientes. */
#define OPTIONS_MUSIC_N 5
int  OptionsGetMusicMenu(void);
int  OptionsGetMusicRace(void);
const char *OptionsMusicPieceName(int idx);   /* T2: pieza sonando (aviso HUD) */
/* A6: personajes 3D simultaneos en carrera (0..3, default 2). */
int  OptionsGetVrmSim(void);
/* D3: estilo de cluster de carrera (0 LFA digital, 1 analogico clasico). */
int  OptionsGetClusterStyle(void);
/* G-B: intensidad del bamboleo del HUD (0.0 = fijo, 1.0 = default sutil). */
float OptionsGetHudBob(void);

/* Hito 13: matriz opcion->seccion (tests y documentacion). */
int  OptionsSectionCount(void);
int  OptionsSectionFirst(int sec);
const char *OptionsSectionName(int sec);
int  OptionsSectionOf(int line);
int  OptionsLineCount(void);

#endif
