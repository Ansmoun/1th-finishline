/* u1_fontsnap: comparativa U1 de fuentes candidatas (solo propuesta visual).
   usage: u1_fontsnap <font.ttf> <out.png> [label] */
#include "raylib.h"
#include <stdio.h>

static const int cps_extra[] = {
    0x00BF, 0x00A1, 0x00B0, 0x00A9,
    0x00C1, 0x00C9, 0x00CD, 0x00D1, 0x00D3, 0x00DA, 0x00DC,
    0x00E1, 0x00E9, 0x00ED, 0x00F1, 0x00F3, 0x00FA, 0x00FC,
    0x2014,
};

int main(int argc, char **argv)
{
    if (argc < 3) {
        printf("usage: %s <font.ttf> <out.png> [label]\n", argv[0]);
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 540, "u1_fontsnap");
    int cps[128 + 19];
    for (int i = 0; i < 95; i++) cps[i] = 32 + i;
    for (int i = 0; i < 19; i++) cps[95 + i] = cps_extra[i];
    Font f = LoadFontEx(argv[1], 64, cps, 95 + 19);
    bool ok = f.texture.id != 0;
    if (ok) SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);

    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawRectangle(0, 0, 960, 64, (Color){ 0, 0, 0, 200 });
    const char *label = argc > 3 ? argv[3] : argv[1];
    if (ok) {
        DrawTextEx(f, label, (Vector2){ 24, 10 }, 36, 3.6f, (Color){ 255, 215, 0, 255 });
        DrawTextEx(f, "VUELTA 3   ULTIMA 1:24.10   MEJOR 1:23.45",
                   (Vector2){ 24, 96 }, 30, 3.0f, RAYWHITE);
        DrawTextEx(f, "247 km/h   6a   NITRO LISTO",
                   (Vector2){ 24, 150 }, 44, 4.4f, (Color){ 255, 215, 0, 255 });
        DrawTextEx(f, "Seleccion de pista: Japon (Akagi) - dificultad ***",
                   (Vector2){ 24, 230 }, 24, 2.4f, (Color){ 200, 200, 210, 255 });
        DrawTextEx(f, "TALLER: motor etapa 3 - $8000  (dinero: $12500)",
                   (Vector2){ 24, 280 }, 24, 2.4f, (Color){ 120, 255, 120, 255 });
        DrawTextEx(f, "\xA1\xDA" "ltima vuelta! \xBF" "Descargas el nitro? - CONTINUAR [ENTER]",
                   (Vector2){ 24, 340 }, 26, 2.6f, (Color){ 130, 200, 255, 255 });
        DrawTextEx(f, "RIN AKATSUKI: \"No pienso dejarte pasar esta noche.\"",
                   (Vector2){ 24, 400 }, 22, 2.2f, (Color){ 230, 230, 240, 255 });
        DrawTextEx(f, "0123456789  $ % / ! ? [ ] < > # - +",
                   (Vector2){ 24, 460 }, 26, 2.6f, (Color){ 255, 255, 255, 255 });
    } else {
        DrawText("FALLO al cargar la fuente", 24, 100, 30, RED);
    }
    EndDrawing();
    TakeScreenshot(argv[2]);
    Image shot = LoadImage(argv[2]);
    ImageFlipVertical(&shot);
    ExportImage(shot, argv[2]);
    UnloadImage(shot);
    CloseWindow();
    printf("%s %s\n", ok ? "ok" : "FALLO", argv[2]);
    return ok ? 0 : 1;
}
