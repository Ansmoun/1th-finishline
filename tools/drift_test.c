/* Test #29 (A7): la cadena de derrape encadena tramos cortos, aplica el
   multiplicador x1..x3 al ritmo de puntos, se corta tras >1 s sin derrapar
   y se reinicia con la vuelta. */
#include "economy.h"
#include "save.h"
#include <math.h>
#include <stdio.h>

extern void SaveResetForTest(void);

static int g_fails = 0;

static void Check(const char *name, int ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static int EqF(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

int main(void) {
    remove("build/save.ini");
    remove("build/save.1.ini");
    remove("build/save.2.ini");
    remove("build/save.meta");
    SaveResetForTest();
    SaveInit();
    Economy_ResetLap();

    /* Sin derrapar: multiplicador base 1 y sin cadena. */
    Economy_DriftTick(false, 2.0f, 0.0f);
    Check("sin derrapar: mult 1.0", EqF(Economy_DriftMult(), 1.0f, 0.001f));
    Check("sin derrapar: 0 tramos", Economy_DriftChainSegs() == 0);

    /* Primer tramo: arranca cadena, mult crece con el tiempo. */
    Economy_DriftTick(true, 1.0f, 100.0f);
    Check("tramo 1 contado", Economy_DriftChainSegs() == 1);
    Check("mult tras 1 s < 1.5", Economy_DriftMult() < 1.5f &&
                                Economy_DriftMult() > 1.0f);
    float pend1 = Economy_DriftPending();
    Check("pending gana puntos con mult", pend1 > 99.0f && pend1 < 150.0f);

    /* Siguen derrapando: misma cadena, mult sigue creciendo. */
    for (int i = 0; i < 60; i++) Economy_DriftTick(true, 0.1f, 10.0f);
    Check("misma cadena (1 tramo)", Economy_DriftChainSegs() == 1);
    Check("mult llega a x3 (techo)", EqF(Economy_DriftMult(), 3.0f, 0.001f));

    /* Pausa corta (0.5 s): sigue encadenado. */
    Economy_DriftTick(false, 0.5f, 0.0f);
    int segs = Economy_DriftChainSegs();
    Economy_DriftTick(true, 0.2f, 10.0f);
    Check("pausa 0.5 s no corta la cadena", Economy_DriftChainSegs() == segs);

    /* Pausa larga (1.2 s): cadena cortada. */
    Economy_DriftTick(false, 1.2f, 0.0f);
    Check("pausa >1 s corta: mult vuelve a 1",
          EqF(Economy_DriftMult(), 1.0f, 0.001f));
    Check("cadena cortada: 0 tramos visibles", Economy_DriftChainSegs() == 0);

    /* Nuevo tramo: cadena 2. */
    Economy_DriftTick(true, 0.1f, 10.0f);
    Check("nuevo tramo: cadena 2", Economy_DriftChainSegs() == 2);

    /* Banco: creditos pendientes a $2/pt. */
    Check("banco coherente con pending",
          Economy_DriftBanked() == (int)(Economy_DriftPending() * 2.0f));

    /* Borde: pausa de EXACTAMENTE 1.0 s no corta (el corte es gap > 1.0). */
    segs = Economy_DriftChainSegs();
    Economy_DriftTick(false, 1.0f, 0.0f);
    Economy_DriftTick(true, 0.1f, 10.0f);
    Check("pausa exactamente 1.0 s encadena", Economy_DriftChainSegs() == segs);

    /* Borde: basePoints <= 0 no gana puntos, pero si alarga la cadena. */
    float pend0 = Economy_DriftPending();
    float mult0 = Economy_DriftMult();
    Economy_DriftTick(true, 0.5f, 0.0f);
    Check("basePoints 0: pending sin cambio",
          EqF(Economy_DriftPending(), pend0, 0.001f));
    Check("basePoints 0: la cadena si crece", Economy_DriftMult() > mult0);

    /* Borde: el techo de pending (5000 pts = $10,000) no se salta. */
    Economy_DriftTick(true, 0.1f, 1.0e6f);
    Check("cap de pending: 5000 pts", EqF(Economy_DriftPending(), 5000.0f, 0.001f));
    Check("cap de banco: $10,000", Economy_DriftBanked() == 10000);
    Economy_DriftTick(true, 0.1f, 1.0e6f);
    Check("cap se mantiene", EqF(Economy_DriftPending(), 5000.0f, 0.001f));

    /* La vuelta liquida y resetea la cadena. */
    Economy_ResetLap();
    Check("reset de vuelta: pending 0", (int)Economy_DriftPending() == 0);
    Check("reset de vuelta: sin cadena", Economy_DriftChainSegs() == 0 &&
                                         EqF(Economy_DriftMult(), 1.0f, 0.001f));

    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
