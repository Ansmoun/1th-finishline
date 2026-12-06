/* Q4: genera el icono y el banner de marca del juego (render por codigo,
   sin assets externos). Uso: branding_snap [dir_salida] */
#include "raylib.h"
#include <stdio.h>
#include <string.h>

static void DrawIcon(int size)
{
    ClearBackground((Color){ 14, 10, 26, 255 });
    int cx = size / 2, cy = size / 2;
    for (int i = 0; i < 10; i++)
        DrawCircle(cx, cy, size * 0.46f - i * size * 0.012f,
                   Fade((Color){ 255, 60, 40, 255 }, 0.035f));
    DrawCircle(cx, cy, size * 0.42f, (Color){ 26, 16, 34, 255 });
    DrawRing((Vector2){ (float)cx, (float)cy }, size * 0.40f, size * 0.42f,
             0.0f, 360.0f, 48, (Color){ 220, 40, 40, 255 });
    /* bandera a cuadros */
    int fx = (int)(size * 0.30f), fy = (int)(size * 0.26f);
    int fw = (int)(size * 0.34f), fh = (int)(size * 0.24f);
    DrawRectangle(cx - (int)(size * 0.025f), fy, (int)(size * 0.05f),
                  (int)(size * 0.42f), (Color){ 230, 230, 230, 255 });
    int cells = 4;
    for (int ix = 0; ix < cells; ix++)
        for (int iy = 0; iy < 3; iy++)
            if ((ix + iy) % 2 == 0)
                DrawRectangle(fx + ix * fw / cells, fy + iy * fh / 3,
                              fw / cells, fh / 3, (Color){ 235, 235, 240, 255 });
    DrawRectangleLinesEx((Rectangle){ (float)fx, (float)fy, (float)fw, (float)fh },
                         2.0f, (Color){ 20, 20, 24, 255 });
    /* "1TH" */
    DrawText("1TH", cx - MeasureText("1TH", size / 6) / 2,
             (int)(size * 0.66f), size / 6, (Color){ 240, 240, 245, 255 });
    DrawText("FINISHLINE", cx - MeasureText("FINISHLINE", size / 16) / 2,
             (int)(size * 0.76f), size / 16, (Color){ 230, 130, 60, 255 });
}

int main(int argc, char **argv)
{
    const char *dir = (argc > 1) ? argv[1] : "assets/branding";
    char path[256];
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(256, 256, "branding");
    BeginDrawing();
    DrawIcon(256);
    EndDrawing();
    TakeScreenshot("/tmp/b_icon.png");
    snprintf(path, sizeof(path), "%s/icono-256.png", dir);
    Image img = LoadImage("/tmp/b_icon.png");
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);

    CloseWindow();
    InitWindow(512, 160, "branding_banner");
    BeginDrawing();
    ClearBackground((Color){ 14, 10, 26, 255 });
    DrawRectangle(0, 0, 512, 8, (Color){ 220, 40, 40, 255 });
    DrawRectangle(0, 152, 512, 8, (Color){ 220, 40, 40, 255 });
    DrawText("1TH-FINISHLINE", 20, 30, 52, (Color){ 235, 90, 60, 255 });
    DrawText("ARCADE RACING  -  TOUGE NOCTURNO", 22, 96, 22, (Color){ 230, 180, 90, 255 });
    EndDrawing();
    TakeScreenshot("/tmp/b_banner.png");
    Image banner = LoadImage("/tmp/b_banner.png");
    ImageFlipVertical(&banner);
    snprintf(path, sizeof(path), "%s/banner-512.png", dir);
    ExportImage(banner, path);
    UnloadImage(banner);

    CloseWindow();
    printf("ok branding en %s\n", dir);
    return 0;
}
