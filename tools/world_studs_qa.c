/* world_studs_qa: QA de reflectantes de linea central (B7) y glow de
   farolas (M10) en el Mundo, patrones StudsDraw y LampGlowDraw de japon.c.
   Cuenta pixeles ambar (reflectantes) y calidos (bulbo + charco) con el
   swap R/B del screenshot RLSW, de noche vs dia, con la camara colocada
   en el emplazamiento de una farola conocida. usage: world_studs_qa */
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

/* bulbo calido (255,240,190): medido empiricamente (190,240,255) sin
   atenuar y (142,179,190) atenuado segun distancia */
static int CountBulb(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        if (px[i].r > 174 && px[i].r < 206 && px[i].g > 224 &&
            px[i].g < 251 && px[i].b > 239)
            hits++;
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

/* charco de luz: medido empiricamente (74-76,103,122-123) y nucleo
   (116,130,147): pool (255,208,128) alfa ~0.42 sobre via nocturna */
static int CountGlow(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++) {
        if (px[i].r > 59 && px[i].r < 91 && px[i].g > 91 &&
            px[i].g < 116 && px[i].b > 109 && px[i].b < 136)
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
    /* emplazamiento de la 2a farola (s ~ 105, lado -1, misma logica
     * determinista que BuildPostsMesh/WLampGlowDraw de world.c) */
    float nextLamp = 35.0f;
    int side = 1, lampSide = 1, lampIdx = -1, found = 0;
    for (int i = 0; i < n; i++) {
        if (WorldRouteSAt(i) < nextLamp) continue;
        nextLamp = WorldRouteSAt(i) + 70.0f;
        found++;
        if (found == 2) { lampIdx = i; lampSide = side; break; }
        side = -side;
    }
    Vector3 lp = WorldRoutePoint(lampIdx);
    int a = lampIdx > 0 ? lampIdx - 1 : 0;
    int b = lampIdx < n - 1 ? lampIdx + 1 : lampIdx;
    Vector3 va = WorldRoutePoint(a), vb = WorldRoutePoint(b);
    float tx = vb.x - va.x, tz = vb.z - va.z;
    float len = sqrtf(tx * tx + tz * tz);
    tx /= len; tz /= len;
    float nx = -tz, nz = tx;
    Vector3 bulb = { lp.x + nx * 4.4f * lampSide, lp.y + 5.0f,
                     lp.z + nz * 4.4f * lampSide };
    float sLamp = WorldRouteSAt(lampIdx);
    int back = 0;
    for (int i = lampIdx; i >= 0; i--) {
        if (WorldRouteSAt(i) <= sLamp - 15.0f) { back = i; break; }
    }
    Vector3 cp = WorldRoutePoint(back);
    Vector3 up = { 0.0f, 1.0f, 0.0f };
    Camera3D cam = { 0 };
    cam.position = (Vector3){ cp.x, cp.y + 2.5f, cp.z };
    cam.target = bulb;
    cam.up = up;
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    TrackSetListener(cp);
    Shot(fDia, cam, 12.0f, 0.0f);
    Shot(fNoche, cam, 22.0f, 0.0f);

    int dia = CountStuds(fDia);
    int noche = CountStuds(fNoche);
    int glowDia = CountGlow(fDia);
    int glowNoche = CountGlow(fNoche);
    int bulbDia = CountBulb(fDia);
    int bulbNoche = CountBulb(fNoche);
    printf("pixeles ambar (reflectantes): dia=%d noche=%d | charco: dia=%d "
           "noche=%d | bulbo: dia=%d noche=%d\n",
           dia, noche, glowDia, glowNoche, bulbDia, bulbNoche);

    int fails = 0;
    bool ok = noche > 15 && noche > dia * 4;
    bool okGlow = (glowNoche > 40 && glowNoche > glowDia * 3) ||
                  (bulbNoche > 20 && bulbNoche > bulbDia * 3);
    printf("%s: reflectantes visibles de noche (noche>15 y >=4x dia)\n",
           ok ? "OK  " : "FAIL");
    printf("%s: farolas encendidas de noche (charco>40 y >=3x dia, o bulbo)\n",
           okGlow ? "OK  " : "FAIL");
    if (!okGlow) fails++;
    if (!ok) fails++;
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);

    TrackUnload();
    CloseWindow();
    return fails == 0 ? 0 : 1;
}
