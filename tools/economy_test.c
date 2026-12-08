#include "economy.h"
#include "save.h"
#include <stdio.h>
#include <string.h>

extern void SaveResetForTest(void);

static int g_fails = 0;

static void Check(const char *name, int got, int want)
{
    bool ok = got == want;
    printf("%s: %s (got %d, want %d)\n", ok ? "OK  " : "FAIL", name, got, want);
    if (!ok) g_fails++;
}

int main(void)
{
    remove("build/save.ini");
    remove("build/save.1.ini");
    remove("build/save.2.ini");
    remove("build/save.meta");
    remove("build/cars_verdicts.txt");
    SaveResetForTest();
    SaveInit();

    Check("dinero inicial 0", SaveGetMoney(), 0);

    Economy_Add(-100);
    Check("Add negativo no hace nada", SaveGetMoney(), 0);

    Economy_Add(250);
    Check("Add positivo", SaveGetMoney(), 250);

    Check("payout 1o", Economy_PayoutForPosition(1), 500);
    Check("payout 8o", Economy_PayoutForPosition(8), 40);
    Check("payout clamp bajo", Economy_PayoutForPosition(0), 500);
    Check("payout clamp alto", Economy_PayoutForPosition(99), 40);

    Economy_ResetLap();
    Check("drift pendiente 0 tras reset", (int)Economy_DriftPending(), 0);
    Economy_AddDrift(10.0f);
    Economy_AddDrift(-3.0f);
    Check("drift acumula y rechaza negativos", (int)Economy_DriftPending(), 10);

    Economy_NoteWallHit();
    Economy_OnLapComplete(64.5f, 1);
    /* A5: el drift NO paga fuera del modo drift (los 10 pts se pierden
       como dinero y quedan solo en puntuacion). base 100 + p1 500. */
    Check("vuelta sucia: base+p1 sin pago drift", SaveGetMoney(), 850);
    Check("drift se liquida al completar", (int)Economy_DriftPending(), 0);

    Economy_AddDrift(5.0f);
    Economy_OnLapComplete(58.0f, 3);
    Check("vuelta limpia: base+p3+bonus sin pago drift", SaveGetMoney(), 1200);

    Economy_ResetLap();
    Economy_OnLapComplete(70.0f, 1);
    Check("vuelta limpia sin drift", SaveGetMoney(), 1850);

    /* A5: solo con el evento drift armado el drift convierte en dinero
       ($2/pt como siempre). 100+500+50+10*2 = 670. */
    Economy_SetDriftPaysMoney(true);
    Economy_ResetLap();
    Economy_AddDrift(10.0f);
    Economy_OnLapComplete(60.0f, 1);
    Check("modo drift: base+p1+bonus+drift paga", SaveGetMoney(), 2520);
    Economy_SetDriftPaysMoney(false);

    /* H4: techo duro de puntos de drift por vuelta (5000) - a $2/pt son
       $10.000 en una vuelta: el agujero documentado en PROPUESTA-H4-ECONOMIA */
    Economy_AddDrift(99999.0f);
    Check("drift con techo duro de 5000 pts", (int)Economy_DriftPending(), 5000);

    remove("build/save.ini");
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
