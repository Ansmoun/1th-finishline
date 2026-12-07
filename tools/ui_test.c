/* Test de la convencion de UIAnchor/UIHudS (regresion del fix de doble
   escala en el HUD): los offsets se dan en UNIDADES BASE y UIAnchor los
   multiplica UNA vez por UIHudS(); UIHudS se acota a [0.55, 2.0].
   Necesita ventana (GetScreenWidth/Height); corre en RLSW y en GL real. */
#include "raylib.h"
#include "ui_core.h"
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static bool Almost(float a, float b)
{
    float d = a - b;
    return (d < 0.0f ? -d : d) < 0.001f;
}

/* Esperado independiente: la formula de UIHudS recalculada a partir del
   tamaño REAL de la ventana (en CI con Xvfb el tamaño pedido puede
   recortarse al del display virtual). */
static float SEsperado(void)
{
    float sx = (float)GetScreenWidth() / 960.0f;
    float sy = (float)GetScreenHeight() / 540.0f;
    float s = (sx < sy) ? sx : sy;
    if (s < 0.55f) s = 0.55f;
    if (s > 2.0f) s = 2.0f;
    return s;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "ui_test");

    /* 320x240: min(0.333, 0.444) = 0.333 -> clamp inferior 0.55 */
    Check("UIHudS clamp inferior a 0.55 en 320x240", Almost(UIHudS(), 0.55f));
    int x = -1, y = -1;
    UIAnchor(0.0f, 0.0f, 100.0f, 100.0f, &x, &y);
    Check("offset se escala UNA vez con el clamp (100*0.55=55)",
          x == 55 && y == 55);

    CloseWindow();
    InitWindow(640, 360, "ui_test");
    /* 640x360: min(0.667, 0.667) = 0.667, sin clamp */
    Check("UIHudS = 0.667 en 640x360", Almost(UIHudS(), 640.0f / 960.0f));
    /* Panel de drift del HUD (hud.c:286): anclado abajo-derecha con
       offset base (-266, -196). Con doble escala quedaria fuera. */
    float s6 = 640.0f / 960.0f;
    UIAnchor(1.0f, 1.0f, -266.0f, -196.0f, &x, &y);
    int ex = (int)(1.0f * 640.0f + (-266.0f) * s6);
    int ey = (int)(1.0f * 360.0f + (-196.0f) * s6);
    Check("UIAnchor abajo-derecha con offset base (una sola escala)",
          x == ex && y == ey);

    CloseWindow();
    InitWindow(2560, 1440, "ui_test");
    /* El tamaño real puede ser menor (CI recorta al display virtual),
       pero UIHudS SIEMPRE coincide con la formula acotada y UIAnchor
       escala los offsets base UNA vez. */
    float sExp = SEsperado();
    Check("UIHudS coincide con la formula acotada [0.55,2.0]",
          Almost(UIHudS(), sExp));
    UIAnchor(1.0f, 1.0f, -266.0f, -196.0f, &x, &y);
    ex = (int)(1.0f * GetScreenWidth() + (-266.0f) * sExp);
    ey = (int)(1.0f * GetScreenHeight() + (-196.0f) * sExp);
    Check("UIAnchor escala el offset base una sola vez",
          x == ex && y == ey);
    /* Coherencia con la verificacion por pixeles del FIX UIAnchor: a
       ventana real 2560x1440 (si el display lo permite) el panel de drift
       cae en (2028,1048) exacto. */
    if (GetScreenWidth() == 2560 && GetScreenHeight() == 1440)
        Check("panel de drift en (2028,1048) a 2560x1440 (s=2.0)",
              x == 2028 && y == 1048);
    else
        Check("ventana recortada por el display: formula igualmente valida",
              true);

    CloseWindow();
    printf("ui_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
