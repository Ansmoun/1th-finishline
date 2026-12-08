/* QA geometrico del guardarraya W-beam de la pista Mundo en una curva.
 * Verifica sobre los VERTICES REALES de la malla (no sobre la teoria),
 * proyectando cada vertice sobre la polilinea de ruta (punto-segmento):
 *   - viga a 4.60 m a ambos lados del eje (colision a 4.65)
 *   - perfil de altura sobre la calzada (base +0.48, cresta +0.79)
 *   - postes a ~4.74 m
 *   - el rail SIGUE la curva (muestreo en 5 puntos alrededor del apex)
 * Renderiza una captura en primera linea: build/mundo_rail_qa.png */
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

/* proyecta (x,z) sobre la polilinea LIMITADA a [g_wLo,g_wHi) (evita
 * proyectar sobre el corredor vecino en horquillas); devuelve dist
 * lateral con signo (positivo = izquierda del rumbo), y de calzada */
static float ProjRoute(float x, float z, float *ryOut)
{
    float bestScore = 1e30f;
    float bestLat = 0.0f, bestY = 0.0f;
    for (int i = 0; i + 1 < g_n; i++) {
        float ax = g_rp[i].x, az = g_rp[i].z;
        float bx = g_rp[i + 1].x, bz = g_rp[i + 1].z;
        float ex = bx - ax, ez = bz - az;
        float el = ex * ex + ez * ez;
        if (el < 1e-9f) continue;
        float t = ((x - ax) * ex + (z - az) * ez) / el;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float px = ax + ex * t, pz = az + ez * t;
        float dx = x - px, dz = z - pz;
        float d2 = dx * dx + dz * dz;
        if (d2 > 15.0f * 15.0f) continue;   /* solo segmentos cercanos */
        /* score: desvio frente a offsets esperados en ESTE segmento
         * (viga 4.562/4.600, poste 4.740); el segmento que mejor explica
         * al vertice es su dueno, aunque otro corredor este mas cerca */
        float l = sqrtf(el);
        float txx = ez / l, tzz = -ex / l;
        float latHere = dx * txx + dz * tzz;
        float adHere = fabsf(latHere);
        float e1 = fabsf(adHere - 4.562f), e2 = fabsf(adHere - 4.600f);
        float dBHere = e1 < e2 ? e1 : e2;
        float dPHere = fabsf(adHere - 4.740f);
        float dL0 = fabsf(adHere - 0.075f);
        float dL1 = fabsf(adHere - 2.900f);
        float dL2 = fabsf(adHere - 3.050f);
        float dL3 = fabsf(adHere - 2.600f);
        float dL4 = fabsf(adHere - 3.450f);
        float score = dBHere < dPHere ? dBHere : dPHere;
        if (dL0 < score) score = dL0;
        if (dL1 < score) score = dL1;
        if (dL2 < score) score = dL2;
        if (dL3 < score) score = dL3;
        if (dL4 < score) score = dL4;
        if (score < bestScore) {
            bestScore = score;
            bestLat = latHere;
            bestY = g_rp[i].y + (g_rp[i + 1].y - g_rp[i].y) * t;
        }
    }
    *ryOut = bestY;
    return bestLat;
}

int main(void)
{
    InitWindow(960, 540, "world_rail_qa");
    SetTargetFPS(60);
    char buf[256];

    bool built = WorldBuild();
    Check("region construida", built, built ? "ok" : "fallo");

    g_n = WorldRouteCount();
    g_rp = (Vector3 *)malloc(sizeof(Vector3) * (size_t)g_n);
    for (int i = 0; i < g_n; i++) g_rp[i] = WorldRoutePoint(i);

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
    snprintf(buf, sizeof(buf), "apex i=%d giro %.1f grados en 12 pts", bestI, bestTurn * 180.0f / PI);
    Check("curva de referencia encontrada", bestI > 0 && bestTurn > 0.20f, buf);

    Vector3 p = g_rp[bestI];
    float roadY = p.y;

    static Vector3 verts[16384];
    int cnt = WorldRailVertsNear(p.x, p.z, 7.0f, verts, 16384);
    snprintf(buf, sizeof(buf), "%d verts en radio 7 m del apex", cnt);
    Check("verts de rail cerca del apex", cnt > 60, buf);

    /* offsets exactos de la construccion: viga a 4.6 -/+ kWrT (0.038 max)
     * -> 4.562 / 4.600; postes a 4.740. Los verts del corredor paralelo
     * (horquilla) caen fuera de estos valores exactos y se descartan. */
    int beamL = 0, beamR = 0, posts = 0, otros = 0;
    float beamYMin = 1e9f, beamYMax = -1e9f, postTopDelta = -1e9f;
    float dErrMax = 0.0f, yErrMax = 0.0f;
    for (int v = 0; v < cnt; v++) {
        float ry;
        float lat = ProjRoute(verts[v].x, verts[v].z, &ry);
        float ad = fabsf(lat);
        float e1 = fabsf(ad - 4.562f), e2 = fabsf(ad - 4.600f);
        float dB = e1 < e2 ? e1 : e2;
        float dP = fabsf(ad - 4.740f);
        if (dB < 0.012f) {
            if (lat < 0) beamL++; else beamR++;
            if (verts[v].y < beamYMin) beamYMin = verts[v].y;
            if (verts[v].y > beamYMax) beamYMax = verts[v].y;
            if (dB > dErrMax) dErrMax = dB;
            float h = verts[v].y - ry;
            float e;
            if (h < 0.45f) e = 0.45f - h;
            else if (h > 0.81f) e = h - 0.81f;
            else e = 0.0f;
            if (e > yErrMax) yErrMax = e;
        } else if (dP < 0.012f) {
            posts++;
            float pd = verts[v].y - ry;
            if (pd > postTopDelta) postTopDelta = pd;
        } else {
            otros++;
        }
    }
    snprintf(buf, sizeof(buf), "viga L=%d R=%d (otros %d), desvio lateral max %.4f m",
             beamL, beamR, otros, dErrMax);
    Check("viga a 4.60 m a ambos lados", beamL > 15 && beamR > 15 && dErrMax < 0.012f, buf);

    snprintf(buf, sizeof(buf), "viga y [%.2f, %.2f], roadY %.2f, error altura max %.3f m",
             beamYMin, beamYMax, roadY, yErrMax);
    Check("perfil de altura de la viga sobre calzada", yErrMax < 0.05f, buf);

    snprintf(buf, sizeof(buf), "%d verts de poste, tope sobre calzada +%.2f (esperado ~+0.62)",
             posts, postTopDelta);
    Check("postes detras de la viga", posts > 8 && fabsf(postTopDelta - 0.62f) < 0.12f, buf);

    /* C3/Mundo: marcas viales en GEOMETRIA (antes solo textura) */
    static Vector3 lv[16384];
    int lcnt = WorldLineVertsNear(p.x, p.z, 9.0f, lv, 16384);
    int edgeL = 0, edgeR = 0, dash = 0;
    float lErrMax = 0.0f;
    for (int v = 0; v < lcnt; v++) {
        float ry;
        float lat = ProjRoute(lv[v].x, lv[v].z, &ry);
        float ad = fabsf(lat);
        float h = lv[v].y - ry;
        float off;
        if (fabsf(ad - 2.900f) < fabsf(ad - 3.050f)) off = fabsf(ad - 2.900f);
        else off = fabsf(ad - 3.050f);
        if (off < 0.012f && h > 0.035f && h < 0.075f) {
            if (lat < 0) edgeL++; else edgeR++;
            if (off > lErrMax) lErrMax = off;
        } else if (ad < 0.087f && h > 0.035f && h < 0.075f) {
            dash++;
        }
    }
    snprintf(buf, sizeof(buf), "%d verts de linea; borde L=%d R=%d (desvio max %.4f m), central %d",
             lcnt, edgeL, edgeR, lErrMax, dash);
    Check("lineas de borde en geometria a ambos lados",
          edgeL > 10 && edgeR > 10 && edgeL + edgeR >= 28 && lErrMax < 0.012f, buf);
    Check("linea central discontinua en geometria", dash > 4, buf);

    /* bordillo rojo-blanco en el interior de la curva (C3/Mundo) */
    int curb = 0;
    float cErrMax = 0.0f;
    for (int v = 0; v < lcnt; v++) {
        float ry;
        float lat = ProjRoute(lv[v].x, lv[v].z, &ry);
        float ad = fabsf(lat);
        float off = fabsf(ad - 2.600f) < fabsf(ad - 3.450f)
                        ? fabsf(ad - 2.600f) : fabsf(ad - 3.450f);
        float h = lv[v].y - ry;
        if (off < 0.012f && h > -0.06f && h < 0.09f) {
            curb++;
            if (off > cErrMax) cErrMax = off;
        }
    }
    snprintf(buf, sizeof(buf), "%d verts de bordillo (desvio max %.4f m)", curb, cErrMax);
    Check("bordillo rojo-blanco en el interior de la horquilla", curb > 20 && cErrMax < 0.012f, buf);

    int segOK = 0;
    const int offs[5] = { -8, -4, 0, 4, 8 };
    for (int k = 0; k < 5; k++) {
        int ii = bestI + offs[k] * step;
        if (ii < 4 || ii + 4 >= g_n) continue;
        Vector3 q = g_rp[ii];
        static Vector3 qv[8192];
        int qc = WorldRailVertsNear(q.x, q.z, 5.0f, qv, 8192);
        int ok = 0;
        for (int v = 0; v < qc; v++) {
            float ry;
            float lat = ProjRoute(qv[v].x, qv[v].z, &ry);
            float ad = fabsf(lat);
            float e1 = fabsf(ad - 4.562f), e2 = fabsf(ad - 4.600f);
            float dB = e1 < e2 ? e1 : e2;
            if (dB < 0.012f && qv[v].y > ry + 0.45f && qv[v].y < ry + 0.81f) ok++;
        }
        if (ok > 10) segOK++;
    }
    snprintf(buf, sizeof(buf), "%d/5 muestras a lo largo de la curva con viga en 4.60 m", segOK);
    Check("el rail sigue la curva (continuidad)", segOK == 5, buf);

    Camera3D cam = { 0 };
    Vector3 pa = g_rp[bestI - 3], pb = g_rp[bestI + 3];
    float tx = pb.x - pa.x, tz = pb.z - pa.z;
    float tl = sqrtf(tx * tx + tz * tz);
    tx /= tl; tz /= tl;
    float nx = -tz, nz = tx;
    cam.position = (Vector3) { p.x - tx * 16.0f + nx * 2.5f, roadY + 3.2f, p.z - tz * 16.0f + nz * 2.5f };
    cam.target = (Vector3) { p.x + tx * 14.0f, roadY + 0.9f, p.z + tz * 14.0f };
    cam.up = (Vector3) { 0, 1, 0 };
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginDrawing();
    ClearBackground((Color) { 148, 187, 208, 255 });
    BeginMode3D(cam);
    WorldDraw();
    EndMode3D();
    EndDrawing();
    TakeScreenshot("build/mundo_rail_qa.png");
    Image shot = LoadImage("build/mundo_rail_qa.png");
    ImageFlipVertical(&shot);
    ExportImage(shot, "build/mundo_rail_qa.png");
    UnloadImage(shot);
    printf("CAPTURA: build/mundo_rail_qa.png\n");

    free(g_rp);
    WorldUnload();
    CloseWindow();
    printf(g_fails == 0 ? "TODO OK\n" : "%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
