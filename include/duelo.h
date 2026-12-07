#ifndef DUELO_H
#define DUELO_H

#include <stdbool.h>

/* J2: veredicto del duelo separado de main.c para poder testearlo.
   spRival/spPlayer son las barras de presion del duelo (0 = rota). */
int  DuelRank(bool rivalActive, int rivalLaps, float rivalLast,
              float playerLast, float spRival, float spPlayer);
bool DuelBeatRival(int rivalLaps, float rivalLast, float playerLast,
                   float spRival, float spPlayer);

#endif
