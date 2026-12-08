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
#include <string.h>

int main(int argc, char **argv)
{
    const char *base = (argc > 1) ? argv[1] : "minimap";
    int w = (argc > 2) ? atoi(argv[2]) : 960;
    int h = (argc > 3) ? atoi(argv[3]) : 540;
    int frac = (argc > 4) ? atoi(argv[4]) : 3;
    float uArg = (argc > 4 && strchr(argv[4], '.') != NULL) ? (float)atof(argv[4]) : -1.0f;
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
    int idxPlayer = (uArg >= 0.0f && uArg < 1.0f)
                        ? (int)(uArg * (float)(JaponRouteCount() - 1))
                        : JaponRouteCount() / (frac > 0 ? frac : 3);
    Vector3 player = JaponRoutePoint(idxPlayer);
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
        /* replica del GPS de curva de MinimapCurveGps (mismas constantes):
         * imprime el radio del mejor pico en la ventana de 500 m para
         * verificar la severidad (r < 55 m -> rojo semantico) */
        {
            int win = 10;
            int hi = i0 + (int)(500.0f / 2.0f);
            if (hi >= n - win - 1) hi = n - win - 2;
            float bestK = 0.0f;
            for (int i = i0 + win; i <= hi; i++) {
                Vector3 p0 = JaponRoutePoint(i - win);
                Vector3 p1 = JaponRoutePoint(i);
                Vector3 p2 = JaponRoutePoint(i + win);
                float ax = p1.x - p0.x, az = p1.z - p0.z;
                float bx = p2.x - p1.x, bz = p2.z - p1.z;
                float cross = ax * bz - az * bx;
                float l1 = sqrtf(ax * ax + az * az);
                float l2 = sqrtf(bx * bx + bz * bz);
                if (l1 < 1e-4f || l2 < 1e-4f) continue;
                float k = 2.0f * fabsf(cross) / (l1 * l2 * (l1 + l2));
                if (k > bestK) bestK = k;
            }
            if (bestK > 0.0f)
                printf("GPS: r=%.1f m (k=%.4f) severidad=%s\n",
                       1.0f / bestK, bestK,
                       (1.0f / bestK < 55.0f) ? "ROJO" : "acento");
        }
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
