/* Hito 3: maquina de estados del semaforo de largada (ver arranque.h).
 * Tiempos por fase: 0.8 s por ambar (2.4 s de cuenta atras) + verde. */
#include "arranque.h"

#define ARRANQUE_AMBAR_T 0.80f

static int   s_phase = ARRANQUE_OFF;
static float s_t = 0.0f;
static int   s_verdict = ARRANQUE_V_NORMAL;
static float s_verdictT = 0.0f;

void ArranqueReset(void)
{
    s_phase = ARRANQUE_AMBAR_1;
    s_t = 0.0f;
    s_verdict = ARRANQUE_V_NORMAL;
    s_verdictT = 0.0f;
}

void ArranqueUpdate(float rpmNorm, float throttle, float dt)
{
    if (s_phase == ARRANQUE_OFF) return;
    s_t += dt;
    if (s_phase >= ARRANQUE_AMBAR_1 && s_phase <= ARRANQUE_AMBAR_3) {
        if (s_t >= ARRANQUE_AMBAR_T) {
            s_t = 0.0f;
            s_phase++;
            if (s_phase == ARRANQUE_GO) {
                /* VERDE: evaluar la ventana de revoluciones AHORA */
                if (throttle > 0.5f) {
                    if (rpmNorm >= ARRANQUE_RPM_LO && rpmNorm <= ARRANQUE_RPM_HI)
                        s_verdict = ARRANQUE_V_PERFECTA;
                    else if (rpmNorm >= ARRANQUE_RPM_CUT)
                        s_verdict = ARRANQUE_V_QUEMADA;
                    else
                        s_verdict = ARRANQUE_V_NORMAL;
                } else {
                    s_verdict = ARRANQUE_V_NORMAL;
                }
            }
        }
    } else if (s_phase == ARRANQUE_GO) {
        s_verdictT += dt;
        if (s_verdictT > 2.5f) s_phase = ARRANQUE_DONE;
    } else if (s_phase == ARRANQUE_DONE) {
        s_phase = ARRANQUE_OFF;
        s_t = 0.0f;
    }
}

int   ArranquePhase(void)    { return s_phase; }
int   ArranqueVerdict(void)  { return s_verdict; }
bool  ArranqueHeld(void)
{
    return s_phase >= ARRANQUE_AMBAR_1 && s_phase <= ARRANQUE_AMBAR_3;
}
float ArranquePhaseTime(void) { return s_t; }

float ArranqueTimeToGo(void)
{
    if (s_phase < ARRANQUE_AMBAR_1 || s_phase > ARRANQUE_AMBAR_3)
        return 0.0f;
    int restantes = ARRANQUE_AMBAR_3 - s_phase + 1;
    return (float)restantes * ARRANQUE_AMBAR_T - s_t;
}
