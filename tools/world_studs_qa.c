/* world_studs_qa: QA de reflectantes de linea central en el Mundo (B7,
   patron StudsDraw de japon.c). Cuenta pixeles ambar (con el swap R/B del
   screenshot RLSW) de noche vs dia. usage: world_studs_qa */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int CountStuds(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        /* ambar real (255,150,60) atenuado ~25% por el pipeline de RLSW
         * -> real renderizado ~ (190,110,40) -> almacenado (40,110,190) */
        if (px[i].r > 25 && px[i].r < 75 && px[i].g > 90 && px[i].g < 145 &&
            px[i].b > 160 && px[i].b < 220)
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
    TrackSetListener(cam.position);
    for (int f = 0; f < 24; f++) {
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
    const char *fDia = (argc > 1) ? argv[1] : "/tmp/s_dia.png";
    const char *fNoche = (argc > 2) ? argv[2] : "/tmp/s_noche.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "world_studs_qa");

    TrackSelect(2);
    int n = WorldRouteCount();
    Vector3 p = WorldRoutePoint(n / 8);
    Vector3 q = WorldRoutePoint(n / 8 + 8);
    Vector3 up = { 0.0f, 1.0f, 0.0f };
    Camera3D cam = { 0 };
    cam.position = (Vector3){ p.x, p.y + 2.5f, p.z };
    cam.target = (Vector3){ q.x, q.y + 0.1f, q.z };
    cam.up = up;
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    Shot(fDia, cam, 12.0f, 0.0f);
    Shot(fNoche, cam, 22.0f, 0.0f);

    int dia = CountStuds(fDia);
    int noche = CountStuds(fNoche);
    printf("pixeles ambar (reflectantes): dia=%d noche=%d\n", dia, noche);

    int fails = 0;
    bool ok = noche > 15 && noche > dia * 4;
    printf("%s: reflectantes visibles de noche (noche>15 y >=4x dia)\n",
           ok ? "OK  " : "FAIL");
    if (!ok) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
