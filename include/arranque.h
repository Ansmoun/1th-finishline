#include <stdbool.h>
#include <stddef.h>
#ifndef ARRANQUE_H
#define ARRANQUE_H

/* Hito 3: semaforo de largada y arranque perfecto segun revoluciones.
 * Arbol tipo drag race (3 ambar secuencial + verde), coche retenido en
 * parrilla mientras dura; en el VERDE se evalua la ventana de revoluciones
 * al pisar el acelerador:
 *   PERFECTA  - acelerador pisado con rpm en la ventana (55-82% del corte)
 *   QUEMADA   - acelerador pisado con rpm al corte (>=92%): rueda patinando
 *   NORMAL    - cualquier otra cosa
 * Referencia del genero (burnout/launch de NFS-U2/Initial D): la largada
 * se gana MODULANDO el acelerador contra el tacometro, no pisando a fondo
 * a ciegas. */

enum {
    ARRANQUE_OFF = 0,   /* inactivo (la carrera ya arranco o sin carrera) */
    ARRANQUE_AMBAR_1,
    ARRANQUE_AMBAR_2,
    ARRANQUE_AMBAR_3,
    ARRANQUE_GO,        /* verde: instante de evaluacion */
    ARRANQUE_DONE,
};

enum {
    ARRANQUE_V_NORMAL = 0,
    ARRANQUE_V_PERFECTA,
    ARRANQUE_V_QUEMADA,
};

#define ARRANQUE_RPM_LO   0.55f
#define ARRANQUE_RPM_HI   0.82f
#define ARRANQUE_RPM_CUT  0.92f

void  ArranqueReset(void);
void  ArranqueUpdate(float rpmNorm, float throttle, float dt);
int   ArranquePhase(void);    /* ARRANQUE_* */
int   ArranqueVerdict(void);  /* ARRANQUE_V_* (valido tras GO) */
bool  ArranqueHeld(void);     /* coche retenido en parrilla (fases 1-3) */
float ArranquePhaseTime(void);
/* Queja 2026-12-12 (contador de salida): segundos hasta el VERDE durante
 * las fases ambar (2.4 -> 0); 0 en GO/DONE/OFF. Verificado en arranque_test. */
float ArranqueTimeToGo(void);

#endif
