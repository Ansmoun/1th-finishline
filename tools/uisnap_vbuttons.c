/* uisnap_vbuttons: QA visual del overlay de botones virtuales en ambos
 * modos (juego y menus) a una resolucion dada. usage:
 *   uisnap_vbuttons <w> <h> <out_juego.png> <out_menus.png>
 */
#include "raylib.h"
#include "vbuttons.h"
#include "ui_core.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc < 5) {
        printf("usage: %s <w> <h> <out_game.png> <out_menu.png>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]), h = atoi(argv[2]);
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_vbuttons");
    float uiS = (float)w / 960.0f, uiSy = (float)h / 540.0f;
    if (uiSy < uiS) uiS = uiSy;
    if (uiS > 1.0f) uiS = 1.0f;
    if (uiS < 0.55f) uiS = 0.55f;
    UI_SetScale(uiS);
    VbInit();
    VbToggle();

    /* --- modo juego: cielo + pista falsa + HUD simulado + overlay --- */
    BeginDrawing();
    ClearBackground((Color){ 96, 148, 190, 255 });
    DrawRectangle(0, h*2/3, w, h/3, (Color){ 52, 56, 62, 255 });
    /* cluster inferior derecho y minimapa simulados (esquinas ocupadas) */
    DrawRectangle(w - 300, h - 150, 280, 130, Fade(BLACK, 0.65f));
    DrawCircle(w - 90, h - 80, 46, Fade(BLACK, 0.6f));
    DrawRectangle(20, h - 120, 180, 100, Fade(BLACK, 0.65f));
    VbUpdate(VB_MODE_GAME);
    VbDraw(VB_MODE_GAME);
    TakeScreenshot(argv[3]);
    EndDrawing();

    /* --- modo menus: tarjeta central + overlay de navegacion --- */
    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawRectangle(w/2 - 220, 80, 440, h - 220, Fade(BLACK, 0.65f));
    DrawRectangleLinesEx((Rectangle){ w/2 - 220.0f, 80, 440, h - 220.0f },
                         2.0f, UI_ACCENT);
    VbUpdate(VB_MODE_MENU);
    VbDraw(VB_MODE_MENU);
    TakeScreenshot(argv[4]);
    EndDrawing();

    CloseWindow();
    printf("ok %s %s\n", argv[3], argv[4]);
    return 0;
}
