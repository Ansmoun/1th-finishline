/* uisnap_multires: verificacion U13 - captura EXTRAS y OPCIONES a una
   resolucion dada. usage: uisnap_multires <w> <h> <out_prefix> */
#include "raylib.h"
#include "menu.h"
#include "options.h"
#include "save.h"
#include "ui_core.h"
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
    InitWindow(w, h, "uisnap_multires");
    /* U13: misma formula de escala que main.c para TODAS las capturas
       (antes solo PAUSA usaba escala real y EXTRAS/OPCIONES salian a 1.0). */
    {
        float uiS = (float)w / 960.0f;
        float uiSy = (float)h / 540.0f;
        if (uiSy < uiS) uiS = uiSy;
        if (uiS > 1.0f) uiS = 1.0f;
        if (uiS < 0.55f) uiS = 0.55f;
        UI_SetScale(uiS);
    }
    SaveInit();
    OptionsApplyPersisted();

    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawExtrasState();
    EndDrawing();
    char path[256];
    snprintf(path, sizeof(path), "%s_extras_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);

    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawOptionsMenu();
    EndDrawing();
    snprintf(path, sizeof(path), "%s_options_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);

    /* U13: PAUSA escalada (misma escala ya aplicada arriba) */
    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawPauseState();
    EndDrawing();
    snprintf(path, sizeof(path), "%s_pausa_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);

    CloseWindow();
    printf("ok %s {%d,%d}\n", prefix, w, h);
    return 0;
}
