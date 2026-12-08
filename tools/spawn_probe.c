#include "raylib.h"
#include "save.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include "car.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include "raymath.h"

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(64, 64, "probe");
    SaveInit();
    TrackSelect(3);
    Car car; memset(&car, 0, sizeof(car));
    CarInit(&car);
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();
    Vector3 cf = CarForward(&car);
    printf("CarFwd=(%.2f,%.2f)\n", cf.x, cf.z);
    printf("TrackName=%s\n", TrackName(TrackCurrent()));
    Vector3 sp = TrackStartPos();
    float sx = (getenv("PX") ? atof(getenv("PX")) : sp.x);
    float sz = (getenv("PZ") ? atof(getenv("PZ")) : sp.z);
    float sy = TrackStartYaw();
    printf("StartPos=(%.2f,%.2f,%.2f) StartYaw=%+.3f fwd=(%.2f,%.2f)\n",
           sx, sp.y, sp.z, sy, -sinf(sy), -cosf(sy));
    float rw = 0.0f;
    Vector3 rp = TrackRespawnNearest(sx, sz, &rw);
    printf("RespawnNearest=(%.2f,%.2f,%.2f) yaw=%+.3f fwd=(%.2f,%.2f)\n",
           rp.x, rp.y, rp.z, rw, -sinf(rw), -cosf(rw));
    int n = JaponRouteCount();
    printf("JaponRouteCount=%d\n", n);
    float bd = 1e30f; int bi = -1;
    for (int i = 0; i < n; i++) {
        Vector3 r = JaponRoutePoint(i);
        float dx = r.x - sx, dz = r.z - sp.z;
        float d2 = dx*dx + dz*dz;
        if (d2 < bd) { bd = d2; bi = i; }
    }
    printf("nearest route idx=%d dist=%.2f pt=(%.2f,%.2f)\n", bi, sqrtf(bd),
           JaponRoutePoint(bi).x, JaponRoutePoint(bi).z);
    for (int k = -2; k <= 2; k++) {
        int i = bi + k; if (i < 0) i += n; if (i >= n) i -= n;
        Vector3 a = JaponRoutePoint(i);
        int j = i + 1; if (j >= n) j -= n;
        Vector3 b = JaponRoutePoint(j);
        float dx = b.x - a.x, dz = b.z - a.z;
        float L = sqrtf(dx*dx + dz*dz);
        if (L > 1e-4f) { dx /= L; dz /= L; }
        float yw = atan2f(dx, dz);
        printf("idx=%d tangent+(%+.2f,%+.2f) yaw_atan2(dxdz)=%+.3f fwdYaw=%+.3f\n",
               i, dx, dz, yw, -atan2f(dx, dz) );
        (void)yw;
    }
    float d = 0.0f;
for (int k = 0; k <= 48; k += 4) {
        int i = n - 1 - k;
        Vector3 a = JaponRoutePoint(i);
        int j = i + 2; if (j >= n) j -= n;
        Vector3 b = JaponRoutePoint(j);
        float dx = b.x - a.x, dz = b.z - a.z;
        float L = sqrtf(dx*dx + dz*dz);
        if (L > 1e-4f) { dx /= L; dz /= L; }
        printf("k=%3d pt=(%.1f,%.1f) racingYaw=%+.3f\n", k, a.x, a.z,
               atan2f(-dx, -dz));
        float dd2 = 0.0f;
        float uu2 = TrackProgressAt(a.x, a.z, &dd2);
        printf("   u(k=%d)=%.4f\n", k, uu2);
    }

    {
        float dirs[2][2] = { { 0.82f, 0.57f }, { 0.91f, -0.42f } };
        const char *names[2] = { "respawnFW", "ruta-idx" };
        for (int q = 0; q < 2; q++) {
            for (int dist = 10; dist <= 40; dist += 10) {
                float px = sx + dirs[q][0] * dist;
                float pz = sz + dirs[q][1] * dist;
                float dd = 0.0f;
                float uu = TrackProgressAt(px, pz, &dd);
                printf("%s +%2dm: onRoad=%d u=%.4f dist=%.1f\n", names[q],
                       dist, TrackOnRoad(px, pz) ? 1 : 0, uu, dd);
            }
        }
    }
    float u = TrackProgressAt(sx, sz, &d);
    printf("TrackProgressAt(spawn)=%.4f dist=%.1f\n", u, d);
    float yw2 = 0.0f;
    Vector3 rp2 = JaponRespawnNearest(sx, sz, &yw2);
    printf("JaponRespawnNearest=(%.2f,%.2f) yaw=%+.3f\n", rp2.x, rp2.z, yw2);
    CloseWindow();
    return 0;
}
