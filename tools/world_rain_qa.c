/* world_rain_qa: QA de particulas de lluvia en el Mundo (M12, patron
   RainDraw de japon.c). Cuenta pixeles del color de gota (con el swap R/B
   del screenshot RLSW) con lluvia 0.9 vs seco. usage: world_rain_qa */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int CountDrops(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        /* gota real (188,205,230) alfa 0.39 sobre cielo (135,206,235) ->
         * real (156,206,232) -> almacenado (232,206,156) con swap R/B */
        if (abs(px[i].r - 233) < 9 && abs(px[i].g - 205) < 9 &&
            abs(px[i].b - 155) < 9)
            hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

static void Shot(const char *path, Camera3D cam, float hours, float rain)
{
    JaponSetTimeOfDay(hours);
    JaponSetRain(rain);
    TrackSetListener(cam.position); /* siembra/tick de gotas con el nivel ya fijado */
    for (int f = 0; f < 30; f++) {
        BeginDrawing();
        ClearBackground((Color){ 135, 206, 235, 255 });
        BeginMode3D(cam);
        TrackDraw();
        EndMode3D();
        EndDrawing();
    }
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
}

int main(int argc, char **argv)
{
    const char *fSeco = (argc > 1) ? argv[1] : "/tmp/r_seco.png";
    const char *fLluvia = (argc > 2) ? argv[2] : "/tmp/r_lluvia.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "world_rain_qa");

    TrackSelect(2);
    int n = WorldRouteCount();
    Vector3 p = WorldRoutePoint(n / 8);
    Vector3 q = WorldRoutePoint(n / 8 + 20);
    Vector3 up = { 0.0f, 1.0f, 0.0f };
    Camera3D cam = { 0 };
    cam.position = (Vector3){ p.x, p.y + 3.5f, p.z };
    cam.target = (Vector3){ q.x, q.y + 0.5f, q.z };
    cam.up = up;
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    TrackSetListener(p);

    Shot(fSeco, cam, 12.0f, 0.0f);
    Shot(fLluvia, cam, 12.0f, 0.9f);

    int seco = CountDrops(fSeco);
    int lluvia = CountDrops(fLluvia);
    printf("pixeles de gota: seco=%d lluvia=%d\n", seco, lluvia);

    int fails = 0;
    bool ok = lluvia > 200 && lluvia > seco * 4;
    printf("%s: particulas de lluvia visibles (lluvia>200 y >=4x seco)\n",
           ok ? "OK  " : "FAIL");
    if (!ok) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
