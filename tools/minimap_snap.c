/* Captura de QA del minimapa de japon (A9: ruta + POIs + leyenda).
 * Uso: ./minimap_snap <nombre_base> [w h]
 * Genera build/<nombre_base>.png (RLSW intercambia R/B). */
#include "japon.h"
#include "japon_debug.h"
#include "pois.h"
#include "track.h"
#include "raylib.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    const char *base = (argc > 1) ? argv[1] : "minimap";
    int w = (argc > 2) ? atoi(argv[2]) : 960;
    int h = (argc > 3) ? atoi(argv[3]) : 540;
    int frac = (argc > 4) ? atoi(argv[4]) : 3;
    InitWindow(w, h, "minimap_snap");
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
    TrackSelect(3);
    printf("pista=%s pois=%d ruta=%d\n", TrackName(TrackCurrent()),
           PoisCount(), JaponRouteCount());
    Vector3 player = JaponRoutePoint(JaponRouteCount() / (frac > 0 ? frac : 3));
    printf("jugador=(%.1f,%.1f) u=%.3f v=%.3f winX=[%.0f,%.0f] winZ=[%.0f,%.0f]\n",
           player.x, player.z,
           (player.x - JPN_WIN_X0) / JPN_WIN_SIZE, (player.z - JPN_WIN_Z0) / JPN_WIN_SIZE,
           JPN_WIN_X0, JPN_WIN_X0 + JPN_WIN_SIZE, JPN_WIN_Z0, JPN_WIN_Z0 + JPN_WIN_SIZE);
    /* verificacion C8: rumbo y delta rotado a +200 m (debe ser ry<0: la
     * ruta proxima sale hacia ARRIBA del triangulo) */
    {
        float dist = -1.0f;
        float u = JaponProgressAt(player.x, player.z, &dist);
        int n = JaponRouteCount();
        int i0 = (int)(u * (float)(n - 2));
        Vector3 a = JaponRoutePoint(i0);
        Vector3 b = JaponRoutePoint(i0 + 2);
        float phi = atan2f(b.x - a.x, b.z - a.z) + 3.14159f;
        float cs = cosf(phi), sn = sinf(phi);
        Vector3 h = JaponRoutePoint(i0 + 100);
        float dx = h.x - player.x, dz = h.z - player.z;
        printf("VERIF: u=%.3f i0=%d phi=%.2f deg=%.1f  +200m rotado "
               "(rx=%.0f, ry=%.0f)\n",
               u, i0, phi, phi * 57.2958f,
               dx * cs - dz * sn, dx * sn + dz * cs);
    }
    for (int i = 0; i < 10; i++) {
        BeginDrawing();
        ClearBackground(BLACK);
        JaponDebugMinimapDraw(player);
        EndDrawing();
    }
    char path[256];
    snprintf(path, sizeof(path), "build/%s.png", base);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    printf("CAPTURA: %s\n", path);
    JaponDebugUnload();
    JaponUnload();
    CloseWindow();
    return 0;
}
