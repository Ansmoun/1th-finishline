/* QA de composicion del Mundo (FEEDBACK admin C4 "Mundo vacio,
 * composicion mala"). Metricas sobre los VERTICES REALES del decorado:
 *   1. densidad creciente cerca de la via: verts/m2 en banda 15-35 m
 *      vs 35-80 m (uniforme => ratio ~1; compuesto => ratio > 1.5)
 *   2. silencio visual en crestas: 0 verts de decorado a <20 m de las
 *      8 crestas mas altas de la ruta
 *   3. POI fotografico en la horquilla de maxima curvatura: cluster
 *      de props (arboles grandes + valla) a <25 m del apex
 * Ademas captura la vista del apex: build/mundo_compo_qa.png */
#include "world.h"
#include "raylib.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

static int g_fails = 0;
static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static Vector3 *g_rp;
static int g_n;

/* distancia a la polilinea de ruta (2D, segmento mas cercano) */
static float DistRoute(float x, float z)
{
    float bestD2 = 1e30f;
    for (int i = 0; i + 1 < g_n; i++) {
        float ax = g_rp[i].x, az = g_rp[i].z;
        float ex = g_rp[i + 1].x - ax, ez = g_rp[i + 1].z - az;
        float el = ex * ex + ez * ez;
        if (el < 1e-9f) continue;
        float t = ((x - ax) * ex + (z - az) * ez) / el;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float dx = x - (ax + ex * t), dz = z - (az + ez * t);
        float d2 = dx * dx + dz * dz;
        if (d2 < bestD2) bestD2 = d2;
    }
    return sqrtf(bestD2);
}

int main(void)
{
    InitWindow(960, 540, "world_compo_qa");
    SetTargetFPS(60);
    char buf[256];

    bool built = WorldBuild();
    Check("region construida", built, built ? "ok" : "fallo");

    g_n = WorldRouteCount();
    g_rp = (Vector3 *)malloc(sizeof(Vector3) * (size_t)g_n);
    for (int i = 0; i < g_n; i++) g_rp[i] = WorldRoutePoint(i);
    float L = WorldRoadLength();

    static Vector3 dv[300000];
    int dn = WorldDecorVertsNear(0.0f, 0.0f, 100000.0f, dv, 300000);
    snprintf(buf, sizeof(buf), "%d verts de decorado en la region", dn);
    Check("decorado presente", dn > 5000, buf);

    int cNear = 0, cFar = 0;
    for (int v = 0; v < dn; v++) {
        float d = DistRoute(dv[v].x, dv[v].z);
        if (d >= 15.0f && d < 35.0f) cNear++;
        else if (d >= 35.0f && d < 80.0f) cFar++;
    }
    float aNear = L * 40.0f, aFar = L * 90.0f;
    float densNear = (float)cNear / aNear, densFar = (float)cFar / aFar;
    float ratio = densFar > 1e-6f ? densNear / densFar : 0.0f;
    snprintf(buf, sizeof(buf), "densidad 15-35 m %.4f vs 35-80 m %.4f verts/m2 (ratio %.2f)",
             densNear, densFar, ratio);
    Check("densidad creciente cerca de la via", ratio > 1.5f, buf);

    /* crestas: maximos locales de altura, top 8 */
    Vector3 crests[8];
    int nCrests = 0;
    for (int i = 6; i + 6 < g_n; i++) {
        float y = g_rp[i].y;
        bool isMax = true;
        for (int k = 1; k <= 6 && isMax; k++)
            if (g_rp[i - k].y > y || g_rp[i + k].y > y) isMax = false;
        if (!isMax) continue;
        if (nCrests < 8) {
            crests[nCrests++] = g_rp[i];
        } else {
            int m = 0;
            for (int k = 1; k < 8; k++) if (crests[k].y < crests[m].y) m = k;
            if (y > crests[m].y) crests[m] = g_rp[i];
        }
    }
    int worstCrest = 0;
    for (int c = 0; c < nCrests; c++) {
        static Vector3 cv[40000];
        int cc = WorldDecorVertsNear(crests[c].x, crests[c].z, 20.0f, cv, 40000);
        if (cc > worstCrest) worstCrest = cc;
    }
    snprintf(buf, sizeof(buf), "%d crestas, max verts de decorado a <20 m = %d", nCrests, worstCrest);
    Check("silencio visual en crestas", worstCrest == 0, buf);

    /* apex de maxima curvatura */
    int step = g_n > 600 ? g_n / 600 : 1;
    int bestI = -1;
    float bestTurn = 0.0f;
    for (int i = 8; i + 8 < g_n; i += step) {
        Vector3 a = g_rp[i - 6], b = g_rp[i], c = g_rp[i + 6];
        float h1 = atan2f(b.x - a.x, b.z - a.z);
        float h2 = atan2f(c.x - b.x, c.z - b.z);
        float d = fabsf(h2 - h1);
        if (d > PI) d = 2.0f * PI - d;
        if (d > bestTurn) { bestTurn = d; bestI = i; }
    }
    Vector3 apex = g_rp[bestI];
    static Vector3 av[40000];
    int ac = WorldDecorVertsNear(apex.x, apex.z, 25.0f, av, 40000);
    snprintf(buf, sizeof(buf), "apex i=%d giro %.1f grados: %d verts de decorado a <25 m",
             bestI, bestTurn * 180.0f / PI, ac);
    Check("POI fotografico en la horquilla famosa", ac > 60, buf);

    /* captura en el apex */
    Vector3 pa = g_rp[bestI - 3], pb = g_rp[bestI + 3];
    float tx = pb.x - pa.x, tz = pb.z - pa.z;
    float tl = sqrtf(tx * tx + tz * tz);
    tx /= tl; tz /= tl;
    float nx = -tz, nz = tx;
    Camera3D cam = { 0 };
    cam.position = (Vector3) { apex.x - tx * 22.0f + nx * 6.0f, apex.y + 5.0f, apex.z - tz * 22.0f + nz * 6.0f };
    cam.target = (Vector3) { apex.x + tx * 16.0f, apex.y + 1.5f, apex.z + tz * 16.0f };
    cam.up = (Vector3) { 0, 1, 0 };
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginDrawing();
    ClearBackground((Color) { 148, 187, 208, 255 });
    BeginMode3D(cam);
    WorldDraw();
    EndMode3D();
    EndDrawing();
    TakeScreenshot("build/mundo_compo_qa.png");
    Image shot = LoadImage("build/mundo_compo_qa.png");
    ImageFlipVertical(&shot);
    ExportImage(shot, "build/mundo_compo_qa.png");
    UnloadImage(shot);
    printf("CAPTURA: build/mundo_compo_qa.png\n");

    free(g_rp);
    WorldUnload();
    CloseWindow();
    printf(g_fails == 0 ? "TODO OK\n" : "%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
