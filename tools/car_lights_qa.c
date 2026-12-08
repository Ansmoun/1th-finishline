/* car_lights_qa: QA de las luces del jugador (B8/#30). Antes CarDraw
   llamaba CarLightsDraw con nightF=0 fijo: sistema implementado pero
   invisible (patron del FEEDBACK 2026-12-08). Verifica con CarDraw real
   que de noche aparecen pilotos/charcos de faros y que con freno los
   pilotos brillan mas. Cuenta pixeles rojos con el swap R/B del
   screenshot RLSW. usage: car_lights_qa <dia.png> <noche.png> <freno.png> */
#include "raylib.h"
#include "car.h"
#include "japon.h"
#include <stdio.h>
#include <string.h>

static void Shot(const char *path, Camera3D cam, Car *car, float hours,
                 float brake)
{
    JaponSetTimeOfDay(hours);
    car->brakeInput = brake;
    car->reversing = false;
    for (int f = 0; f < 24; f++) {
        BeginDrawing();
        ClearBackground((Color){ 135, 206, 235, 255 });
        BeginMode3D(cam);
        CarDraw(car);
        EndMode3D();
        EndDrawing();
    }
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
}

/* pilotos de noche (190,32,24) -> almacenado (24,32,190); excluye el
   cuerpo debug (0,0,255) y los pilotos apagados de dia (20,26,120) */
static int CountRed(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        if (px[i].b > 150 && px[i].b < 236 && px[i].r > 4 &&
            px[i].r < 46 && px[i].g > 14 && px[i].g < 56)
            hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

/* freno de dia (255,64,44) -> almacenado (44,64,255) */
static int CountBrake(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        if (px[i].b > 240 && px[i].r > 19 && px[i].r < 71 &&
            px[i].g > 39 && px[i].g < 91)
            hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

int main(int argc, char **argv)
{
    const char *fDia = (argc > 1) ? argv[1] : "/tmp/c_dia.png";
    const char *fNoche = (argc > 2) ? argv[2] : "/tmp/c_noche.png";
    const char *fFreno = (argc > 3) ? argv[3] : "/tmp/c_freno.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "car_lights_qa");

    Car car;
    memset(&car, 0, sizeof(car));
    car.position = (Vector3){ 0.0f, 0.5f, 0.0f };
    car.yaw = 0.0f;
    car.brakeInput = 0.0f;
    car.reversing = false;

    Vector3 up = { 0.0f, 1.0f, 0.0f };
    /* camara DETRAS del coche (pilotos miran a +z local): ven las luces */
    Camera3D cam = { 0 };
    cam.position = (Vector3){ 0.0f, 1.6f, 8.0f };
    cam.target = (Vector3){ 0.0f, 0.5f, 0.0f };
    cam.up = up;
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    Shot(fDia, cam, &car, 12.0f, 0.0f);
    Shot(fNoche, cam, &car, 22.0f, 0.0f);
    Shot(fFreno, cam, &car, 12.0f, 1.0f);

    int dia = CountRed(fDia);
    int noche = CountRed(fNoche);
    int freno = CountBrake(fFreno);
    printf("pixeles pilotos: dia=%d noche=%d | freno-dia=%d\n",
           dia, noche, freno);

    int fails = 0;
    bool okNoche = noche > 8 && noche > dia * 2;
    bool okFreno = freno > 8 && freno > dia * 2;
    printf("%s: pilotos visibles de noche (>8 px y >=2x dia)\n",
           okNoche ? "OK  " : "FAIL");
    printf("%s: pilotos de freno brillan de dia (>8 px y >=2x dia)\n",
           okFreno ? "OK  " : "FAIL");
    if (!okNoche) fails++;
    if (!okFreno) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    CloseWindow();
    return fails == 0 ? 0 : 1;
}
