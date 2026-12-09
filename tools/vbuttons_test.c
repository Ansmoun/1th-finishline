/* vbuttons_test: logica del overlay tactil (peticion admin: botones
 * virtuales + Android). Uso: tools/build_harnesses.sh vbuttons_test && ./build/vbuttons_test
 */
#include "raylib.h"
#include "vbuttons.h"
#include "input.h"
#include "ui_core.h"

#include <stdio.h>
#include <string.h>

static int fallos = 0;
#define CHK(cond, msg) do { \
    if (!(cond)) { printf("FALLO: %s\n", msg); fallos++; } \
} while (0)

int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 540, "vbuttons_test");
    UI_SetScale(1.0f);
    InitInputSystem();
    VbInit();
    VbToggle(); /* en escritorio el overlay arranca apagado */

    /* sin tacto: nada activo */
    VbUpdate(VB_MODE_GAME);
    CHK(!VbActionDown(INPUT_ACCELERATE), "sin tacto, GAS inactivo");
    CHK(!VbMenuPressed(VB_MENU_CONFIRM), "sin tacto, OK inactivo");
    CHK(!VbPausePressed(), "sin tacto, pausa inactiva");

    /* tocando el circulo de GAS (sw-92, sh-100 = 868,440) */
    Vector2 pts[2] = { { 868, 440 }, { 0, 0 } };
    VbTestInjectTouch(true, 1, pts);
    VbUpdate(VB_MODE_GAME);
    CHK(VbActionDown(INPUT_ACCELERATE), "GAS mantenido con toque dentro");
    CHK(!VbActionDown(INPUT_BRAKE), "FRENO no se activa por GAS");

    /* el mismo toque mantiene el flanco de pausa en falso (zona distinta) */
    CHK(!VbPausePressed(), "toque en GAS no dispara pausa");

    /* deslizar el mismo punto a IZQUIERDA (76, sh-96 = 76,444) */
    pts[0] = (Vector2){ 76, 444 };
    VbTestInjectTouch(true, 1, pts);
    VbUpdate(VB_MODE_GAME);
    CHK(VbActionDown(INPUT_LEFT), "IZQ mantenido tras mover el toque");
    CHK(!VbActionDown(INPUT_ACCELERATE), "GAS se suelta al mover el toque");

    /* pausa: primer frame flanco, segundo frame no (punto quieto) */
    pts[0] = (Vector2){ 960 - 40, 30 };
    VbTestInjectTouch(true, 1, pts);
    VbUpdate(VB_MODE_GAME);
    CHK(VbPausePressed(), "pausa dispara al entrar en la zona");
    CHK(IsGameplayExitPressed(), "IsGameplayExitPressed ve la pausa tactil");
    VbUpdate(VB_MODE_GAME);
    CHK(!VbPausePressed(), "pausa no repite mientras se mantiene");

    /* menus: OK flanco unico; ATRAS alimenta IsGameplayExitPressed */
    pts[0] = (Vector2){ 960/2 + 180, 540 - 54 };
    VbTestInjectTouch(true, 1, pts);
    VbUpdate(VB_MODE_MENU);
    CHK(VbMenuPressed(VB_MENU_CONFIRM), "OK dispara al primer toque");
    CHK(IsMenuConfirmPressed(), "IsMenuConfirmPressed ve el OK tactil");
    VbUpdate(VB_MODE_MENU);
    CHK(!VbMenuPressed(VB_MENU_CONFIRM), "OK no repite manteniendo");
    pts[0] = (Vector2){ 40, 30 };
    VbTestInjectTouch(true, 1, pts);
    VbUpdate(VB_MODE_MENU);
    CHK(VbMenuPressed(VB_MENU_BACK), "ATRAS dispara en modo menu");
    CHK(IsGameplayExitPressed(), "IsGameplayExitPressed ve ATRAS");

    /* multi-toque: gas + volante a la vez */
    Vector2 two[2] = { { 868, 440 }, { 76, 444 } };
    VbTestInjectTouch(true, 2, two);
    VbUpdate(VB_MODE_GAME);
    CHK(VbActionDown(INPUT_ACCELERATE), "multi-toque: GAS");
    CHK(VbActionDown(INPUT_LEFT), "multi-toque: IZQ");

    /* desactivado: ignora los toques */
    VbToggle();
    VbUpdate(VB_MODE_GAME);
    CHK(!VbEnabled(), "toggle apaga el overlay");
    CHK(!VbActionDown(INPUT_ACCELERATE), "apagado: GAS inactivo");
    VbToggle();

    /* zonas fuera de rango seguras */
    CHK(!VbMenuPressed((VbMenuZone)99), "zona invalida no crashea");
    CHK(!VbActionDown(-1), "accion invalida no crashea");

    VbTestInjectTouch(false, 0, NULL);
    CloseWindow();
    printf("vbuttons_test: %d fallos\n", fallos);
    return fallos != 0;
}
