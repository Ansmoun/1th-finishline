/* Test U10: mapping de acciones de input (src/input.c). Defaults WASD,
   roundtrip de remapeo en runtime (la persistencia del save la cubre
   save_test) y guardas de rango (GetActionKey=0, SetActionKey no-op).
   Sin GL ni ventana. */
#include "input.h"
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void)
{
    InitInputSystem();

    Check("acelerar por defecto = W", GetActionKey(INPUT_ACCELERATE) == KEY_W);
    Check("frenar por defecto = S", GetActionKey(INPUT_BRAKE) == KEY_S);
    Check("izquierda por defecto = A", GetActionKey(INPUT_LEFT) == KEY_A);
    Check("derecha por defecto = D", GetActionKey(INPUT_RIGHT) == KEY_D);
    Check("freno de mano por defecto = SPACE",
          GetActionKey(INPUT_HANDBRAKE) == KEY_SPACE);
    Check("nitro por defecto = SHIFT izq",
          GetActionKey(INPUT_NITRO) == KEY_LEFT_SHIFT);

    SetActionKey(INPUT_ACCELERATE, KEY_UP);
    Check("remapeo en runtime: acelerar = flecha arriba",
          GetActionKey(INPUT_ACCELERATE) == KEY_UP);
    SetActionKey(INPUT_ACCELERATE, KEY_W);
    Check("restaurar remapeo", GetActionKey(INPUT_ACCELERATE) == KEY_W);

    SetActionKey(-1, KEY_X);
    SetActionKey(INPUT_ACTION_COUNT, KEY_X);
    Check("SetActionKey fuera de rango es no-op (defaults intactos)",
          GetActionKey(INPUT_BRAKE) == KEY_S);
    Check("GetActionKey fuera de rango devuelve 0",
          GetActionKey(-1) == 0 && GetActionKey(INPUT_ACTION_COUNT) == 0);

    printf("input_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
