#define _POSIX_C_SOURCE 200809L
/* uisnap_menu: captura de verificacion del menu principal.
   usage: uisnap_menu <w> <h> <out_prefix> */
#include "raylib.h"
#include "menu.h"
#include "ui_core.h"
#include "save.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out_prefix>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]), h = atoi(argv[2]);
    const char *prefix = argv[3];
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_menu");
    {
        float uiS = (float)w / 960.0f;
        float uiSy = (float)h / 540.0f;
        if (uiSy < uiS) uiS = uiSy;
        if (uiS > 1.0f) uiS = 1.0f;
        if (uiS < 0.55f) uiS = 0.55f;
        UI_SetScale(uiS);
    }
    SaveInit();
    AudioSysInit();

    char out[512];
    snprintf(out, sizeof(out), "%s_%dx%d.png", prefix, w, h);
    BeginDrawing();
    ClearBackground(BLACK);
    DrawMenuState();
    EndDrawing();
    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
    CloseWindow();
    printf("captura %s\n", out);
    return 0;
}
