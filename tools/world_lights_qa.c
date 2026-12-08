/* world_lights_qa: QA de faros/pilotos del trafico NPC del Mundo (M10).
   Cuenta pixeles calidos (faros) y rojos (pilotos) de una toma nocturna
   frente a un coche NPC vs la misma toma de dia. usage: world_lights_qa */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { int warm; int red; } Counts;

/* el screenshot de RLSW viene con R y B intercambiados (cielo
 * (135,206,235) se guarda como (235,206,135)); las constantes comparan
 * el valor ALMACENADO ya con el swap aplicado */
static Counts CountLights(const char *path)
{
    Counts c = { 0, 0 };
    Image img = LoadImage(path);
    if (img.data == NULL) return c;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height;
    for (int i = 0; i < n; i++) {
        /* faro real (255,244,200) -> almacenado (200,244,255) */
        if (px[i].r < 230 && px[i].r > 150 && px[i].g > 200 &&
            px[i].b > 230)
            c.warm++;
        /* piloto real (255,46,32) -> almacenado (32,46,255) */
        if (px[i].r < 90 && px[i].g < 110 && px[i].b > 200) c.red++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return c;
}

static void Shot(const char *path, Camera3D cam, float hours, float rain)
{
    JaponSetTimeOfDay(hours);
    JaponSetRain(rain);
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
    const char *fDia = (argc > 1) ? argv[1] : "/tmp/l_dia.png";
    const char *fNoche = (argc > 2) ? argv[2] : "/tmp/l_noche.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "world_lights_qa");

    TrackSelect(2);
    WorldTrafficSetEnabled(true);
    WorldTrafficSetDensity(1.0f);

    int n = WorldRouteCount();
    Vector3 p = WorldRoutePoint(n / 8);
    TrackSetListener(p);
    for (int f = 0; f < 30; f++) WorldTrafficTick(1.0f / 60.0f);

    Vector3 p0 = WorldTrafficPos(0);
    for (int f = 0; f < 60; f++) WorldTrafficTick(1.0f / 60.0f);
    Vector3 c = WorldTrafficPos(0);
    float dx = c.x - p0.x, dz = c.z - p0.z;
    float dl = sqrtf(dx * dx + dz * dz);
    if (dl < 1e-4f) { dx = 0.0f; dz = 1.0f; dl = 1.0f; }
    dx /= dl; dz /= dl; /* rumbo real del coche (muestreo de movimiento) */
    Vector3 up = { 0.0f, 1.0f, 0.0f };
    Camera3D cam = { 0 };
    cam.position = (Vector3){ c.x - dx * 12.0f, c.y + 2.2f, c.z - dz * 12.0f };
    cam.target = (Vector3){ c.x + dx * 3.0f, c.y + 0.6f, c.z + dz * 3.0f };
    cam.up = up;
    cam.fovy = 55.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    TrackSetListener(c);

    Shot(fDia, cam, 12.0f, 0.0f);
    Shot(fNoche, cam, 22.0f, 0.0f);

    /* toma frontal para los faros (camara delante del coche, mirando a el) */
    Camera3D camF = { 0 };
    camF.position = (Vector3){ c.x + dx * 12.0f, c.y + 2.2f, c.z + dz * 12.0f };
    camF.target = (Vector3){ c.x - dx * 3.0f, c.y + 0.6f, c.z - dz * 3.0f };
    camF.up = up;
    camF.fovy = 55.0f;
    camF.projection = CAMERA_PERSPECTIVE;
    TrackSetListener(c);
    Shot("/tmp/l_frente_dia.png", camF, 12.0f, 0.0f);
    Shot("/tmp/l_frente_noche.png", camF, 22.0f, 0.0f);

    Counts dia = CountLights(fDia);
    Counts noche = CountLights(fNoche);
    Counts frDia = CountLights("/tmp/l_frente_dia.png");
    Counts frNoche = CountLights("/tmp/l_frente_noche.png");
    printf("pilotos (trasera): dia=%d noche=%d | faros (frontal): dia=%d noche=%d\n",
           dia.red, noche.red, frDia.warm, frNoche.warm);

    int fails = 0;
    bool okNoche = noche.red > 50 && frNoche.warm > 50;
    bool okDia = dia.red == 0 && frDia.warm == 0;
    printf("%s: pilotos+faros visibles de noche\n", okNoche ? "OK  " : "FAIL");
    printf("%s: apagados de dia\n", okDia ? "OK  " : "FAIL");
    if (!okNoche) fails++;
    if (!okDia) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
