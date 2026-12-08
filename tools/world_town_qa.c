/* world_town_qa: QA del pueblo del pie del Mundo (C4 fase 2, patron
   FurnitureBuild de japon.c:3504). A/B visual: tejados y muros del
   pueblo visibles desde la carretera en el valle vs un tramo de
   montana de control (mismo pipeline, misma distancia). Cuenta pixeles
   de tejado teja (150,72,58)->almacenado (58,72,150) y tejado gris
   (74,70,76)->(76,70,74) con el swap R/B del screenshot RLSW.
   usage: world_town_qa <pueblo.png> <montana.png> */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include <math.h>
#include <stdio.h>

static int CountRoofs(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        /* ventanas medidas empiricamente: tejado teja (150,72,58)
         * -> almacenado (58,72,150); muro estuco (222,214,198) con
         * niebla -> (166,183,192); tejado oscuro -> (49,54,57) */
        bool teja = px[i].r > 46 && px[i].r < 70 && px[i].g > 60 &&
                    px[i].g < 84 && px[i].b > 138 && px[i].b < 162;
        bool estuco = px[i].r > 150 && px[i].r < 182 && px[i].g > 168 &&
                      px[i].g < 198 && px[i].b > 178 && px[i].b < 206;
        bool oscuro = px[i].r > 43 && px[i].r < 55 && px[i].g > 48 &&
                      px[i].g < 60 && px[i].b > 51 && px[i].b < 63;
        if (teja || estuco || oscuro) hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

static void Shot(const char *path, Camera3D cam)
{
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
    const char *fPueblo = (argc > 1) ? argv[1] :
                          "docs/verificacion/mundo/pueblo.png";
    const char *fControl = (argc > 2) ? argv[2] :
                           "docs/verificacion/mundo/pueblo_control.png";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 360, "world_town_qa");
    JaponSetTimeOfDay(12.0f);
    JaponSetRain(0.0f);

    TrackSelect(2);
    int n = WorldRouteCount();
    Vector3 up = { 0.0f, 1.0f, 0.0f };

    /* pueblo: el valle es el segmento de menor altitud (inicio de la
     * ruta); camara en la via mirando a las casas del primer tramo */
    Vector3 tp = WorldRoutePoint(16);
    Vector3 tq = WorldRoutePoint(30);
    Camera3D cam = { 0 };
    cam.position = (Vector3){ tp.x, tp.y + 2.5f, tp.z };
    cam.target = (Vector3){ tq.x, tq.y + 1.2f, tq.z };
    cam.up = up;
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    TrackSetListener(tp);
    Shot(fPueblo, cam);

    /* control: tramo de montana (mitad de la ruta, altura alta) */
    Vector3 mp = WorldRoutePoint(n / 2);
    Vector3 mq = WorldRoutePoint(n / 2 + 14);
    cam.position = (Vector3){ mp.x, mp.y + 2.5f, mp.z };
    cam.target = (Vector3){ mq.x, mq.y + 1.2f, mq.z };
    TrackSetListener(mp);
    Shot(fControl, cam);

    int pueblo = CountRoofs(fPueblo);
    int control = CountRoofs(fControl);
    printf("pixeles de tejado: pueblo=%d control-montana=%d\n",
           pueblo, control);

    int fails = 0;
    bool ok = pueblo > 40 && pueblo > control * 3;
    printf("%s: pueblo del pie visible desde la via (>40 px y >=3x control)\n",
           ok ? "OK  " : "FAIL");
    if (!ok) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
