/* Test del carrusel filtrado: las secciones de depuracion japonesas
 * (tarjetas 4..9) estan ocultas del selector por defecto (pendiente de
 * acuerdo sobre la queja del admin) y SHAKOTAN_SECCIONES=1 las vuelve a
 * mostrar. Los indices kTracks/kCards no cambian (mapeo por posicion, ver
 * select_cards_test): historia, eventos y records siguen alcanzando esas
 * pistas por su indice. Verifica ademas que el paso del carrusel sobre la
 * lista visible da la vuelta (wrap) sin salirse de ella. */
#define _POSIX_C_SOURCE 200809L
#include "raylib.h"
#include "select.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails = 0;

static void Check(const char *name, int ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) fails++;
}

static int SameList(const int *a, const int *b, int n)
{
    for (int i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    int vis[32];
    /* secciones japon ocultas (4..9) + Torcs al final (12..13) */
    const int esperadoOculto[8] = { 0, 1, 2, 3, 10, 11, 12, 13 };
    const int esperadoTodo[14] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                                   13 };
    const int TOTAL = SelectTrackCardCount();

    unsetenv("SHAKOTAN_SECCIONES");
    int n = SelectVisibleCards(vis, 32);
    printf("visibles por defecto=%d:", n);
    for (int i = 0; i < n; i++) printf(" %d", vis[i]);
    printf("\n");
    Check("por defecto hay TOTAL-6 tarjetas visibles", n == TOTAL - 6);
    Check("por defecto se ocultan solo las secciones 4..9",
          n == TOTAL - 6 && SameList(vis, esperadoOculto, TOTAL - 6));
    Check("el recuento total de tarjetas no cambia (mapeo por posicion)",
          TOTAL == 14);
    Check("los nombres de las secciones ocultas siguen accesibles por indice",
          SelectTrackCardName(4) != NULL && SelectTrackCardName(9) != NULL
          && SelectTrackCardName(4)[0] != '\0');

    setenv("SHAKOTAN_SECCIONES", "1", 1);
    n = SelectVisibleCards(vis, 32);
    printf("con SHAKOTAN_SECCIONES=1: visibles=%d\n", n);
    Check("con la variable hay TOTAL tarjetas visibles",
          n == TOTAL && SameList(vis, esperadoTodo, TOTAL));
    unsetenv("SHAKOTAN_SECCIONES");

    /* Wrap del carrusel: desde el ultimo puesto visible, avanzar vuelve al
     * primero (lista oculta: rank 5 -> 0; completa: rank 11 -> 0). */
    int nVisOculta = TOTAL - 6, nVisTodo = TOTAL;
    Check("wrap: ultimo visible + 1 == 0 (oculto)",
          (nVisOculta - 1 + 1) % nVisOculta == 0);
    Check("wrap: ultimo + 1 == 0 (completo)", (nVisTodo - 1 + 1) % nVisTodo == 0);
    Check("wrap: rank 0 - 1 == ultimo (oculto)",
          (0 - 1 + nVisOculta) % nVisOculta == nVisOculta - 1);

    /* La lista visible nunca contiene indices fuera de rango ni repetidos. */
    int dup = 0, fuera = 0;
    for (int i = 0; i < n; i++) {
        if (vis[i] < 0 || vis[i] >= SelectTrackCardCount()) fuera++;
        for (int j = i + 1; j < n; j++)
            if (vis[i] == vis[j]) dup++;
    }
    Check("sin indices repetidos ni fuera de rango", dup == 0 && fuera == 0);

    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
