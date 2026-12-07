/* Captura de QA visual del mundo japon (headless, RLSW).
 * Uso: ./captura_japon <nombre_base> <hora 0-24> [lluvia 0-1]
 * Genera build/<nombre_base>_town.png, _town2.png y _touge.png.
 * (el renderer software del sandbox intercambia R/B: leer con swap) */
#include "japon.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void Shot(const char *base, const char *suf, Camera3D cam, Vector3 lis)
{
    JaponSetListener(lis);
    /* el horneado de chunks es progresivo: calentar antes de capturar */
    int warm = 90;
    {
        const char *we = getenv("JPN_WARM");
        if (we) warm = atoi(we);
    }
    for (int w = 0; w < warm; w++) {
        BeginDrawing();
        ClearBackground(JaponGetSkyColor());
        BeginMode3D(cam);
        JaponDraw();
        EndMode3D();
        EndDrawing();
    }
    BeginDrawing();
    ClearBackground(JaponGetSkyColor());
    BeginMode3D(cam);
    JaponDraw();
    EndMode3D();
    EndDrawing();
    char path[256];
    snprintf(path, sizeof(path), "build/%s_%s.png", base, suf);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    printf("CAPTURA: %s\n", path);
}

static void CamAt(Camera3D *cam, Vector3 p, Vector3 q)
{
    float yaw = atan2f(q.x - p.x, q.z - p.z);
    cam->position = (Vector3) { p.x - sinf(yaw) * 13.0f, p.y + 4.6f,
                                p.z - cosf(yaw) * 13.0f };
    cam->target = (Vector3) { p.x + sinf(yaw) * 34.0f, p.y + 1.6f,
                              p.z + cosf(yaw) * 34.0f };
}

int main(int argc, char **argv)
{
    const char *base = (argc > 1) ? argv[1] : "qa";
    float hours = (argc > 2) ? (float)atof(argv[2]) : 21.5f;
    float rain = (argc > 3) ? (float)atof(argv[3]) : -1.0f;
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(960, 540, "captura_japon");
    SetTargetFPS(60);
    if (!JaponLoadData()) {
        printf("FAIL: JaponLoadData\n");
        CloseWindow();
        return 1;
    }
    if (!JaponBuild()) {
        printf("FAIL: JaponBuild\n");
        JaponDataUnload();
        CloseWindow();
        return 1;
    }
    float dd = (argc > 6) ? (float)atof(argv[6]) : 1400.0f;
    JaponSetDrawDistance(dd);
    JaponSetTimeOfDay(hours);
    if (rain >= 0.0f) JaponSetRain(rain);
    int n = JaponRouteCount();
    printf("ruta %.1f km | %d puntos | hora %.1f | lluvia %.2f\n",
           JaponRoadLength() / 1000.0f, n, hours, (rain >= 0.0f) ? rain : 0.0f);
    if (n < 16) {
        printf("FAIL: ruta vacia\n");
        JaponUnload();
        CloseWindow();
        return 1;
    }
    if (argc > 4 && strcmp(argv[4], "punto") == 0) {
        Vector3 p = JaponRespawnNearest((float)atof(argv[5]),
                                        (float)atof(argv[5]), NULL);
        Vector3 q = JaponRespawnNearest(p.x + 16.0f, p.z + 16.0f, NULL);
        Camera3D c2 = { 0 };
        c2.fovy = 62.0f;
        c2.projection = CAMERA_PERSPECTIVE;
        c2.up = (Vector3) { 0, 1, 0 };
        CamAt(&c2, p, q);
        Shot(base, (argc > 7) ? argv[7] : "punto", c2, p);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }

    Camera3D cam = { 0 };
    cam.fovy = 62.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.up = (Vector3) { 0, 1, 0 };
    /* modo farola: captura a pie de una farola real (QA charcos de luz) */
    if (argc > 4 && strcmp(argv[4], "lampara") == 0) {
        int li = -1;
        for (int i = 0; i < JaponFurnitureCount(); i++) {
            int k = 0;
            JaponFurniturePos(i, &k);
            if (k != 0) continue;
            li = i;
            break;
        }
        if (li < 0) {
            printf("FAIL: sin farolas\n");
            JaponUnload();
            CloseWindow();
            return 1;
        }
        int kd = 0;
        Vector3 lp = JaponFurniturePos(li, &kd);
        Vector3 q2 = JaponRespawnNearest(lp.x + 30.0f, lp.z + 30.0f, NULL);
        Camera3D c3 = { 0 };
        c3.fovy = 62.0f;
        c3.projection = CAMERA_PERSPECTIVE;
        c3.up = (Vector3) { 0, 1, 0 };
        CamAt(&c3, lp, q2);
        Shot(base, "lampara", c3, lp);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    const float twc[2][2] = { { 4901.67f, 9626.65f }, { 479.09f, 20714.73f } };
    const char *suf[2] = { "town", "town2" };
    for (int t = 0; t < 2; t++) {
        int bi = 0;
        float bd = 1e18f;
        for (int i = 0; i < n; i += 4) {
            Vector3 p = JaponRoutePoint(i);
            float dx = p.x - twc[t][0], dz = p.z - twc[t][1];
            float d2 = dx * dx + dz * dz;
            if (d2 < bd) { bd = d2; bi = i; }
        }
        Vector3 p = JaponRoutePoint(bi);
        Vector3 q = JaponRoutePoint((bi + 2 < n) ? bi + 2 : 0);
        CamAt(&cam, p, q);
        Shot(base, suf[t], cam, p);
    }
    int ti = 0;
    float bAlt = -1e9f;
    for (int i = 0; i < n; i += 4) {
        Vector3 p = JaponRoutePoint(i);
        float dT1 = fabsf(p.x - twc[0][0]) + fabsf(p.z - twc[0][1]);
        float dT2 = fabsf(p.x - twc[1][0]) + fabsf(p.z - twc[1][1]);
        if (dT1 < 900.0f || dT2 < 1700.0f) continue;
        if (p.y > bAlt) { bAlt = p.y; ti = i; }
    }
    Vector3 p = JaponRoutePoint(ti);
    Vector3 q = JaponRoutePoint((ti + 2 < n) ? ti + 2 : 0);
    CamAt(&cam, p, q);
    printf("touge: %.1f %.1f alt %.1f m\n", p.x, p.z, p.y);
    Shot(base, "touge", cam, p);

    printf("arboles3d=%d\n", JaponTree3DCount());
    JaponUnload();
    CloseWindow();
    printf("captura_japon OK\n");
    return 0;
}
