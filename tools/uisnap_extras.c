/* uisnap_extras: verificacion visual de las subpantallas de EXTRAS
   (menu, eventos, stats, liga, codigo con feedback ok/error, creditos).
   usage: uisnap_extras [dir_salida] */
#include "raylib.h"
#include "menu.h"
#include "options.h"
#include "save.h"
#include "select.h"
#include "ui_core.h"
#include <stdio.h>
#include <stdlib.h>

static void Snap(const char *dir, const char *name)
{
    char path[256];
    snprintf(path, sizeof(path), "%s/extras_%s_%dx%d.png", dir, name,
             GetScreenWidth(), GetScreenHeight());
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
}

int main(int argc, char **argv)
{
    const char *dir = (argc > 1) ? argv[1] : "docs/verificacion/uisnap";
    int w = (argc > 3) ? atoi(argv[2]) : 1280;
    int h = (argc > 3) ? atoi(argv[3]) : 720;
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_extras");
    SaveInit();
    /* F1: argv[4] = id de evento a marcar completado (para capturar el
       navegador con ese eslabon desbloqueado). */
    if (argc > 4 && argv[4][0]) {
        char key[64];
        snprintf(key, sizeof(key), "ev:%.47s", argv[4]);
        SaveSetOptionInt(key, 1);
    }
    OptionsApplyPersisted();

    /* U13: misma formula de escalado que main.c */
    float uiS = (float)w / 960.0f;
    float uiSy = (float)h / 540.0f;
    if (uiSy < uiS) uiS = uiSy;
    if (uiS > 1.0f) uiS = 1.0f;
    if (uiS < 0.55f) uiS = 0.55f;
    UI_SetScale(uiS);

    struct {
        int screen;
        const char *name;
        const char *prefill;
        bool ok;
    } shots[] = {
        { 0, "menu",           NULL,        false },
        { 1, "eventos",        NULL,        false },
        { 2, "stats",          NULL,        false },
        { 3, "liga",           NULL,        false },
        { 4, "codigo_ok",      "TOUGE2026", true  },
        { 4, "codigo_error",   "XX",        false },
        { 5, "creditos",       NULL,        false },
        { 6, "tutoriales",     NULL,        false },
    };
    for (int i = 0; i < (int)(sizeof(shots) / sizeof(shots[0])); i++) {
        BeginDrawing();
        ClearBackground((Color){ 12, 8, 30, 255 });
        MenuExtrasSnapOpen(shots[i].screen, shots[i].prefill, shots[i].ok);
        DrawExtrasState();
        EndDrawing();
        Snap(dir, shots[i].name);
    }
    /* J1: seleccion de pista en ambos modos (linea MODO) */
    SaveSetOptionInt("modo", 0);
    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawTrackSelectState();
    EndDrawing();
    Snap(dir, "select_duelo");

    SaveSetOptionInt("modo", 1);
    BeginDrawing();
    ClearBackground((Color){ 12, 8, 30, 255 });
    DrawTrackSelectState();
    EndDrawing();
    Snap(dir, "select_crono");
    SaveSetOptionInt("modo", 0);

    CloseWindow();
    printf("ok uisnap_extras\n");
    return 0;
}