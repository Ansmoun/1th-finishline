/* Walktest C3/Mundo (orden 1b): cero mallas de terreno atravesando la
 * calzada. Replica la rejilla del terreno (chunks 256 m, paso 4 m,
 * altura de nodo = WorldHeightAt) interpolada bilinealmente y la
 * compara contra el asfalto (WorldHeightAt + 0.04) en secciones
 * transversales densas a lo largo de TODA la trazada, incluidos los
 * puntos medios entre muestras. Con peralte (C6) el banco es parte de
 * ambas superficies, por lo que cualquier poke es un fallo real. */
#include "raylib.h"
#include "world.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define NODE0 (-768.0f)
#define STEP 4.0f

static float NodeY(int kx, int kz)
{
    return WorldTerrainNodeY(NODE0 + STEP * kx, NODE0 + STEP * kz);
}

static float TerrainMeshY(float x, float z)
{
    float fx = (x - NODE0) / STEP;
    float fz = (z - NODE0) / STEP;
    int kx = (int)floorf(fx), kz = (int)floorf(fz);
    float tx = fx - (float)kx, tz = fz - (float)kz;
    float y00 = NodeY(kx, kz), y10 = NodeY(kx + 1, kz);
    float y01 = NodeY(kx, kz + 1), y11 = NodeY(kx + 1, kz + 1);
    return y00 * (1.0f - tx) * (1.0f - tz) + y10 * tx * (1.0f - tz) +
           y01 * (1.0f - tx) * tz + y11 * tx * tz;
}

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *msg)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, msg);
    if (!ok) g_fails++;
}

int main(void)
{
    InitWindow(320, 240, "world_walktest");
    SetTargetFPS(60);

    bool built = WorldBuild();
    Check("region construida", built, built ? "ok" : "fallo");

    int n = WorldRouteCount();
    int viol = 0;
    float worst = 0.0f;
    float worstLat = 0.0f;
    int worstI = -1;
    float minMargin = 1e9f;
    long samples = 0;
    for (int i = 0; i + 1 < n; i++) {
        for (int sub = 0; sub < 2; sub++) {
            Vector3 pa = WorldRoutePoint(i);
            Vector3 pb = WorldRoutePoint(i + 1);
            int ia = i > 0 ? i - 1 : 0;
            int ib = i + 2 < n ? i + 2 : i + 1;
            Vector3 qa = WorldRoutePoint(ia), qb = WorldRoutePoint(ib);
            float tx = qb.x - qa.x, tz = qb.z - qa.z;
            float tl = sqrtf(tx * tx + tz * tz);
            if (tl < 1e-6f) continue;
            tx /= tl; tz /= tl;
            float nx = -tz, nz = tx;
            float t = sub == 0 ? 0.0f : 0.5f;
            float px = pa.x + (pb.x - pa.x) * t;
            float pz = pa.z + (pb.z - pa.z) * t;
            for (float lat = -3.40f; lat <= 3.401f; lat += 0.20f) {
                float x = px + nx * lat, z = pz + nz * lat;
                float asphalt = WorldHeightAt(x, z) + 0.04f;
                float terr = TerrainMeshY(x, z);
                float margin = asphalt - terr;
                samples++;
                if (margin < minMargin) minMargin = margin;
                if (margin < 0.0f) {
                    viol++;
                    if (-margin > worst) {
                        worst = -margin;
                        worstLat = lat;
                        worstI = i;
                    }
                }
            }
        }
    }
    char buf[256];
    snprintf(buf, sizeof(buf),
             "%ld muestras, %d violaciones, poke max %.4f m (i=%d lat %.1f), margen min %.4f m",
             samples, viol, worst, worstI, worstLat, minMargin);
    Check("cero terreno atravesando la calzada", viol == 0, buf);

    WorldUnload();
    CloseWindow();
    printf(g_fails == 0 ? "TODO OK\n" : "%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
