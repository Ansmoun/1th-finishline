#define _POSIX_C_SOURCE 200809L
/* uisnap_dialog: barrido headless de la novela visual (prototipo historia).
   usage: uisnap_dialog <w> <h> <out_prefix>
   Captura 3 pasos de assets/dialogos/intro.txt: nodo inicial, cambio de
   hablante (2 personajes en pantalla) y nodo con fondo propio. */
#include "raylib.h"
#include "ui_core.h"
#include "dialog_ui.h"
#include "dialog.h"
#include "portrait.h"
#include "audio_sys.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>

static void Step(GameState *st, float dt)
{
    /* revela el texto (maquina de tipos) y aplica el clip del nodo */
    for (int i = 0; i < 120; i++) {
        UpdateDialogState(st, dt);
        PortraitsUpdate(dt);
    }
}

static void Snap(const char *prefix, int w, int h, int step)
{
    char path[256];
    snprintf(path, sizeof(path), "%s_step%d_%dx%d.png", prefix, step, w, h);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    printf("captura %s\n", path);
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out_prefix>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]), h = atoi(argv[2]);
    const char *prefix = argv[3];
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(w, h, "uisnap_dialog");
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
    PortraitsSetAnimated(true);
    DialogUiSetReturnState(GAME_STATE_MENU);
    DialogUiLoad("assets/dialogos/intro.txt");

    DialogState *d = DialogUiState();
    if (d == NULL) {
        printf("FALLO: escena no cargada\n");
        return 1;
    }
    GameState st = GAME_STATE_DIALOG;
    Step(&st, 0.016f);
    BeginDrawing();
    DrawDialogState();
    EndDrawing();
    Snap(prefix, w, h, 0);

    /* paso 1: entra Kai (2 personajes: Rio se apaga a la derecha) */
    DialogAdvance(d);
    Step(&st, 0.016f);
    BeginDrawing();
    DrawDialogState();
    EndDrawing();
    Snap(prefix, w, h, 1);

    /* paso 2: Megumi con clip thinking (avanza por las opciones) */
    for (int i = 0; i < 4 && !d->finished; i++) DialogAdvance(d);
    Step(&st, 0.016f);
    BeginDrawing();
    DrawDialogState();
    EndDrawing();
    Snap(prefix, w, h, 2);

    PortraitsUnloadAll();
    AudioSysShutdown();
    CloseWindow();
    return 0;
}
