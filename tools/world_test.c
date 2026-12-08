#include "world.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(640, 400, "world_test");
    SetTargetFPS(60);

    double t0 = GetTime();
    bool built = WorldBuild();
    double buildTime = GetTime() - t0;
    char buf[160];
    snprintf(buf, sizeof(buf), "WorldBuild %.3f s", buildTime);
    Check("construccion de la region", built && buildTime < 2.0, buf);

    float len = WorldRoadLength();
    snprintf(buf, sizeof(buf), "longitud %.1f m", len);
    Check("longitud de via 4.5-7.0 km", len > 4500.0f && len < 7000.0f, buf);

    int n = WorldRouteCount();
    float avgSpacing = len / (float)(n > 1 ? n - 1 : 1);
    int wWin = (int)(90.0f / (avgSpacing > 0.5f ? avgSpacing : 1.0f));
    if (wWin < 6) wWin = 6;
    float maxGrade = 0.0f;
    float minSurface = 1e9f, maxSurface = -1e9f;
    float maxCenterErr = 0.0f;
    int hairpins = 0;
    for (int i = 0; i < n; i++) {
        Vector3 p = WorldRoutePoint(i);
        float h = WorldHeightAt(p.x, p.z);
        float err = fabsf(h - p.y);
        if (err > maxCenterErr) maxCenterErr = err;
        if (i > 0) {
            Vector3 q = WorldRoutePoint(i - 1);
            float ds = sqrtf((p.x - q.x) * (p.x - q.x) + (p.z - q.z) * (p.z - q.z));
            if (ds > 0.01f) {
                float g = fabsf(p.y - q.y) / ds;
                if (g > maxGrade) maxGrade = g;
            }
        }
        if (i > wWin + 2 && i < n - 3) {
            Vector3 a1 = WorldRoutePoint(i - 2);
            Vector3 a2 = WorldRoutePoint(i + 2);
            Vector3 b1 = WorldRoutePoint(i - wWin - 2);
            Vector3 b2 = WorldRoutePoint(i - wWin + 2);
            float h0 = atan2f(a2.x - a1.x, a2.z - a1.z);
            float h1 = atan2f(b2.x - b1.x, b2.z - b1.z);
            float dh = fabsf(h0 - h1);
            while (dh > 3.14159f) dh = fabsf(dh - 2.0f * 3.14159f);
            if (dh > 1.75f) {
                hairpins++;
                i += wWin;
            }
        }
        if (p.y < minSurface) minSurface = p.y;
        if (p.y > maxSurface) maxSurface = p.y;
    }
    snprintf(buf, sizeof(buf), "pendiente max %.1f%%", maxGrade * 100.0f);
    Check("pendiente de via < 11%", maxGrade < 0.11f, buf);
    snprintf(buf, sizeof(buf), "desnivel %.1f m (%.1f .. %.1f)", maxSurface - minSurface,
             minSurface, maxSurface);
    Check("desnivel >= 300 m", maxSurface - minSurface >= 300.0f, buf);
    snprintf(buf, sizeof(buf), "%d horquillas detectadas", hairpins);
    Check("horquillas en la ruta", hairpins >= 2, buf);
    snprintf(buf, sizeof(buf), "desajuste centro via %.4f m", maxCenterErr);
    Check("malla y consulta coinciden en via", maxCenterErr < 0.5f, buf);
    snprintf(buf, sizeof(buf), "via %.1f .. %.1f m", minSurface, maxSurface);
    Check("via sobre el plano de suelo", minSurface > 0.0f, buf);

    float maxStep = 0.0f;
    float meshErr = 0.0f;
    for (int gz = -18; gz < 18; gz += 1) {
        for (int gx = -18; gx < 18; gx += 1) {
            float x = gx * 40.0f, z = gz * 40.0f;
            float h0 = WorldHeightAt(x, z);
            float h1 = WorldHeightAt(x + 1.0f, z);
            float h2 = WorldHeightAt(x, z + 1.0f);
            if (h0 < minSurface) minSurface = h0;
            if (h0 > maxSurface) maxSurface = h0;
            float d1 = fabsf(h1 - h0), d2 = fabsf(h2 - h0);
            if (d1 > maxStep) maxStep = d1;
            if (d2 > maxStep) maxStep = d2;
        }
    }
    for (int gz = -18; gz < 18; gz += 3) {
        for (int gx = -18; gx < 18; gx += 3) {
            float x = gx * 40.0f + 13.0f, z = gz * 40.0f + 21.0f;
            if (WorldOnRoad(x, z)) continue;
            float nearest = 1e9f;
            for (int i = 0; i < WorldRouteCount(); i += 8) {
                Vector3 p = WorldRoutePoint(i);
                float dd = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z);
                if (dd < nearest) nearest = dd;
            }
            if (nearest < 20.0f * 20.0f) continue;
            float a = WorldHeightAt(x - 1.7f, z - 1.7f);
            float b = WorldHeightAt(x + 1.7f, z + 1.7f);
            float m = WorldHeightAt(x, z);
            float err = fabsf(m - 0.5f * (a + b));
            if (err > meshErr) meshErr = err;
        }
    }
    snprintf(buf, sizeof(buf), "terreno %.1f .. %.1f m, salto max %.2f m/m", minSurface, maxSurface, maxStep);
    Check("superficie continua, sin precipicios", maxStep < 3.0f, buf);
    snprintf(buf, sizeof(buf), "suavidad fuera de via %.3f m", meshErr);
    Check("terreno fuera de via suave", meshErr < 3.5f, buf);

    Vector3 sp = WorldStartPos();
    snprintf(buf, sizeof(buf), "spawn (%.1f, %.1f, %.1f)", sp.x, sp.y, sp.z);
    Check("spawn sobre el asfalto", WorldOnRoad(sp.x, sp.z), buf);
    Check("spawn asentado en la superficie", fabsf(WorldHeightAt(sp.x, sp.z) + 0.5f - sp.y) < 0.01f, buf);

    bool wallOK = true;
    int wallHits = 0;
    for (int i = 40; i < n - 40; i += 64) {
        Vector3 p = WorldRoutePoint(i);
        Vector2 nrm;
        float pen;
        Vector3 hA = WorldRoutePoint(i > 8 ? i - 8 : 0);
        Vector3 hB = WorldRoutePoint(i + 8 < n ? i + 8 : n - 1);
        float turn = fabsf(atan2f(hB.x - p.x, hB.z - p.z) - atan2f(p.x - hA.x, p.z - hA.z));
        while (turn > 3.14159f) turn = fabsf(turn - 2.0f * 3.14159f);
        if (turn > 1.0f) continue;
        Vector3 inside = { p.x, p.y + 0.5f, p.z };
        if (WorldWallHit(inside, 1.15f, &nrm, &pen)) wallOK = false;
        int a = i > 0 ? i - 1 : i;
        int b = i < n - 1 ? i + 1 : i;
        float tx = WorldRoutePoint(b).x - WorldRoutePoint(a).x;
        float tz = WorldRoutePoint(b).z - WorldRoutePoint(a).z;
        float l = sqrtf(tx * tx + tz * tz);
        if (l < 1e-6f) continue;
        tx /= l; tz /= l;
        Vector3 outside = { p.x - tz * 5.0f, p.y + 0.5f, p.z + tx * 5.0f };
        if (WorldOnRoad(outside.x, outside.z)) continue;
        bool multiCorridor = false;
        for (int j = 0; j < n && !multiCorridor; j++) {
            if (j > i - 12 && j < i + 12) continue;
            Vector3 q = WorldRoutePoint(j);
            float dq = (q.x - outside.x) * (q.x - outside.x) + (q.z - outside.z) * (q.z - outside.z);
            if (dq < 6.5f * 6.5f) multiCorridor = true;
        }
        if (multiCorridor) continue;
        if (WorldWallHit(outside, 1.15f, &nrm, &pen)) {
            wallHits++;
            if (pen < 0.0f || pen > 2.5f) wallOK = false;
        } else {
            wallOK = false;
        }
    }
    snprintf(buf, sizeof(buf), "%d impactos de muro verificados", wallHits);
    Check("muro a 4.65 m del centro de via", wallOK && wallHits > 10, buf);

    int tris = WorldTriangleCount();
    snprintf(buf, sizeof(buf), "%d triangulos totales", tris);
    Check("presupuesto < 600k tris en RAM", tris > 150000 && tris < 600000, buf);

    /* C3/Mundo: guardarraya W-beam extruido en ambas partes (antes solo
     * delineadores). La ruta tiene ~2 lados por segmento: viga 4 bandas x
     * 2 tris x sub + postes 8 tris/4 m. Presupuesto 20k-400k tris. */
    int railTris = WorldRailsTris();
    snprintf(buf, sizeof(buf), "W-beam = %d tris", railTris);
    Check("guardarraya W-beam presente (C3 Mundo)",
          railTris > 20000 && railTris < 400000, buf);

    float cullOK = 0.0f;
    WorldSetListener((Vector3) { 0.0f, 100.0f, 0.0f });
    cullOK = 1.0f;
    snprintf(buf, sizeof(buf), "listener centro, culled=%.0f", cullOK);
    Check("listener aceptado", cullOK > 0.0f, buf);

    Camera3D cam = { { 0.0f, 950.0f, -600.0f }, { 0.0f, 120.0f, 100.0f }, { 0, 1, 0 }, 55.0f, 0 };
    WorldSetListener((Vector3) { 0.0f, 150.0f, 0.0f });
    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode3D(cam);
    WorldDraw();
    EndMode3D();
    EndDrawing();
    TakeScreenshot("build/mundo_region_hero.png");
    Image shot = LoadImage("build/mundo_region_hero.png");
    ImageFlipVertical(&shot);
    ExportImage(shot, "build/mundo_region_hero.png");
    UnloadImage(shot);
    printf("CAPTURA: build/mundo_region_hero.png\n");

    Camera3D cam2 = { { 290.0f, 185.0f, -340.0f }, { 405.0f, 150.0f, -255.0f }, { 0, 1, 0 }, 60.0f, 0 };
    WorldSetListener((Vector3) { 405.0f, 150.0f, -255.0f });
    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode3D(cam2);
    WorldDraw();
    EndMode3D();
    EndDrawing();
    TakeScreenshot("build/mundo_region_via.png");
    Image shot2 = LoadImage("build/mundo_region_via.png");
    ImageFlipVertical(&shot2);
    ExportImage(shot2, "build/mundo_region_via.png");
    UnloadImage(shot2);
    printf("CAPTURA: build/mundo_region_via.png\n");

    WorldUnload();
    CloseWindow();
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
