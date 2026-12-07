/* uisnap_options: captura de verificacion del menu OPCIONES.
   usage: uisnap_options <out.png> [W H] (default 1180x560) */
#include "raylib.h"
#include "options.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "uisnap_options.png";
    int w = (argc > 3) ? atoi(argv[2]) : 1180;
    int h = (argc > 3) ? atoi(argv[3]) : 560;
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_options");
    SaveInit();
    OptionsApplyPersisted();
    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawOptionsMenu();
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
