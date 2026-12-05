/* dialog_snap - verificacion del motor de dialogos y retratos (M4).
   Captura: primer nodo, nodo con opciones, resultado de elegir opcion 1 y
   la rama alternativa. Uso: ./dialog_snap

   NOTA raylib: TakeScreenshot lee el framebuffer en el momento de la llamada,
   pero el batch de dibujo se descarga en EndDrawing (o BeginTextureMode).
   Por eso la captura se hace justo despues de EndDrawing, nunca dentro. */
#define _GNU_SOURCE
#include "raylib.h"
#include "dialog_ui.h"
#include "dialog.h"
#include "portrait.h"
#include <stdio.h>

static void Frame(void)
{
    BeginDrawing();
    ClearBackground(BLACK);
    DrawDialogState();
    EndDrawing();
}

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 620, "dialog_snap");
    SetTargetFPS(30);

    DialogUiLoad("assets/dialogos/intro.txt");
    if (!DialogUiActive()) {
        TraceLog(LOG_ERROR, "dialog_snap: escena no cargada");
        CloseWindow();
        return 1;
    }

    DialogState *st = DialogUiState();

    Frame();
    TakeScreenshot("d0_inicio.png");

    DialogJump(st, "reto");
    Frame();
    TakeScreenshot("d1_opciones.png");

    st->selected = 0;
    DialogAdvance(st);
    Frame();
    TakeScreenshot("d2_rama_acepta.png");

    DialogJump(st, "mira");
    Frame();
    TakeScreenshot("d3_rama_mira.png");

    /* retrato animado: idle.anim re-renderiza por frame; capturo 3 tiempos
       y comparo por diferencia de pixeles (si anima, t0 != t1 != t2) */
    PortraitsSetAnimated(true);
    DialogJump(st, "inicio");
    Frame();
    TakeScreenshot("d4_anim_t0.png");
    for (int i = 0; i < 30; i++) PortraitsUpdate(1.0f / 30.0f);
    Frame();
    TakeScreenshot("d5_anim_t1.png");
    for (int i = 0; i < 30; i++) PortraitsUpdate(1.0f / 30.0f);
    Frame();
    TakeScreenshot("d6_anim_t2.png");
    PortraitsSetAnimated(false);

    PortraitsUnloadAll();
    CloseWindow();
    printf("dialog_snap OK: rama acepta=%s\n",
           DialogFlagActive(st, "ha_aceptado") ? "activa" : "inactiva");
    return 0;
}
