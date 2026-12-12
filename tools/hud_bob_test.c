/* Hito 3 (HUD vivo): A/B numerico de la geometria del HUD a 2 velocidades.
 * - parado (v=0) el HUD no se mueve (offset 0)
 * - a baja velocidad el desplazamiento es minimo; a alta velocidad con
 *   G lateral el desplazamiento crece (A/B medible)
 * - la respiracion de nitro cambia el eje Y respecto al mismo instante
 *   sin nitro (A/B nitro on/off)
 * - SUTIL (CONTRATO-UI): offset acotado por HUD_BOB_MAX_OFF y rotacion
 *   por HUD_BOB_MAX_ROT incluso con G al limite y roll maximo. */
#include <math.h>
#include <stdio.h>
#include "../include/hud.h"

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static float MaxAbsOff(const HudBob *b)
{
    return fmaxf(fabsf(b->px), fabsf(b->py));
}

int main(void)
{
    char buf[160];

    /* parado: sin velocidad no hay bamboleo */
    HudBob b;
    HudBobReset(&b);
    Vector2 off = { 0, 0 };
    for (int i = 0; i < 600; i++)
        HudBobStep(&b, 0.0f, 1.5f, -1.0f, 0.10f, false,
                   i * 0.016f, 0.016f, &off, NULL);
    snprintf(buf, sizeof(buf), "off=(%.2f, %.2f)", off.x, off.y);
    Check("H3: parado el HUD no se mueve (vNorm=0)",
          fabsf(off.x) < 0.01f && fabsf(off.y) < 0.01f, buf);

    /* A/B a 2 velocidades: misma curva (G lateral 1.5 sostenido) a
     * vNorm=0.15 (6 m/s) y vNorm=1.0 (40 m/s) */
    HudBob bl, bh;
    HudBobReset(&bl);
    HudBobReset(&bh);
    float maxLo = 0.0f, maxHi = 0.0f;
    for (int i = 0; i < 600; i++) {
        HudBobStep(&bl, 0.15f, 1.5f, 0.0f, 0.0f, false,
                   i * 0.016f, 0.016f, &off, NULL);
        if (MaxAbsOff(&bl) > maxLo) maxLo = MaxAbsOff(&bl);
        HudBobStep(&bh, 1.00f, 1.5f, 0.0f, 0.0f, false,
                   i * 0.016f, 0.016f, &off, NULL);
        if (MaxAbsOff(&bh) > maxHi) maxHi = MaxAbsOff(&bh);
    }
    snprintf(buf, sizeof(buf), "maxOff 6 m/s=%.2f px vs 40 m/s=%.2f px",
             maxLo, maxHi);
    Check("H3: A/B 2 velocidades — el HUD se transforma con la velocidad",
          maxHi > maxLo * 2.0f && maxLo > 0.05f && maxHi > 1.0f, buf);

    /* nitro on/off en el mismo instante: la respiracion cambia el eje Y */
    HudBob bn, bs;
    HudBobReset(&bn);
    HudBobReset(&bs);
    float maxDy = 0.0f;
    for (int i = 0; i < 600; i++) {
        Vector2 on = { 0, 0 }, sil = { 0, 0 };
        HudBobStep(&bn, 1.0f, 0.0f, 0.0f, 0.0f, true,
                   i * 0.016f, 0.016f, &on, NULL);
        HudBobStep(&bs, 1.0f, 0.0f, 0.0f, 0.0f, false,
                   i * 0.016f, 0.016f, &sil, NULL);
        float dy = fabsf(on.y - sil.y);
        if (dy > maxDy) maxDy = dy;
    }
    snprintf(buf, sizeof(buf), "maxDeltaY nitro=%.2f px", maxDy);
    Check("H3: respiracion de nitro visible pero sutil (0.5-6 px)",
          maxDy > 0.5f && maxDy < 6.0f, buf);

    /* sutil: acotado al peor caso (G y roll al limite, 10 s) */
    HudBob bw;
    HudBobReset(&bw);
    float maxOff = 0.0f, maxRot = 0.0f;
    for (int i = 0; i < 625; i++) {
        float rot = 0.0f;
        HudBobStep(&bw, 1.0f, 2.0f, -2.0f, 0.30f, true,
                   i * 0.016f, 0.016f, &off, &rot);
        if (MaxAbsOff(&bw) > maxOff) maxOff = MaxAbsOff(&bw);
        if (fabsf(rot) > maxRot) maxRot = fabsf(rot);
    }
    snprintf(buf, sizeof(buf), "peor caso: maxOff=%.2f/%.0f px maxRot=%.4f/%.2f rad",
             maxOff, HUD_BOB_MAX_OFF, maxRot, HUD_BOB_MAX_ROT);
    Check("H3: legibilidad garantizada — offset y rotacion acotados",
          maxOff <= HUD_BOB_MAX_OFF + 0.001f && maxRot <= HUD_BOB_MAX_ROT + 0.001f,
          buf);

    /* determinismo: mismas entradas -> mismas salidas */
    HudBob b1, b2;
    HudBobReset(&b1);
    HudBobReset(&b2);
    for (int i = 0; i < 300; i++) {
        HudBobStep(&b1, 0.7f, 0.8f, -0.4f, 0.03f, false,
                   i * 0.016f, 0.016f, &off, NULL);
        HudBobStep(&b2, 0.7f, 0.8f, -0.4f, 0.03f, false,
                   i * 0.016f, 0.016f, &off, NULL);
    }
    snprintf(buf, sizeof(buf), "d1=%.6f d2=%.6f", b1.px - b2.px, b1.py - b2.py);
    Check("H3: determinismo del muelle (misma entrada, misma salida)",
          fabsf(b1.px - b2.px) < 1e-5f && fabsf(b1.py - b2.py) < 1e-5f, buf);

    printf("%s\n", g_fails == 0 ? "HUD_BOB_TEST OK" : "HUD_BOB_TEST FAIL");
    return g_fails;
}
