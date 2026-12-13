/* Guardian de la cinta anti-grietas (commit "Cinta anti-grietas en
 * track_model"): los GLB de Torcs tienen huecos geometricos en la calzada
 * y la cinta los rellena. Este test renderiza teselas orto 80 m/512 px
 * centradas en la ruta (banda central +-5 m = via) y cuenta pixeles de
 * cielo-fondo (90,140,200): si la cinta desaparece, el cielo vuelve a los
 * valores sin cinta (aalborg 21644, ole-road-1 71986 px). Umbrales por
 * encima del valor con cinta y muy por debajo del valor sin cinta.
 * Uso: ./ribbon_qa ; exit 1 si alguna pista supera su umbral. */
#include "raylib.h"
#include "track.h"
#include "track_model.h"
#include "route.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define TILE 80.0f
#define RES 512
#define BAND 5.0f

typedef struct {
    int kIdx;
    const char *name;
    int maxSky;
} RibbonCase;

static const RibbonCase kCases[6] = {
    { 0, "alpine-1", 500 },
    { 1, "alpine-2", 500 },
    { 10, "aalborg", 12000 },
    { 11, "ole-road-1", 25000 },
    { 12, "ruudskogen", 8000 },
    { 13, "etrack4", 16000 },
};

static int SkyRow(Color *px, int y)
{
    int n = 0;
    for (int x = 0; x < RES; x++) {
        Color p = px[y * RES + x];
        if (abs(p.r - 90) < 12 && abs(p.g - 140) < 12 && abs(p.b - 200) < 12)
            n++;
    }
    return n;
}

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(RES, RES, "ribbon_qa");
    int fails = 0;
    for (int t = 0; t < 6; t++) {
        TrackSelect(kCases[t].kIdx);
        int n = RouteCount();
        int tiles = n / 40;
        if (tiles < 4) tiles = 4;
        int totalSky = 0;
        for (int k = 0; k < tiles; k++) {
            int i = n * k / tiles;
            Vector3 p = RoutePointAt(i);
            Vector3 q = RoutePointAt((i + 15) % n);
            float ang = atan2f(q.z - p.z, q.x - p.x);
            Camera3D cam = { 0 };
            cam.position = (Vector3){ p.x, p.y + 40.0f, p.z };
            cam.target = (Vector3){ p.x, p.y, p.z };
            cam.up = (Vector3){ sinf(ang), 0.0f, -cosf(ang) };
            cam.fovy = TILE;
            cam.projection = CAMERA_ORTHOGRAPHIC;
            BeginDrawing();
            ClearBackground((Color){ 90, 140, 200, 255 });
            BeginMode3D(cam);
            TrackModelDraw();
            EndMode3D();
            EndDrawing();
            TakeScreenshot("/tmp/ribbon_qa.png");
            Image im = LoadImage("/tmp/ribbon_qa.png");
            ImageFlipVertical(&im);
            Color *px = LoadImageColors(im);
            int half = RES / 2;
            int step = (int)(BAND / 2 / (TILE / RES));
            for (int y = half - step; y <= half + step; y++)
                totalSky += SkyRow(px, y);
            UnloadImageColors(px);
            UnloadImage(im);
        }
        int ok = totalSky <= kCases[t].maxSky;
        printf("%s: %s cielo en banda=%d px (umbral %d, sin cinta: aalborg 21644 / ole 71986)\n",
               ok ? "OK  " : "FAIL", kCases[t].name, totalSky, kCases[t].maxSky);
        if (!ok) fails++;
        TrackModelUnload();
    }
    remove("/tmp/ribbon_qa.png");
    CloseWindow();
    return fails ? 1 : 0;
}
