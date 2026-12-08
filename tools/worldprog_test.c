/* Test de soporte de vueltas en el Mundo (prototipo): WorldProgressAt
   debe ser ~monotonico sobre la ruta cerrada y cilcular. */
#include "world.h"
#include "track.h"
#include <stdio.h>
#include <math.h>

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    TrackSelect(2);      /* Mundo (prototipo) */
    TrackBuild();
    int n = WorldRouteCount();
    Check("la ruta del Mundo tiene puntos", n > 100);
    if (n < 100) return 1;

    /* progreso en una muestra de puntos de la propia ruta */
    int bad = 0, tested = 0;
    float prev = -1.0f;
    int wraps = 0;
    for (int k = 0; k < n; k += n / 64) {
        Vector3 p = WorldRoutePoint(k);
        float d = 0.0f;
        float u = WorldProgressAt(p.x, p.z, &d);
        if (d > 30.0f) bad++;
        if (prev >= 0.0f) {
            float du = u - prev;
            if (du < -0.5f) wraps++;        /* vuelta completa = 1 wrap */
            else if (du < -0.02f || du > 0.5f) bad++;
        }
        prev = u;
        tested++;
    }
    {   /* cierre: el punto 0 de nuevo debe hacer wrap (~-0.98) */
        Vector3 p = WorldRoutePoint(0);
        float d = 0.0f;
        float u = WorldProgressAt(p.x, p.z, &d);
        float du = u - prev;
        if (du >= -0.5f) bad++;
        wraps = du < -0.5f;
        tested++;
    }
    Check("puntos de ruta con dist razonable y progreso monotonic", bad == 0);
    printf("     probados=%d malos=%d wraps=%d (esperado 1)\n", tested, bad, wraps);
    Check("la ruta cierra una vuelta", wraps == 1);

    float len = WorldRoadLength();
    Check("longitud de ruta positiva", len > 100.0f);
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
