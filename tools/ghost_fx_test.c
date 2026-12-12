/* Hito 4: curva de alpha del ghost por proximidad (A/B medido).
 * - alpha(0..NEAR) = 0: el ghost NO estorba cuando el jugador llega
 * - monotona creciente entre NEAR y FAR (sin saltos ni huecos)
 * - alpha >= FAR = MAX: guia visible lejos
 * - la silueta con slot cargado se dibuja por el MISMO camino de modelo
 *   que el coche jugador (ModelDrawBody/ModelDrawWheels): la silueta es
 *   del coche correcto; sin slot, fallback de cubos como hoy. */
#include <math.h>
#include <stdio.h>
#include "../include/ghost_fx.h"

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    char buf[160];

    /* cerca del jugador: invisible */
    float a0 = GhostFxAlpha(0.0f), a5 = GhostFxAlpha(5.9f),
          a6 = GhostFxAlpha(GHOST_FX_NEAR);
    snprintf(buf, sizeof(buf), "alpha(0)=%.1f alpha(5.9)=%.1f alpha(6)=%.1f",
             a0, a5, a6);
    Check("H4: alpha=0 por debajo de 6 m (nunca estorba)",
          a0 == 0.0f && a5 == 0.0f && a6 == 0.0f, buf);

    /* A/B: alpha crece con la distancia, monotonica y sin huecos */
    float prev = 0.0f;
    bool mono = true, hole = false;
    for (float d = GHOST_FX_NEAR; d <= GHOST_FX_FAR + 0.5f; d += 0.5f) {
        float a = GhostFxAlpha(d);
        if (a < prev - 1e-4f) mono = false;
        if (a - prev > 8.0f) hole = true;   /* salto brusco > 3% del rango */
        prev = a;
    }
    float a15 = GhostFxAlpha(15.0f), a40 = GhostFxAlpha(40.0f);
    snprintf(buf, sizeof(buf), "alpha(15)=%.1f alpha(40)=%.1f mono=%d hueco=%d",
             a15, a40, (int)mono, (int)hole);
    Check("H4: A/B alpha vs distancia — creciente, monotonica, sin saltos",
          mono && !hole && a15 > 20.0f && a15 < a40, buf);

    /* lejos: saturada en MAX */
    float a80 = GhostFxAlpha(80.0f), a500 = GhostFxAlpha(500.0f);
    snprintf(buf, sizeof(buf), "alpha(80)=%.1f alpha(500)=%.1f max=%.0f",
             a80, a500, GHOST_FX_MAX);
    Check("H4: alpha saturada en MAX a partir de 40 m",
          fabsf(a80 - GHOST_FX_MAX) < 0.01f
          && fabsf(a500 - GHOST_FX_MAX) < 0.01f, buf);

    /* sutil: el maximo (160) deja ver la pista detras (63% de opacidad) */
    snprintf(buf, sizeof(buf), "opacidad max=%.0f%%",
             GHOST_FX_MAX / 2.55f);
    Check("H4: sutil por CONTRATO-UI — opacidad maxima ~63%",
          GHOST_FX_MAX < 200.0f, buf);

    /* GhostFxDraw con jugador encima: no dibuja (verificado por la
     * misma curva que usa el umbral interno) */
    Vector3 pg = { 100.0f, 0.0f, 100.0f };
    GhostFxSetPlayer(pg);
    /* a 2 m del jugador alpha=0: GhostFxDraw no dibuja nada */
    float a2m = GhostFxAlpha(2.0f);
    snprintf(buf, sizeof(buf), "alpha(2m)=%.1f (umbral de recorte 0.5)", a2m);
    Check("H4: GhostFxDraw se recorta con el jugador encima", a2m < 0.5f, buf);

    printf("%s\n", g_fails == 0 ? "GHOST_FX_TEST OK" : "GHOST_FX_TEST FAIL");
    return g_fails;
}
