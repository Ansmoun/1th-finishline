/* A1: telemetria de drift en 3 curvas tipo, con y sin potencia.
 * Criterio de la orden: el coche NO se endereza al acelerar en drift
 * asentado. Protocolo por curva: entrada a v0, pulso de freno de mano
 * para iniciar el derrape, volante de sosten; ventana de 1.5 s tras el
 * pulso. Tres reglones de acelerador: crucero (mantiene v0: el equilibrio
 * de un drift asentado, drive>0), a fondo (th=1, informativo: el coche
 * acelera y sale con grip, fisica honesta) y sin potencia (th=0).
 * Se reporta beta/yawRate/slipRear medios y maximos de la ventana.
 */
#include <stdio.h>
#include <math.h>
#include "../include/car.h"
#include "../include/parts.h"

static float clampf2(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

typedef struct {
    const char *nombre;
    float v0;        /* velocidad de entrada (m/s) */
    float steerInit; /* volante en el pulso de hb */
    float steerHold; /* volante de sosten */
    float hbTime;    /* duracion del pulso */
} Curva;

static void Run(const Curva *cv, int modo, float *betaMean, float *betaMax,
                float *yawMax, float *slipMax, float *vEnd) {
    Car c;
    CarInit(&c);
    const CarBuild *b = PartsBuildFor(0);
    if (b) { CarSpec sp; PartsCompose(&sp, b); CarApplySpec(&c, &sp); }
    c.position = (Vector3){0, 0.5f, 0};
    c.velocity = (Vector3){0, 0, -cv->v0};
    c.absVel = cv->v0;
    c.yaw = 0.0f; c.yawRate = 0.0f;
    CarSetTerrain(&c, 0, 0, 0, 0, 0, true);
    float sum = 0.0f;
    int n = 0;
    *betaMax = *yawMax = *slipMax = 0.0f;
    for (float t = 0.0f; t < cv->hbTime + 1.5f; t += 0.01f) {
        float hb = (t < cv->hbTime) ? 1.0f : 0.0f;
        float st = (t < cv->hbTime) ? cv->steerInit : cv->steerHold;
        float th = 0.0f;
        if (modo == 1) {          /* crucero: sostiene v0 con drive>0 */
            float vx = c.velocityLocal.x;
            th = clampf2(0.25f + 0.10f * (cv->v0 - vx), 0.0f, 1.0f);
        } else if (modo == 2)     /* a fondo */
            th = 1.0f;
        CarTestSetInputs(&c, st, th, 0.0f, hb);
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0, 0, 0, 0, 0, true);
        if (t >= cv->hbTime) {
            Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
            float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
            float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
            float beta = fabsf(atan2f(lvy, fmaxf(fabsf(lvx), 0.01f)));
            sum += beta; n++;
            if (beta > *betaMax) *betaMax = beta;
            if (fabsf(c.yawRate) > *yawMax) *yawMax = fabsf(c.yawRate);
            if (fabsf(c.slipRear) > *slipMax) *slipMax = fabsf(c.slipRear);
        }
    }
    *betaMean = (n > 0) ? sum / n : 0.0f;
    *vEnd = c.absVel;
}

int main(void) {
    const Curva curvas[] = {
        { "horquilla (v=16)", 16.0f, 0.95f, 0.60f, 0.45f },
        { "media (v=20)",     20.0f, 0.80f, 0.45f, 0.45f },
        { "rapida (v=26)",    26.0f, 0.60f, 0.30f, 0.40f },
    };
    printf("%-16s | %-30s | %-30s | %-30s\n", "curva",
           "crucero (drive>0)", "a fondo (th=1)", "sin potencia (th=0)");
    int fails = 0;
    for (int i = 0; i < 3; i++) {
        float bm, bx, ym, sm, ve, bmF, bxF, ymF, smF, veF, bm0, bx0, ym0, sm0, ve0;
        Run(&curvas[i], 1, &bm, &bx, &ym, &sm, &ve);
        Run(&curvas[i], 2, &bmF, &bxF, &ymF, &smF, &veF);
        Run(&curvas[i], 0, &bm0, &bx0, &ym0, &sm0, &ve0);
        bool ok = bm > 0.22f;
        if (!ok) fails++;
        printf("%-16s | b=%3.0f/%3.0f y=%3.1f v=%2.0f | b=%3.0f/%3.0f y=%3.1f v=%2.0f | b=%3.0f/%3.0f y=%3.1f v=%2.0f | %s\n",
               curvas[i].nombre,
               bm * 57.2957795f, bx * 57.2957795f, ym, ve,
               bmF * 57.2957795f, bxF * 57.2957795f, ymF, veF,
               bm0 * 57.2957795f, bx0 * 57.2957795f, ym0, ve0,
               ok ? "sostiene" : "ENDEREZA (FALLO)");
    }
    if (fails == 0)
        printf("TELEMETRIA OK: con potencia (drive>0) el drift asentado se sostiene en las 3 curvas\n");
    return fails;
}
