#define _POSIX_C_SOURCE 200809L
/* uisnap_carsel: captura headless de la seleccion de coche CON escena 3D
   (modelo cargado) + overlay, como la dibuja main.c en GAME_STATE_CAR_SELECT.
   usage: uisnap_carsel <w> <h> <out.png> */
#include "raylib.h"
#include "select.h"
#include "model.h"
#include "save.h"
#include "track.h"
#include "ui_core.h"
#include "audio_sys.h"
#include "eventos.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out.png>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]), h = atoi(argv[2]);
    const char *out = argv[3];
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_carsel");
    {
        float sx = (float)w / 960.0f, sy = (float)h / 540.0f;
        UI_SetScale(sx < sy ? sx : sy);
    }
    SaveInit();
    TrackSelect(0);

    ModelSlot slots[MODEL_ARRAY_CAP];
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    ClearBackground((Color){ 18, 18, 24, 255 });
    BeginDrawing();
    DrawCarSelectScene(slots, curSlot);
    DrawCarSelectOverlay(curSlot, slots);
    EndDrawing();
    TakeScreenshot(out);
    Image img = LoadImage(out);
    ImageFlipVertical(&img);
    ExportImage(img, out);
    UnloadImage(img);
    printf("captura %s (slot %d cargado=%d)\n", out, curSlot,
           curSlot >= 0 ? slots[curSlot].loaded : -1);
    ModelUnloadAll(slots);
    return 0;
}
