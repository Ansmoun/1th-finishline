/* uisnap: captura de verificacion del wrapper UIText (fuente OFL).
   usage: uisnap <out.png> */
#include "raylib.h"
#include "ui_core.h"
#include <stdio.h>
#include <math.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "uisnap.png";
    InitWindow(1180, 560, "uisnap");
    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    UIText("1th-finishline", 40, 30, 48, GOLD);
    UIText("Bienvenido: pulsa ENTER", 40, 100, 28, RAYWHITE);
    UIText("VUELTA 3   MEJOR 01:23.45   ULTIMA 01:25.10", 40, 150, 22, LIGHTGRAY);
    UIText("¿Cuál pista? ¡Vamos! ÁÉÍÑÓÚ áéíñóúü", 40, 190, 22, SKYBLUE);
    char buf[64];
    snprintf(buf, sizeof(buf), "ancho medido = %d px", UIMeasureText("1th-finishline", 48));
    UIText(buf, 40, 230, 22, GREEN);
    UIText("Texto pequento 13px", 40, 270, 13, WHITE);
    Texture2D speedo = LoadTexture("assets/hud/speedometer.png");
    for (int i = 0; i < 3; i++) {
        int gs = 150;
        int gx = 620;
        int gy = 40 + i * (gs + 12);
        Rectangle src = { 0, 0, (float)speedo.width, (float)speedo.height };
        Rectangle dst = { (float)gx, (float)gy, (float)gs, (float)gs };
        DrawTexturePro(speedo, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        float frac = (float)i / 2.0f;
        float ang = (135.0f + 270.0f * frac) * DEG2RAD;
        float cx = (float)gx + gs * 0.5f;
        float cy = (float)gy + gs * 0.5f;
        DrawLineEx((Vector2){ cx, cy },
                   (Vector2){ cx + cosf(ang) * gs * 0.36f, cy + sinf(ang) * gs * 0.36f },
                   5.0f, RED);
        DrawCircleV((Vector2){ cx, cy }, 6.0f, ORANGE);
    }
    EndDrawing();
    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
    CloseWindow();
    printf("ok %s\n", out);
    return 0;
}
