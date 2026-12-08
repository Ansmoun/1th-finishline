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

/* piezas M11 de detalle: metal de basura (74,80,88)->(88,80,74), marco
   rojo (150,52,44)->(44,52,150), marco azul (44,74,118)->(118,74,44),
   banco de marquesina (118,96,78)->(78,96,118) */
static int CountExtras(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        bool metal = px[i].r > 76 && px[i].r < 100 && px[i].g > 68 &&
                     px[i].g < 92 && px[i].b > 60 && px[i].b < 86 &&
                     px[i].r > px[i].g && px[i].g > px[i].b;
        bool marcoR = px[i].r > 32 && px[i].r < 58 && px[i].g > 40 &&
                      px[i].g < 64 && px[i].b > 136 && px[i].b < 164;
        bool marcoB = px[i].r > 104 && px[i].r < 132 && px[i].g > 62 &&
                      px[i].g < 86 && px[i].b > 32 && px[i].b < 58;
        bool banco = px[i].r > 66 && px[i].r < 90 && px[i].g > 84 &&
                     px[i].g < 108 && px[i].b > 106 && px[i].b < 130;
        if (metal || marcoR || marcoB || banco) hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

/* ventanas calidas de noche: (255,214,130) -> almacenado (130,214,255) */
static int CountWin(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        if (px[i].r > 104 && px[i].r < 156 && px[i].g > 189 &&
            px[i].g < 239 && px[i].b > 229)
            hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

int main(int argc, char **argv)
{
    const char *fPueblo = (argc > 1) ? argv[1] :
                          "docs/verificacion/mundo/pueblo.png";
    const char *fControl = (argc > 2) ? argv[2] :
                           "docs/verificacion/mundo/pueblo_control.png";
    const char *fNoche = (argc > 3) ? argv[3] :
                         "docs/verificacion/mundo/pueblo_noche.png";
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
    int extras = CountExtras(fPueblo);
    int extrasCtrl = CountExtras(fControl);
    printf("piezas M11 (metal/marco/banco): pueblo=%d control=%d\n",
           extras, extrasCtrl);

    /* noche: ventanas del pueblo iluminadas; camara en la via alineada
     * a la casa k=1 (a 12-16 m) mirando a las ventanas a 1.35 m */
    JaponSetTimeOfDay(22.0f);
    int hn = WorldTownHouseCount();
    Vector3 hp1 = { 0 };
    for (int k = 0; k <= hn; k++) {
        Vector3 cand = WorldTownHousePos(k);
        if (cand.x != 0.0f || cand.z != 0.0f) { hp1 = cand; break; }
    }
    int bi = 0;
    float bd = 1e9f;
    for (int i = 0; i < n; i++) {
        Vector3 rp = WorldRoutePoint(i);
        float dx = rp.x - hp1.x, dz = rp.z - hp1.z;
        float d2 = dx * dx + dz * dz;
        if (d2 < bd) { bd = d2; bi = i; }
    }
    Vector3 bp = WorldRoutePoint(bi);
    cam.position = (Vector3){ bp.x, bp.y + 2.5f, bp.z };
    cam.target = (Vector3){ hp1.x, hp1.y + 1.35f, hp1.z };
    TrackSetListener(bp);
    Shot(fNoche, cam);
    printf("casas=%d casa k=0 (%.1f,%.1f,%.1f) via i=%d a %.1f m\n", hn,
           hp1.x, hp1.y, hp1.z, bi, sqrtf(bd));
    int winDia = CountWin(fPueblo);
    int winNoche = CountWin(fNoche);
    printf("ventanas calidas: dia=%d noche=%d\n", winDia, winNoche);

    int fails = 0;
    bool ok = pueblo > 40 && pueblo > control * 3;
    printf("%s: pueblo del pie visible desde la via (>40 px y >=3x control)\n",
           ok ? "OK  " : "FAIL");
    if (!ok) fails++;
    bool okExtra = extras > 8 && extras > extrasCtrl * 3;
    printf("%s: detalle urbano M11 visible (>8 px y >=3x control)\n",
           okExtra ? "OK  " : "FAIL");
    if (!okExtra) fails++;
    bool okWin = winNoche > 20 && winNoche > winDia * 3;
    printf("%s: ventanas del pueblo iluminadas de noche (>20 px y >=3x dia)\n",
           okWin ? "OK  " : "FAIL");
    if (!okWin) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
