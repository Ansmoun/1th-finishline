/* uisnap: captura de verificacion del wrapper UIText (fuente OFL).
   usage: uisnap <out.png> */
#include "raylib.h"
#include "ui_core.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "uisnap.png";
    InitWindow(960, 540, "uisnap");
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
