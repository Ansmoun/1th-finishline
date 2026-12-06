#ifndef RIVAL_H
#define RIVAL_H

#include <stdbool.h>

/* P6: rivales con identidad (coche + retrato + nombre + frases de
   reto/victoria/derrota). Data-driven desde assets/data/rivales.txt.
   BRAVO consume esta API para sus rivales de carrera (C2/C4); ALFA la
   presenta en resultados y dialogos. */

#define RIVAL_MAX 16
#define RIVAL_STR 128

typedef struct {
    char id[32];
    char nombre[48];
    char coche[96];
    char retrato[96];
    char pista[48];
    char reto[RIVAL_STR];
    char victoria[RIVAL_STR];
    char derrota[RIVAL_STR];
    float ritmo;   /* multiplicador de velocidad del rival en pista (1.0 = base) */
} RivalDef;

bool RivalLoad(const char *path);
int RivalCount(void);
const RivalDef *RivalGet(int idx);
const RivalDef *RivalById(const char *id);
/* Rival asignado a una pista por nombre ("" o NULL = sin asignar).
   Devuelve el primero con "pista" vacia si no hay match (coringa). */
const RivalDef *RivalForTrack(const char *trackName);

#endif /* RIVAL_H */
