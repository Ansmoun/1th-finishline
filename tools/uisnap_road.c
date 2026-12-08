/* uisnap_road: captura de verificacion del fondo nocturno y los iconos (U6).
   usage: uisnap_road <out.png> */
#include "raylib.h"
#include "ui_core.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "uisnap_road.png";
    InitWindow(960, 540, "uisnap_road");
    BeginDrawing();
    ClearBackground(BLACK);
    UIDrawMenuBackground();

    const char *labels[] = { "CARRERA RAPIDA", "TALLER", "EXTRAS", "OPCIONES", "SALIR" };
    const UIIcon icons[] = { UI_ICON_FLAG, UI_ICON_WRENCH, UI_ICON_CHART,
                             UI_ICON_GEAR, UI_ICON_EXIT };
    DrawRectangle(230, 185, 500, 330, Fade(BLACK, 0.55f));
    DrawRectangleLines(230, 185, 500, 330, RED);
    for (int i = 0; i < 5; i++) {
        int y = 205 + i * 50;
        UIDrawIcon(icons[i], 265, y + 2, 20, i == 0 ? GOLD : LIGHTGRAY);
        UIText(labels[i], 310, y, 22, i == 0 ? RAYWHITE : LIGHTGRAY);
    }
    UITransitionReset();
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
