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
    }
    CloseWindow();
    return 0;
}
