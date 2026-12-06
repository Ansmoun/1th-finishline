/* uisnap_options: captura de verificacion del menu OPCIONES.
   usage: uisnap_options <out.png> */
#include "raylib.h"
#include "options.h"
#include "save.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "uisnap_options.png";
    InitWindow(1180, 560, "uisnap_options");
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
