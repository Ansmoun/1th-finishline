#include "japon.h"
#include "raylib.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

typedef struct {
    float x, z, y, s;
    unsigned char wall;
} RSample;

int main(void)
{
    char buf[192];
    clock_t t0 = clock();
    bool loaded = JaponLoadData();
    double loadTime = (double)(clock() - t0) / CLOCKS_PER_SEC;
    snprintf(buf, sizeof(buf), "JaponLoadData %.3f s", loadTime);
    Check("carga de datos", loaded && loadTime < 2.0, buf);
    if (!loaded) return 1;

    FILE *f = fopen("assets/mundo_japon/roads.bin", "rb");
    unsigned int n = 0;
    if (f) {
        if (fread(&n, 4, 1, f) != 1) n = 0;
    }
    RSample *rs = (RSample *)malloc(sizeof(RSample) * (n ? n : 1));
    for (unsigned int i = 0; i < n; i++) {
        float rec[4];
        if (fread(rec, sizeof(float), 4, f) != 4 ||
            fread(&rs[i].wall, 1, 1, f) != 1) {
            n = 0;
            break;
        }
        rs[i].x = rec[0];
        rs[i].z = rec[1];
        rs[i].y = rec[2];
        rs[i].s = rec[3];
    }
    if (f) fclose(f);
    snprintf(buf, sizeof(buf), "%u muestras", n);
    Check("ruta cargada", n > 1500, buf);

    float len = JaponRoadLength();
    snprintf(buf, sizeof(buf), "longitud %.1f m", len);
    Check("longitud 14-16 km", len > 14000.0f && len < 16000.0f, buf);

    Vector3 sp = JaponStartPos();
    float hStart = JaponHeightAt(sp.x, sp.z);
    snprintf(buf, sizeof(buf), "inicio y=%.1f (esperado ~%.1f)", hStart, JPN_START_Y);
    Check("cota de salida ~597 m", fabsf(hStart - JPN_START_Y) < 6.0f, buf);

    bool onRoadStart = JaponOnRoad(sp.x, sp.z);
    Check("salida sobre asfalto", onRoadStart, "OnRoad(start)");

    float topErr = 0.0f;
    float bedErrMax = 0.0f;
    float maxGrade = 0.0f;
    float topY = 0.0f;
    for (unsigned int i = 0; i < n; i++) {
        float h = JaponHeightAt(rs[i].x, rs[i].z);
        float err = fabsf(h - rs[i].y);
        if (err > bedErrMax) bedErrMax = err;
        if (i > 0) {
            float ds = rs[i].s - rs[i - 1].s;
            if (ds > 0.01f) {
                float g = fabsf(rs[i].y - rs[i - 1].y) / ds;
                if (g > maxGrade) maxGrade = g;
            }
        }
        if (i == n - 1) topY = rs[i].y;
    }
    snprintf(buf, sizeof(buf), "desvio lecho max %.2f m", bedErrMax);
    Check("malla/fisica coherentes en ruta", bedErrMax < 2.5f, buf);
    snprintf(buf, sizeof(buf), "pendiente max %.1f%%", maxGrade * 100.0f);
    Check("pendiente <= 12.5%", maxGrade <= 0.125f, buf);
    snprintf(buf, sizeof(buf), "cima %.0f m", topY);
    Check("cima ~1429 m", fabsf(topY - 1429.0f) < 40.0f, buf);
    (void)topErr;

    unsigned int mid = 0;
    while (mid < n && rs[mid].wall == 0) mid++;
    bool wallOk = false;
    float pen = -1.0f;
    Vector2 nrm = { 0, 0 };
    if (mid > 2 && mid < n - 2) {
        float ax = rs[mid + 1].x - rs[mid - 1].x;
        float az = rs[mid + 1].z - rs[mid - 1].z;
        float l = sqrtf(ax * ax + az * az);
        float nx = -az / l, nz = ax / l;
        Vector3 pos = { rs[mid].x + nx * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 0.6f),
                        0.0f,
                        rs[mid].z + nz * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 0.6f) };
        wallOk = JaponWallHit(pos, 0.4f, &nrm, &pen);
    }
    snprintf(buf, sizeof(buf), "pen=%.2f normal=(%.2f,%.2f)", pen, nrm.x, nrm.y);
    Check("guardarrail en montana", wallOk && pen > 0.0f && pen < 1.5f, buf);

    Vector3 tpos = { rs[2].x, 0.0f, rs[2].z };
    float tdx = rs[3].x - rs[1].x, tdz = rs[3].z - rs[1].z;
    float tl = sqrtf(tdx * tdx + tdz * tdz);
    tpos.x += (-tdz / tl) * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 2.0f);
    tpos.z += (tdx / tl) * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 2.0f);
    Vector2 tn;
    float tpen;
    bool townWall = JaponWallHit(tpos, 0.4f, &tn, &tpen);
    snprintf(buf, sizeof(buf), "impacto=%d pen=%.2f", (int)townWall, tpen);
    Check("sin muro en pueblo", !townWall, buf);

    bool onRoadFar = JaponOnRoad(rs[mid].x, rs[mid].z);
    Check("punto de ruta sobre asfalto", onRoadFar, "OnRoad(mid)");

    float dist = 0.0f;
    float pPrev = 0.0f;
    bool progOk = true;
    for (unsigned int i = 10; i < n; i += 200) {
        float p = JaponProgressAt(rs[i].x, rs[i].z, &dist);
        if (p < pPrev - 0.02f) progOk = false;
        pPrev = p;
        if (dist > 12.0f) progOk = false;
    }
    snprintf(buf, sizeof(buf), "progreso final %.2f, dist %.1f m", pPrev, dist);
    Check("progreso monotonico y pegado", progOk, buf);

    int tcount = JaponTriangleCount();
    snprintf(buf, sizeof(buf), "%d tris (solo datos, sin GL)", tcount);
    Check("triangulos 0 sin GL", tcount == 0, buf);

    float sX = 0.0f, sZ = 0.0f;
    JaponSlopeAt(rs[n / 2].x, rs[n / 2].z, &sX, &sZ);
    float slopeMag = sqrtf(sX * sX + sZ * sZ);
    snprintf(buf, sizeof(buf), "pendiente mitad %.2f", slopeMag);
    Check("pendiente fisica acotada", slopeMag < 1.2f, buf);

    JaponDataUnload();
    float hAfter = JaponHeightAt(rs[0].x, rs[0].z);
    snprintf(buf, sizeof(buf), "HeightAt tras unload: %.1f", hAfter);
    Check("unload seguro", hAfter == 0.0f, buf);

    bool reloaded = JaponLoadData();
    Check("recarga tras unload", reloaded, "JaponLoadData #2");
    if (reloaded) JaponDataUnload();

    free(rs);
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
