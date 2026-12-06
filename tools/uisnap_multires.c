/* uisnap_multires: verificacion U13 - captura EXTRAS y OPCIONES a una
   resolucion dada. usage: uisnap_multires <w> <h> <out_prefix> */
#include "raylib.h"
#include "menu.h"
#include "options.h"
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
    InitWindow(w, h, "uisnap_multires");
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

    CloseWindow();
    printf("ok %s {%d,%d}\n", prefix, w, h);
    return 0;
}
