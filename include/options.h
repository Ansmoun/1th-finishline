#ifndef OPTIONS_H
#define OPTIONS_H

#include "common.h"

void UpdateOptionsMenu(GameState *state);
void DrawOptionsMenu(void);
void OptionsApplyPersisted(void);
/* U11: FOV de camara (grados) y correccion de brillo (-2..+2). */
int  OptionsGetFov(void);
int  OptionsGetBrillo(void);
/* A1: volumen del bus de musica (0..1). */
float OptionsGetMusicVolume(void);

#endif
