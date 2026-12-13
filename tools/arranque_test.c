/* Hito 3: semaforo de largada y arranque por revoluciones.
 * - fases: 3 ambar de 0.8 s -> GO -> DONE -> OFF (sonda de fase)
 * - el coche esta RETENIDO solo durante los ambar (ArranqueHeld)
 * - el veredicto sale de la ventana de revoluciones al caer el verde:
 *   rpm 55-82% + acelerador = PERFECTA; >= 92% = QUEMADA; sin gas = NORMAL
 * - fisica: PERFECTA aplica boost (launchBoostT), QUEMADA patinada
 *   (wheelspinT): el coche con boost sale mas rapido que el normal y el
 *   quemado peor (A/B de velocidad a 1.5 s). */
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "../include/arranque.h"
#include "../include/car.h"

extern void SaveResetForTest(void);

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static void Avanza(float dt, float rpmNorm, float th)
{
    /* la maquina avanza una fase por llamada: integrar en pasos de 10 ms */
    for (float t = 0.0f; t < dt; t += 0.01f)
        ArranqueUpdate(rpmNorm, th, 0.01f);
}

static void AvanzaHastaVerde(float rpmNorm, float th)
{
    /* avanza en pasos de 10 ms hasta que cae el verde (max 4 s) */
    for (int i = 0; i < 400 && ArranquePhase() < ARRANQUE_GO; i++)
        ArranqueUpdate(rpmNorm, th, 0.01f);
}

int main(void)
{
    char buf[128];
    SaveResetForTest();

    /* fases y retencion */
    ArranqueReset();
    Check("H3: al armar, fase AMBAR_1 y coche retenido",
          ArranquePhase() == ARRANQUE_AMBAR_1 && ArranqueHeld(), "");
    Avanza(0.79f, 0.0f, 0.0f);
    Check("H3: 0.79 s sigue en AMBAR_1 (fase 0.8 s)",
          ArranquePhase() == ARRANQUE_AMBAR_1, "");
    Avanza(0.02f, 0.0f, 0.0f);
    Check("H3: a 0.81 s pasa a AMBAR_2", ArranquePhase() == ARRANQUE_AMBAR_2, "");
    Avanza(1.60f, 0.0f, 0.0f);
    Check("H3: a 2.41 s cae el VERDE (GO) y se suelta el coche",
          ArranquePhase() == ARRANQUE_GO && !ArranqueHeld(), "");
    Avanza(2.60f, 0.0f, 0.0f);
    Check("H3: tras 2.5 s el veredicto se apaga (DONE->OFF)",
          ArranquePhase() == ARRANQUE_OFF, "");

    /* veredictos por ventana de revs (gas pisado al caer el verde) */
    ArranqueReset();
    AvanzaHastaVerde(0.68f, 1.0f);
    Check("H3: rpm 68% + gas = LARGADA PERFECTA",
          ArranquePhase() == ARRANQUE_GO && ArranqueVerdict() == ARRANQUE_V_PERFECTA,
          "");

    ArranqueReset();
    AvanzaHastaVerde(0.95f, 1.0f);
    Check("H3: rpm 95% + gas = QUEMADA (al corte)",
          ArranqueVerdict() == ARRANQUE_V_QUEMADA, "");

    ArranqueReset();
    AvanzaHastaVerde(0.68f, 0.0f);
    Check("H3: sin gas al verde = NORMAL",
          ArranqueVerdict() == ARRANQUE_V_NORMAL, "");

    ArranqueReset();
    AvanzaHastaVerde(0.30f, 1.0f);
    Check("H3: rpm 30% + gas = NORMAL (bajo la ventana)",
          ArranqueVerdict() == ARRANQUE_V_NORMAL, "");

    /* fisica: boost vs quemada vs normal (A/B de velocidad a 1.5 s) */
    float vNorm = 0.0f, vPerfect = 0.0f, vBurn = 0.0f;
    for (int k = 0; k < 3; k++) {
        Car c;
        CarInit(&c);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        int verdict = (k == 0) ? ARRANQUE_V_NORMAL
                    : (k == 1) ? ARRANQUE_V_PERFECTA : ARRANQUE_V_QUEMADA;
        CarApplyLaunch(&c, verdict);
        for (float t = 0.0f; t < 1.5f; t += 0.01f) {
            CarTestSetInputs(&c, 0.0f, 1.0f, 0.0f, 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        }
        float v = sqrtf(c.velocity.x * c.velocity.x + c.velocity.z * c.velocity.z);
        if (k == 0) vNorm = v;
        else if (k == 1) vPerfect = v;
        else vBurn = v;
    }
    snprintf(buf, sizeof(buf), "normal=%.1f perfecta=%.1f quemada=%.1f m/s",
             vNorm, vPerfect, vBurn);
    Check("H3: A/B largada — perfecta > normal > quemada",
          vPerfect > vNorm + 0.5f && vBurn < vNorm - 0.5f, buf);

    /* ---- contador de salida (queja 2026-12-12, G-A) ---- */
    ArranqueReset();
    Check("G-A: TimeToGo al reset = 2.4 s", fabsf(ArranqueTimeToGo() - 2.4f) < 1e-4f, "");
    ArranqueUpdate(0.0f, 0.0f, 0.50f);
    snprintf(buf, sizeof(buf), "togo tras 0.5 s = %.3f (esp 1.9)",
             (double)ArranqueTimeToGo());
    Check("G-A: TimeToGo decrece lineal (0.5 s -> 1.9 s)",
          fabsf(ArranqueTimeToGo() - 1.9f) < 1e-4f, buf);
    ArranqueUpdate(0.0f, 0.0f, 0.30f);
    float t13 = ArranqueTimeToGo();
    ArranqueUpdate(0.0f, 0.0f, 0.10f);
    Check("G-A: TimeToGo monotonamente decreciente", ArranqueTimeToGo() < t13, "");
    /* consume los ambar restantes: cruza a GO exactamente en 0 */
    for (int i = 0; i < 260; i++) ArranqueUpdate(0.6f, 1.0f, 0.01f);
    Check("G-A: TimeToGo = 0 en el verde",
          ArranquePhase() == ARRANQUE_GO && ArranqueTimeToGo() == 0.0f, "");
    ArranqueUpdate(0.6f, 1.0f, 0.01f);
    Check("G-A: TimeToGo sigue 0 tras el verde", ArranqueTimeToGo() == 0.0f, "");
    ArranqueReset();

    printf("%s\n", g_fails == 0 ? "ARRANQUE_TEST OK" : "ARRANQUE_TEST FAIL");
    return g_fails;
}
