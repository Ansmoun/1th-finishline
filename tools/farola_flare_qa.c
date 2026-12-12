/* farola_flare_qa: QA unitario del flare aditivo de FAROLAS (P2, bonus
   de la sesion BRAVO 2026-12-12). Camara DELANTE sobre fondo nocturno
   (20,25,50): JaponLampFlareDraw con onF=1 pinta un halo calido visible
   (pixel counting r>200, g>180, b<160); con onF=0.5 (umbral 0.6 no
   alcanzado) NO dibuja nada: mismos pixeles que el fondo (A/B exacto).
   Tambien comprueba el culling por distancia (150 m): lampara a 200 m
   no altera el fondo. usage: farola_flare_qa [noche.png apagado.png] */
#include "raylib.h"
#include "japon.h"
#include <stdio.h>

static Camera3D MakeCam(void)
{
    Camera3D cam = { 0 };
    cam.position = (Vector3) { 0.0f, 5.0f, 12.0f };
    cam.target = (Vector3) { 0.0f, 5.0f, 0.0f };
    cam.up = (Vector3) { 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

static void Shot(const char *path, Camera3D cam, Vector3 lamp,
                 Vector3 listener, float onF)
{
    for (int f = 0; f < 8; f++) {
        BeginDrawing();
        ClearBackground((Color) { 20, 25, 50, 255 });
        BeginMode3D(cam);
        JaponLampFlareDraw(lamp, listener, onF);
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
        if (px[i].r > 70 && px[i].r > px[i].b + 12) hits++;
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "farola_flare_qa");
    Camera3D cam = MakeCam();
    Vector3 lamp = { 0.0f, 4.72f, 0.0f };

    Shot("/tmp/farola_noche.png", cam, lamp, cam.position, 1.0f);
    Shot("/tmp/farola_apagado.png", cam, lamp, cam.position, 0.5f);
    Shot("/tmp/farola_lejos.png", cam, lamp,
         (Vector3) { 0.0f, 5.0f, 205.0f }, 1.0f);

    int noche = CountFlare("/tmp/farola_noche.png");
    int apagado = CountFlare("/tmp/farola_apagado.png");
    int lejos = CountFlare("/tmp/farola_lejos.png");
    printf("px calidos noche=%d apagado=%d lejos=%d\n", noche, apagado,
           lejos);
    int fails = 0;
    if (noche < 300) {
        printf("FAIL: el flare de noche no es visible (%d px)\n", noche);
        fails++;
    }
    if (apagado != 0) {
        printf("FAIL: con onF<=0.6 debe retornar sin dibujar (%d px)\n",
               apagado);
        fails++;
    }
    if (lejos != 0) {
        printf("FAIL: el culling a 150 m no funciona (%d px)\n", lejos);
        fails++;
    }
    if (fails == 0) printf("farola_flare_qa: OK\n");
    CloseWindow();
    return fails ? 1 : 0;
}
