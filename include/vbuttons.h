#ifndef VBUTTONS_H
#define VBUTTONS_H

#include "raylib.h"
#include <stdbool.h>

/* Botones virtuales (tactil). Modo juego: cluster izquierdo de direccion,
   cluster derecho de pedales + freno de mano + nitro, pausa arriba-derecha.
   Modo menus: fila de navegacion abajo (izq/abajo/arriba/der + OK) y
   ATRAS arriba-izquierda. En Android activado por defecto; en escritorio
   se alterna con F5 (el raton cuenta como primer punto de tacto). */

typedef enum {
    VB_MODE_MENU = 0,
    VB_MODE_GAME
} VbMode;

/* Zonas de menus (flancos, un disparo por toque) */
typedef enum {
    VB_MENU_LEFT = 0,
    VB_MENU_RIGHT,
    VB_MENU_UP,
    VB_MENU_DOWN,
    VB_MENU_CONFIRM,
    VB_MENU_BACK,
    VB_MENU_COUNT
} VbMenuZone;

void VbInit(void);
/* mode: que familia de zonas esta activa este frame. Se llama una vez por
   frame, antes de la actualizacion de estado. */
void VbUpdate(VbMode mode);
bool VbEnabled(void);
void VbToggle(void);

/* Conduccion (mantenido mientras el dedo pisa la zona) */
bool VbActionDown(int action); /* GameAction de input.h */

/* Flancos de menus (se consumen en el mismo frame) */
bool VbMenuPressed(VbMenuZone zone);

/* Pausa en carrera (flanco; lo consume IsGameplayExitPressed) */
bool VbPausePressed(void);

void VbDraw(VbMode mode);

/* Solo para harnesses: inyecta puntos de tacto sinteticos que VbUpdate
   usa en vez de los reales (mismo patron que InputVirtualSetEnabled en
   input.h para las acciones). */
void VbTestInjectTouch(bool on, int count, const Vector2 *pts);

#endif
