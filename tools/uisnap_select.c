/* uisnap_select: captura de verificacion de la seleccion de pista (fichas U8)
   y del overlay de seleccion de coche (con evento armado), a cualquier
   resolucion. Igual que uisnap_options/uisnap_extras: captura headless.
   usage: uisnap_select W H fichas|coche out.png */
#include "raylib.h"
#include "ui_core.h"
#include "select.h"
#include "save.h"
#include "track.h"
#include "eventos.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static ModelSlot slots[8];

int main(int argc, char **argv)
{
    if (argc < 5) {
        printf("uso: uisnap_select W H fichas|coche out.png\n");
        return 1;
    }
    int W = atoi(argv[1]), H = atoi(argv[2]);
    const char *modo = argv[3];
    const char *out = argv[4];

    SetTraceLogLevel(LOG_NONE);
    InitWindow(W, H, "uisnap_select");
    float sx = (float)W / 960.0f, sy = (float)H / 540.0f;
    UI_SetScale(sx < sy ? sx : sy);
    SaveInit();
    /* fichas:N preselecciona la tarjeta N (carrusel centrado en ella) */
    int pre = 0;
    if (!strncmp(modo, "fichas:", 7)) { pre = atoi(modo + 7); modo = "fichas"; }
    TrackSelect(pre);
    SelectTrackCardFocus(pre);
    EventosArm("sprint_alpina1_mitad");
    memset(slots, 0, sizeof(slots));

    BeginDrawing();
    ClearBackground((Color){ 10, 10, 16, 255 });
    if (!strcmp(modo, "coche"))
        DrawCarSelectOverlay(0, slots);
    else
        DrawTrackSelectState();
    EndDrawing();

    TakeScreenshot(out);
    Image img = LoadImage(out);
    ImageFlipVertical(&img);
    ExportImage(img, out);
    UnloadImage(img);
    CloseWindow();
    printf("ok %s\n", out);
    return 0;
}
