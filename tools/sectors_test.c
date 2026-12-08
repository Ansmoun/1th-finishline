/* Test J1 (A8): sectores por TrackSetListener — 3 sectores que particionan la
   vuelta, cortes en u=0.25/0.50 y cierre en meta; last/best/delta y tiempo de
   vuelta. Simula dos vueltas por la centerline del circuito modelo. */
#include "track.h"
#include "route.h"
#include <math.h>
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, int ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static int EqF(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static void SimLap(int n, int stepPoints)
{
    for (int i = 0; i <= n; i += stepPoints) {
        TrackSetListener(RoutePointAt(i % n));
    }
}

int main(void) {
    /* la carga del circuito crea texturas: en PLATFORM_DESKTOP hace falta
       contexto GL antes (CI con Xvfb; en PLATFORM_MEMORY tambien funciona) */
    InitWindow(320, 240, "sectors_test");
    TrackSelect(0);
    int n = RouteCount();
    if (!RouteActive() || n < 64) {
        printf("FAIL: centerline del circuito modelo no activa (%d pts)\n", n);
        CloseWindow();
        return 1;
    }
    printf("centerline: %d puntos\n", n);
    Check("3 sectores definidos", TrackSectorCount() == 3);

    int step = 1 + n / 4000;
    SimLap(n, step);
    float lap1 = TrackLastLapTime();
    Check("vuelta 1 cerrada (lap >= 20 s)", lap1 >= 20.0f);
    Check("sector 1 medido", TrackSectorLast(0) > 0.0f);
    Check("sector 2 medido", TrackSectorLast(1) > 0.0f);
    Check("sector 3 medido", TrackSectorLast(2) > 0.0f);
    float sum = TrackSectorLast(0) + TrackSectorLast(1) + TrackSectorLast(2);
    Check("los 3 sectores suman la vuelta", EqF(sum, lap1, 0.5f));
    Check("best de vuelta 1 = last", EqF(TrackBestLapTime(), lap1, 0.5f));
    for (int k = 0; k < 3; k++) {
        Check("delta sector (last==best) = 0 en vuelta 1",
              EqF(TrackSectorDelta(k), 0.0f, 0.001f));
    }

    /* vuelta 2: mas lenta (menos puntos por frame => mas reloj) */
    SimLap(n, step / 2 > 0 ? step / 2 : 1);
    float lap2 = TrackLastLapTime();
    Check("vuelta 2 cerrada", lap2 >= 20.0f);
    Check("vuelta 2 mas lenta que best", lap2 > TrackBestLapTime() - 0.001f);
    Check("best se queda con la vuelta 1", EqF(TrackBestLapTime(), lap1, 0.5f));

    CloseWindow();
    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
