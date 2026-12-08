/* Test J2: veredicto del duelo (DuelRank / DuelBeatRival), extraido de
   main.c para poder testearlo. spRival/spPlayer son las barras de
   presion del duelo: 0 = rota; SP del rival roto manda sobre la vuelta,
   SP del jugador roto pierde siempre. */
#include "duelo.h"
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void) {
    /* DuelRank */
    Check("sin rival: puesto 1", DuelRank(false, 3, 70.0f, 80.0f, 50.0f, 50.0f) == 1);
    Check("rival sin vueltas: puesto 1", DuelRank(true, 0, 0.0f, 90.0f, 50.0f, 50.0f) == 1);
    Check("vuelta mas rapida: puesto 1", DuelRank(true, 3, 80.0f, 79.0f, 50.0f, 50.0f) == 1);
    Check("empate de vuelta: puesto 1", DuelRank(true, 3, 80.0f, 80.0f, 50.0f, 50.0f) == 1);
    Check("vuelta mas lenta: puesto 2", DuelRank(true, 3, 80.0f, 81.0f, 50.0f, 50.0f) == 2);
    Check("SP del rival roto perdona la vuelta lenta",
          DuelRank(true, 3, 80.0f, 81.0f, 0.0f, 50.0f) == 1);
    Check("SP del jugador roto: puesto 2 aun ganando la vuelta",
          DuelRank(true, 3, 80.0f, 79.0f, 50.0f, 0.0f) == 2);
    Check("SP del jugador roto manda sobre el SP rival roto",
          DuelRank(true, 3, 80.0f, 81.0f, 0.0f, 0.0f) == 2);

    /* DuelBeatRival */
    Check("rival sin vueltas: victoria", DuelBeatRival(0, 0.0f, 90.0f, 50.0f, 50.0f));
    Check("empate: victoria", DuelBeatRival(3, 80.0f, 80.0f, 50.0f, 50.0f));
    Check("vuelta mas rapida: victoria", DuelBeatRival(3, 80.0f, 79.0f, 50.0f, 50.0f));
    Check("vuelta mas lenta: derrota", !DuelBeatRival(3, 80.0f, 81.0f, 50.0f, 50.0f));
    Check("SP rival roto: victoria aunque la vuelta sea lenta",
          DuelBeatRival(3, 80.0f, 81.0f, 0.0f, 50.0f));
    Check("SP jugador roto: derrota aunque la vuelta sea rapida",
          !DuelBeatRival(3, 80.0f, 79.0f, 50.0f, 0.0f));

    printf("duelo_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
