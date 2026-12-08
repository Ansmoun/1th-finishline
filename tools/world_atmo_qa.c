/* world_atmo_qa: QA de hora+lluvia perceptibles en el Mundo (M5/M12 via
   JaponSkyPalette aplicado como tinte de material en WorldDraw). Renderiza
   3 tomas (dia 12h, noche 22h, dia con lluvia 0.9) y compara brillo medio
   numericamente. usage: world_atmo_qa [dia.png noche.png lluvia.png] */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* brillo medio de la mitad INFERIOR (terreno; el cielo lo fija main.c y
   queda constante en todas las tomas) */
static float MeanBrightness(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1.0f;
    Color *px = LoadImageColors(img);
    int w = img.width, h = img.height;
    int y0 = (int)(h * 0.55f);
    double sum = 0.0;
    int n = 0;
    for (int y = y0; y < h; y++)
        for (int x = 0; x < w; x++) {
            Color c = px[y * w + x];
            sum += (c.r * 0.299 + c.g * 0.587 + c.b * 0.114);
            n++;
        }
    UnloadImageColors(px);
    UnloadImage(img);
    return (float)(sum / n);
}

static void Shot(const char *path, Camera3D cam)
{
    /* drena el rehornedo por presupuesto (3 unidades/frame, 45 unidades) */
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
    const char *fDia = (argc > 1) ? argv[1] : "/tmp/w_dia.png";
    const char *fNoche = (argc > 2) ? argv[2] : "/tmp/w_noche.png";
    const char *fLluvia = (argc > 3) ? argv[3] : "/tmp/w_lluvia.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "world_atmo_qa");

    TrackSelect(2);
    TrackBuild();

    int n = WorldRouteCount();
    Vector3 p = WorldRoutePoint(n / 8);
    Vector3 q = WorldRoutePoint(n / 8 + 20);
    Vector3 up = { 0.0f, 1.0f, 0.0f };
    Camera3D cam = { 0 };
    cam.position = (Vector3){ p.x, p.y + 6.0f, p.z };
    cam.target = (Vector3){ q.x, q.y + 1.0f, q.z };
    cam.up = up;
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    TrackSetListener(p);

    JaponSetRainAuto(false);
    JaponSetRain(0.0f);

    JaponSetTimeOfDay(12.0f);
    Shot(fDia, cam);
    JaponSetTimeOfDay(22.0f);
    Shot(fNoche, cam);
    JaponSetTimeOfDay(12.0f);
    JaponSetRain(0.9f);
    Shot(fLluvia, cam);

    float bDia = MeanBrightness(fDia);
    float bNoche = MeanBrightness(fNoche);
    float bLluvia = MeanBrightness(fLluvia);
    printf("brillo medio: dia=%.1f noche=%.1f lluvia=%.1f\n", bDia, bNoche,
           bLluvia);

    int fails = 0;
    bool okNoche = bNoche < bDia * 0.75f;
    bool okLluvia = bLluvia < bDia * 0.92f && bLluvia > bNoche;
    printf("%s: noche perceptible (noche < 0.75*dia)\n", okNoche ? "OK  " : "FAIL");
    printf("%s: lluvia perceptible (0.92*dia > lluvia > noche)\n",
           okLluvia ? "OK  " : "FAIL");
    if (!okNoche) fails++;
    if (!okLluvia) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
