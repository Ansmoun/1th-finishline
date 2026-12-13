#define _POSIX_C_SOURCE 200809L
/* uisnap_garage: barrido headless del TALLER (A4).
   usage: uisnap_garage <w> <h> <out_prefix> [tab]
   tab: 0 rendimiento, 1 carroceria, 2 vinilos, 3 rines. */
#include "raylib.h"
#include "garage.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out_prefix> [tab]\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]), h = atoi(argv[2]);
    const char *prefix = argv[3];
    if (argc > 4) setenv("SHAKOTAN_GARAGE_TAB", argv[4], 1);
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_garage");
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
    GarageApplyDebugEnv();

    ModelSlot slots[MODEL_ARRAY_CAP] = { 0 };
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageOverlay(curSlot, slots);
    EndDrawing();
    char path[256];
    snprintf(path, sizeof(path), "%s_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    printf("captura %s\n", path);
    ModelUnloadAll(slots);
    AudioSysShutdown();
    return 0;
}
