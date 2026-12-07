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
#include <stdlib.h>

int main(int argc, char **argv)
{
    const char *base = (argc > 1) ? argv[1] : "minimap";
    int w = (argc > 2) ? atoi(argv[2]) : 960;
    int h = (argc > 3) ? atoi(argv[3]) : 540;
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
    Vector3 player = JaponRoutePoint(JaponRouteCount() / 3);
    printf("jugador=(%.1f,%.1f) u=%.3f v=%.3f winX=[%.0f,%.0f] winZ=[%.0f,%.0f]\n",
           player.x, player.z,
           (player.x - JPN_WIN_X0) / JPN_WIN_SIZE, (player.z - JPN_WIN_Z0) / JPN_WIN_SIZE,
           JPN_WIN_X0, JPN_WIN_X0 + JPN_WIN_SIZE, JPN_WIN_Z0, JPN_WIN_Z0 + JPN_WIN_SIZE);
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
