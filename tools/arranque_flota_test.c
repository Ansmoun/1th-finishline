/* Bateria de arrancada de TODA la flota (MODEL_COUNT coches).
 * Regresion del bug del desangre de baja velocidad (2026-12-12): el
 * desangre (CAR_LOW_VX_BLEED bajo CAR_LOW_VX_THRESH) aplicado con
 * traccion creaba el punto fijo vx = a/BLEED, y todo coche con
 * aceleracion de arranque < 0.6*6 = 3.6 m/s^2 quedaba clavado a ~2 km/h
 * con gas a fondo PARA SIEMPRE (coche 10: 1.9 km/h eternos).
 *
 * Check por coche: con gas a fondo desde parado sobre asfalto plano,
 * alcanza 100 km/h en < 15 s (la flota actual mide 1.8-9.2 s; el margen
 * cubre FWD de 1.2 t y futuros coches lentos sin dejar pasar un coche
 * atascado, que nunca llega). Y con freno a fondo (el pedal de reversa)
 * entra en reversing y supera 2 m/s en 3 s: el desangre dividido no
 * puede crear el mismo punto fijo en el sentido atras.
 */
#include "raylib.h"
#include "car.h"
#include "parts.h"
#include "model.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

extern void CarTestSetInputs(Car *, float, float, float, float);
extern void CarTestStep(Car *, float);

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    int fails = 0;
    float tMin = 1e9f, tMax = 0.0f;
    for (int i = 0; i < MODEL_COUNT; i++) {
        const CarBuild *b = PartsBuildFor(i);
        if (b == NULL) {
            printf("FAIL: coche %d sin build\n", i);
            fails++;
            continue;
        }
        CarSpec sp;
        PartsCompose(&sp, b);
        Car c;
        CarInit(&c);
        CarApplySpec(&c, &sp);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        float t100 = -1.0f;
        for (float t = 0.0f; t < 30.0f; t += 1.0f / 120.0f) {
            CarTestSetInputs(&c, 0.0f, 1.0f, 0.0f, 0.0f);
            CarTestStep(&c, 1.0f / 120.0f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            if (t100 < 0.0f && c.absVel * 3.6f >= 100.0f) t100 = t;
        }
        int ok = t100 > 0.0f && t100 < 15.0f;
        if (!ok) fails++;
        else {
            if (t100 < tMin) tMin = t100;
            if (t100 > tMax) tMax = t100;
        }
        printf("%s: coche %d 0-100 en %.1f s\n",
               ok ? "OK  " : "FAIL", i, t100 > 0.0f ? t100 : -1.0f);
        if (!ok) continue;
        /* reversa: freno a fondo desde parado 3 s */
        CarInit(&c);
        CarApplySpec(&c, &sp);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        for (float t = 0.0f; t < 3.0f; t += 1.0f / 120.0f) {
            CarTestSetInputs(&c, 0.0f, 0.0f, 1.0f, 0.0f);
            CarTestStep(&c, 1.0f / 120.0f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        }
        int okRev = c.reversing == 1 && c.velocityLocal.x < -2.0f;
        if (!okRev) fails++;
        printf("%s: coche %d reversa vx=%.2f m/s reversing=%d\n",
               okRev ? "OK  " : "FAIL", i, c.velocityLocal.x, c.reversing);
    }
    printf("RANGO flota: %.1f - %.1f s\n", tMin, tMax);
    printf("%s (%d fallos)\n", fails == 0 ? "ARRANQUE_FLOTA_TEST OK"
                                           : "ARRANQUE_FLOTA_TEST FAIL",
           fails);
    return fails;
}
