/* uisnap_options: captura de verificacion del menu OPCIONES.
   usage: uisnap_options <out.png> [W H] [pieza_menu pieza_carrera]
   pieza_*: indice del selector de musica (0 ORIGINAL, 4 EUROBEAT, ...,
   10 ROTACION) para capturar el estado del selector A2. */
#include "raylib.h"
#include "options.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "uisnap_options.png";
    int w = (argc > 3) ? atoi(argv[2]) : 1180;
    int h = (argc > 3) ? atoi(argv[3]) : 560;
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_options");
    SaveInit();
    if (argc > 5) {
        SaveSetOptionInt("mus_v2", 1);
        SaveSetOptionInt("mus_menu", atoi(argv[4]));
        SaveSetOptionInt("mus_race", atoi(argv[5]));
    }
    OptionsApplyPersisted();
    /* modo "sub:SEC" (argv[6]): captura el sub-menu de la categoria SEC */
    if (argc > 6 && !strncmp(argv[6], "sub:", 4))
        OptionsMenuForce(1, atoi(argv[6] + 4));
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
