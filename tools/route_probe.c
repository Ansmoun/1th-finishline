/* route_probe: geometria de la costura de la ruta (diagnostico driver) */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include <stdio.h>
#include <math.h>

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(160, 120, "route_probe");
    for (int t = 0; t < 2; t++) {
        if (t == 0) TrackSelect(2);
        else TrackSelect(3);
        int n = (t == 0) ? WorldRouteCount() : JaponRouteCount();
        Vector3 a = (t == 0) ? WorldRoutePoint(0) : JaponRoutePoint(0);
        Vector3 b = (t == 0) ? WorldRoutePoint(1) : JaponRoutePoint(1);
        Vector3 e = (t == 0) ? WorldRoutePoint(n - 1) : JaponRoutePoint(n - 1);
        Vector3 e2 = (t == 0) ? WorldRoutePoint(n - 30) : JaponRoutePoint(n - 30);
        float dEnd = sqrtf((a.x - e.x) * (a.x - e.x) +
                           (a.z - e.z) * (a.z - e.z));
        float d30 = sqrtf((a.x - e2.x) * (a.x - e2.x) +
                          (a.z - e2.z) * (a.z - e2.z));
        printf("%s n=%d p0=(%.1f,%.1f) p1=(%.1f,%.1f) pEnd=(%.1f,%.1f) "
               "dist(p0,pEnd)=%.1f m dist(p0,pEnd-30)=%.1f m\n",
               t == 0 ? "WORLD" : "JAPON", n, a.x, a.z, b.x, b.z, e.x, e.z,
               dEnd, d30);
        /* segmentos consecutivos alrededor de la costura (longitud real
           por indice: detecta zonas remuestreadas gruesas) */
        if (t == 0) {
            for (int i = n - 40; i < n + 14; i++) {
                int i0 = (i % n + n) % n;
                int i1 = (i0 + 1) % n;
                Vector3 p = WorldRoutePoint(i0);
                Vector3 q = WorldRoutePoint(i1);
                float d = sqrtf((q.x - p.x) * (q.x - p.x)
                              + (q.z - p.z) * (q.z - p.z));
                printf("WORLD seg %4d->%4d d=%.1f m p=(%.1f,%.1f)\n",
                       i0, i1, d, p.x, p.z);
            }
        }
    }
    CloseWindow();
    return 0;
}
