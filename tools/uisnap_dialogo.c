/* uisnap_dialogo: verificacion U13 del panel de dialogo (visual-novel) a una
   resolucion dada. usage: uisnap_dialogo <w> <h> <out_prefix> */
#include "raylib.h"
#include "dialog_ui.h"
#include "ui_core.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out_prefix>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]);
    int h = atoi(argv[2]);
    const char *prefix = argv[3];
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_dialogo");
    /* misma formula de escala que main.c (captura real, no forzada a 1.0) */
    {
        float sx = (float)w / 960.0f, sy = (float)h / 540.0f;
        UI_SetScale(sx < sy ? sx : sy);
    }
    SaveInit();

    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DialogUiLoad("assets/dialogos/cap5.txt");
    DrawDialogState();
    EndDrawing();

    char path[256];
    snprintf(path, sizeof(path), "%s_dialogo_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    CloseWindow();
    printf("ok %s {%d,%d}\n", path, w, h);
    return 0;
}
