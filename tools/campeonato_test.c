/* Hito 9: campeonato por puntos — logica pura + persistencia.
 * usage: campeonato_test
 */
#include "raylib.h"
#include "campeonato.h"
#include "liga.h"
#include "save.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    InitWindow(320, 200, "campeonato_test");

    /* fechas = pistas con rival del catalogo (>= 3 exigidas por la orden) */
    int nf = ChampFechaCount();
    char buf[64];
    snprintf(buf, sizeof(buf), "%d fechas", nf);
    Check(">= 3 fechas", nf >= 3, buf);

    /* tabla de puntos por puesto */
    Check("tabla 10/6/4/2",
          ChampPointsForPos(1) == 10 && ChampPointsForPos(2) == 6
          && ChampPointsForPos(3) == 4 && ChampPointsForPos(5) == 2,
          "1o=10 2o=6 3o=4 5o=2");

    /* ciclo: puntuar las 3 fechas, total y persistencia */
    ChampResetForTest();
    const LigaEntry *e0 = LigaGet(0);
    const LigaEntry *e1 = LigaGet(1);
    const LigaEntry *e2 = LigaGet(2);
    bool r0 = ChampNotifyDuel(e0->pista, 1);
    bool r1 = ChampNotifyDuel(e1->pista, 2);
    bool dup = ChampNotifyDuel(e0->pista, 1);
    int totalMid = ChampTotal();
    bool r2 = ChampNotifyDuel(e2->pista, 3);
    snprintf(buf, sizeof(buf), "r0=%d r1=%d dup=%d total=%d",
             r0, r1, dup, totalMid);
    Check("puntuacion por duelo", r0 && r1 && !dup && totalMid == 16, buf);
    Check("todas las fechas hechas", ChampFinished()
          && ChampDoneCount() == nf, "done == fechas");
    Check("mensaje de fecha", ChampMsg() != NULL
          && strstr(ChampMsg(), "total") != NULL, ChampMsg() ? ChampMsg() : "-");

    /* premio final una sola vez */
    int prize = ChampMaybePrize();
    int prize2 = ChampMaybePrize();
    snprintf(buf, sizeof(buf), "premio %d (2a vez %d)", prize, prize2);
    Check("premio final", prize == 3000 + 40 * ChampTotal() && prize2 == 0, buf);

    /* persistencia: recargar el save conserva la clasificacion */
    SavePersist();
    LigaResetForTest();
    /* fuerza relectura: ChampLoad se cachea por s_loaded, simulamos
       reinicio recargando el save y re-leyendo via ChampFechaPoints */
    SaveInit();
    int p0 = ChampFechaPoints(0);
    int p1 = ChampFechaPoints(1);
    int p2 = ChampFechaPoints(2);
    snprintf(buf, sizeof(buf), "tras recargar: %d+%d+%d = %d",
             p0, p1, p2, p0 + p1 + p2);
    Check("persistencia en save", p0 == 10 && p1 == 6 && p2 == 4
          && p0 + p1 + p2 == ChampTotal(), buf);

    ChampResetForTest();
    printf("%s\n", g_fails == 0 ? "CAMPEONATO TODO OK" : "CAMPEONATO FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}
