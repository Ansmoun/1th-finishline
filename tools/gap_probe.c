/* gap_probe: carretera fisica y progreso en el hueco de cierre de la ruta
   de Mundo (diagnostico driver E2E) */
#include "raylib.h"
#include "track.h"
#include "world.h"
#include <stdio.h>
#include <math.h>

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(64, 64, "gap_probe");
    TrackSelect(2);
    int n = WorldRouteCount();
    Vector3 p0 = WorldRoutePoint(0);
    Vector3 pe = WorldRoutePoint(n - 1);
    printf("n=%d p0=(%.1f,%.1f) pEnd=(%.1f,%.1f)\n", n, p0.x, p0.z, pe.x, pe.z);
    for (int k = 0; k <= 16; k++) {
        float t = (float)k / 16.0f;
        float x = pe.x + t * (p0.x - pe.x);
        float z = pe.z + t * (p0.z - pe.z);
        float d = 0.0f;
        float u = WorldProgressAt(x, z, &d);
        printf("t=%.3f pos=(%7.1f,%7.1f) onRoad=%d u=%.4f dist=%.1f\n",
               t, x, z, TrackOnRoad(x, z) ? 1 : 0, u, d);
    }
    /* barrido radial alrededor de pEnd: hasta donde llega la carretera */
    for (int a = 0; a < 12; a++) {
        float ang = (float)a / 12.0f * 6.2831f;
        for (int r = 20; r <= 200; r += 20) {
            float x = pe.x + cosf(ang) * (float)r;
            float z = pe.z + sinf(ang) * (float)r;
            if (TrackOnRoad(x, z)) {
                printf("desde pEnd ang=%.2f rad road hasta r>=%d (%.1f,%.1f)\n",
                       ang, r, x, z);
                break;
            }
        }
    }
    CloseWindow();
    return 0;
}
