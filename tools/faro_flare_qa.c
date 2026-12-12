/* faro_flare_qa: QA unitario del flare aditivo de faros (Hito 6, rec. 2
   de INVEST-ATMOSFERA). Camara DELANTE sobre cielo azul, SIN coche:
   CarFlaresDraw con nightF=1 pinta 2 discos calidos; con nightF=0 retorna
   sin dibujar (mismos pixeles que el fondo). Fondo NOCTURNO (20,25,50):
   los flares solo se ven de noche sobre cielo oscuro. Cuenta pixeles
   calidos (r>200, g>200, b<215): el fondo no cuenta. usage:
   faro_flare_qa [dia.png noche.png] */
#include "raylib.h"
#include "car.h"
#include <stdio.h>
#include <string.h>

static void Shot(const char *path, Camera3D cam, Car *car, float nightF)
{
    for (int f = 0; f < 8; f++) {
        BeginDrawing();
        ClearBackground((Color){ 20, 25, 50, 255 });
        BeginMode3D(cam);
        CarFlaresDraw(car, nightF, cam);
        EndMode3D();
        EndDrawing();
    }
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
}

static int CountFlare(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++)
        if (px[i].r > 200 && px[i].g > 140 && px[i].b < 150) hits++;
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

int main(int argc, char **argv)
{
    const char *fDia = (argc > 1) ? argv[1] : "/tmp/fl_dia.png";
    const char *fNoche = (argc > 2) ? argv[2] : "/tmp/fl_noche.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "faro_flare_qa");

    Car car;
    memset(&car, 0, sizeof(car));
    car.position = (Vector3){ 0.0f, 0.5f, 0.0f };
    car.yaw = 0.0f;

    Camera3D cam = { 0 };
    cam.position = (Vector3){ 0.0f, 1.2f, -7.0f };
    cam.target = (Vector3){ 0.0f, 0.4f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 55.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    Shot(fDia, cam, &car, 0.0f);
    Shot(fNoche, cam, &car, 1.0f);

    int dia = CountFlare(fDia);
    int noche = CountFlare(fNoche);
    int ok = (dia == 0 && noche > 40);
    printf("%s: flare faros dia=%d noche=%d (delta=%+d)\n",
           ok ? "OK  " : "FAIL", dia, noche, noche - dia);
    CloseWindow();
    return ok ? 0 : 1;
}
