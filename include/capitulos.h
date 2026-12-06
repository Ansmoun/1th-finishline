#ifndef CAPITULOS_H
#define CAPITULOS_H

#include <stdbool.h>

/*
 * H1/H6: sistema de capitulos. Lista data-driven en
 * assets/data/capitulos.txt; cada capitulo tiene disparadores
 * (record en pista, dinero, vueltas totales) y una escena de
 * dialogo de intro que se lanza una vez al completarse.
 * El progreso persiste en el save ("cap:<id>" = 1) y el contador
 * de vueltas totales en "stat:vueltas".
 */

#define CAPITULO_ID_MAX   48
#define CAPITULO_TIT_MAX  96
#define CAPITULO_SCENE_MAX 128
#define CAPITULO_KEY_MAX  64
#define CAPITULO_MAX      16

typedef struct {
    char id[CAPITULO_ID_MAX];
    char titulo[CAPITULO_TIT_MAX];
    char intro[CAPITULO_SCENE_MAX];
    char triggerTipo[16];   /* record | dinero | vueltas */
    char triggerClave[CAPITULO_KEY_MAX];
    int  triggerValor;
    int  orden;
} CapituloDef;

void CapitulosLoad(void);
int  CapitulosCount(void);
const CapituloDef *CapitulosGet(int i);

/* Solo tests: fuerza reparseo + reparacion en el proximo acceso. */
void CapitulosResetForTest(void);

/* Primer capitulo sin completar (por orden), o NULL si la campana acabo. */
const CapituloDef *CapitulosCurrent(void);
bool CapitulosIsDone(const char *id);
int  CapitulosDoneCount(void);

/* Stat narrativo persistente: vueltas totales completadas. */
int  CapitulosTotalLaps(void);

/* Evalua disparadores; si alguno completa capitulo devuelve su def
   (para lanzar la intro) y NULL si no hay novedad. Seguro llamarla
   cada frame o cada vuelta. */
const CapituloDef *CapitulosCheckTriggers(void);

/* Gancho: sumar una vuelta completada al stat persistente. */
void CapitulosNotifyLap(void);

#endif
