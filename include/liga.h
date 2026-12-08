#ifndef LIGA_H
#define LIGA_H

#include <stdbool.h>

/* J6: liga nocturna - orden de rivales (de assets/data/rivales.txt, los
   que tienen pista asignada) con victoria persistida por pista
   ("liga:<pista>" en el save). La alimenta el duelo real. */

typedef struct {
    char nombre[48];
    char pista[48];
    bool done;
} LigaEntry;

void LigaLoad(void);
int  LigaCount(void);
/* Solo tests: fuerza relectura de victorias desde el save. */
void LigaResetForTest(void);
int  LigaDoneCount(void);
const LigaEntry *LigaGet(int i);
/* Registra el veredicto del duelo real en la pista (victoria = vencido). */
void LigaNotifyWin(const char *trackName, bool won);

#endif
