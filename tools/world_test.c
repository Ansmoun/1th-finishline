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
    Check("construccion del tile", built && buildTime < 2.0, buf);

    float len = WorldRoadLength();
    snprintf(buf, sizeof(buf), "longitud %.1f m", len);
    Check("longitud de via ~520 m", len > 400.0f && len < 560.0f, buf);

    int n = WorldRouteCount();
    float maxGrade = 0.0f;
    float minSurface = 1e9f, maxSurface = -1e9f;
    float maxCenterErr = 0.0f;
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
        if (p.y < minSurface) minSurface = p.y;
        if (p.y > maxSurface) maxSurface = p.y;
    }
    snprintf(buf, sizeof(buf), "pendiente max %.1f%%", maxGrade * 100.0f);
    Check("pendiente de via < 11%", maxGrade < 0.11f, buf);
    snprintf(buf, sizeof(buf), "desajuste centro via %.4f m", maxCenterErr);
    Check("malla y consulta coinciden en via", maxCenterErr < 0.05f, buf);
    snprintf(buf, sizeof(buf), "via %.1f .. %.1f m", minSurface, maxSurface);
    Check("via sobre el plano de suelo", minSurface > 0.0f, buf);

    float maxStep = 0.0f;
    for (int z = -120; z < 120; z += 1) {
        for (int x = -120; x < 120; x += 1) {
            float h0 = WorldHeightAt((float)x, (float)z);
            float h1 = WorldHeightAt((float)x + 1.0f, (float)z);
            float h2 = WorldHeightAt((float)x, (float)z + 1.0f);
            if (h0 < minSurface) minSurface = h0;
            if (h0 > maxSurface) maxSurface = h0;
            float d1 = fabsf(h1 - h0), d2 = fabsf(h2 - h0);
            if (d1 > maxStep) maxStep = d1;
            if (d2 > maxStep) maxStep = d2;
        }
    }
    snprintf(buf, sizeof(buf), "terreno %.1f .. %.1f m, salto max %.2f m/m", minSurface, maxSurface, maxStep);
    Check("superficie continua, sin precipicios", maxStep < 3.0f, buf);

    Vector3 sp = WorldStartPos();
    snprintf(buf, sizeof(buf), "spawn (%.1f, %.1f, %.1f)", sp.x, sp.y, sp.z);
    Check("spawn sobre el asfalto", WorldOnRoad(sp.x, sp.z), buf);
    Check("spawn asentado en la superficie", fabsf(WorldHeightAt(sp.x, sp.z) + 0.5f - sp.y) < 0.01f, buf);

    bool wallOK = true;
    int wallHits = 0;
    for (int i = 8; i < n - 8; i += 16) {
        Vector3 p = WorldRoutePoint(i);
        Vector2 nrm;
        float pen;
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
        if (WorldWallHit(outside, 1.15f, &nrm, &pen)) {
            wallHits++;
            if (pen < 0.0f || pen > 2.5f) wallOK = false;
        } else {
            wallOK = false;
        }
    }
    snprintf(buf, sizeof(buf), "%d impactos de muro verificados", wallHits);
    Check("muro a 4.65 m del centro de via", wallOK && wallHits > 0, buf);

    int tris = WorldTriangleCount();
    snprintf(buf, sizeof(buf), "%d triangulos", tris);
    Check("presupuesto < 250k tris", tris > 25000 && tris < 250000, buf);

    Camera3D cam = { { 40.0f, 90.0f, -220.0f }, { 20.0f, 10.0f, 0.0f }, { 0, 1, 0 }, 50.0f, 0 };
    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode3D(cam);
    WorldDraw();
    EndMode3D();
    EndDrawing();
    TakeScreenshot("build/mundo_tile_hero.png");
    Image shot = LoadImage("build/mundo_tile_hero.png");
    ImageFlipVertical(&shot);
    ExportImage(shot, "build/mundo_tile_hero.png");
    UnloadImage(shot);
    printf("CAPTURA: build/mundo_tile_hero.png\n");

    WorldUnload();
    CloseWindow();
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
