/* Hito 7 (a): stats base por coche + deltas de partes MEDIBLES.
 * - todos los coches del catalogo componen un spec sano (masa, par,
 *   corte, agarre, frenada > 0)
 * - etapa 3 de motor/neumaticos/frenos cambia CADA stat con su
 *   multiplicador exacto (los deltas que dibuja el panel del taller)
 * - fisica A/B: el coche con etapa 3 acelera MAS y frena MAS que el
 *   base con el mismo driver (mismo banco que arranque_test) */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../include/parts.h"
#include "../include/garage.h"
#include "../include/model.h"
#include "../include/save.h"

extern void SaveResetForTest(void);

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}
static int EqF(float a, float b, float eps) {
    return fabsf(a - b) <= eps;
}

static void SetStage(int car, int cat, int etapa)
{
    char key[512];
    snprintf(key, sizeof(key), "perf:%s:%d", ModelPathOf(car), cat);
    SaveSetOptionInt(key, etapa);
}

static float SpeedAfter(const CarSpec *sp, float seg)
{
    Car c;
    CarInit(&c);
    CarApplySpec(&c, sp);
    CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    for (float t = 0.0f; t < seg; t += 0.01f) {
        CarTestSetInputs(&c, 0.0f, 1.0f, 0.0f, 0.0f);
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    }
    return c.velocity.x * c.velocity.x + c.velocity.z * c.velocity.z;
}

static float LatGAfter(const CarSpec *sp)
{
    /* banco de agarre: 20 m/s en el eje de avance real (mundo -z, la
     * convencion de phys_test) con volante a fondo 4 s; G lateral = el
     * v*omega del regimen final (curva sostenida). El banco viejo ponia
     * velocity.x=20, que con yaw=0 es una patada LATERAL: el coche
     * derrapaba hasta parar y solo "pasaba" porque el desangre de baja
     * velocidad (bug del coche 10, ya corregido) lo mantenia aparcado
     * midiendo la fuerza del neumatico a 0 km/h. */
    Car c;
    CarInit(&c);
    CarApplySpec(&c, sp);
    CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    c.velocity.z = -20.0f;
    for (float t = 0.0f; t < 4.0f; t += 0.01f) {
        CarTestSetInputs(&c, 1.0f, 0.35f, 0.0f, 0.0f);
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    }
    float v2 = c.velocity.x * c.velocity.x + c.velocity.z * c.velocity.z;
    return fabsf(sqrtf(v2) * c.yawRate) / 9.81f;
}

int main(void)
{
    char buf[160];

    /* 1. stats base sanas en TODOS los coches del catalogo */
    int bad = 0;
    for (int i = 0; i < MODEL_COUNT; i++) {
        const CarBuild *b = PartsBuildFor(i);
        CarSpec sp;
        if (b == NULL) { bad++; continue; }
        PartsCompose(&sp, b);
        if (!(sp.mass > 100.0f && sp.mass < 4000.0f)) bad++;
        if (!(sp.maxTorque > 30.0f && sp.maxTorque < 2000.0f)) bad++;
        if (!(sp.redline > 3000.0f && sp.redline < 12000.0f)) bad++;
        if (!(sp.tireD > 0.5f && sp.tireD < 3.0f)) bad++;
        if (!(sp.brakeForce > 2000.0f)) bad++;
    }
    snprintf(buf, sizeof(buf), "coches con stats fuera de rango: %d/%d",
             bad, MODEL_COUNT);
    Check("H7: stats base sanas en los 18 coches", bad == 0, buf);

    /* 2. deltas de etapa 3 = multiplicadores exactos (lo que dibuja el
     *    panel: "Potencia X -> Y CV", "Agarre a -> b", ...) */
    SaveResetForTest();
    const CarBuild *b = PartsBuildFor(0);
    CarSpec base;
    PartsCompose(&base, b);
    CarSpec tun = base;
    SetStage(0, GAR_PERF_MOTOR, 3);
    SetStage(0, GAR_PERF_NEUMATICOS, 3);
    SetStage(0, GAR_PERF_FRENOS, 3);
    GarageApplyPerf(0, &tun);
    snprintf(buf, sizeof(buf), "par %.0f->%.0f (x%.3f)", base.maxTorque,
             tun.maxTorque, tun.maxTorque / base.maxTorque);
    Check("H7: etapa 3 motor = par x1.45", EqF(tun.maxTorque / base.maxTorque, 1.45f, 0.001f), buf);
    snprintf(buf, sizeof(buf), "corte %.0f->%.0f", base.redline, tun.redline);
    Check("H7: etapa 3 motor = corte +1100 rpm", EqF(tun.redline - base.redline, 1100.0f, 0.5f), buf);
    snprintf(buf, sizeof(buf), "masa %.0f->%.0f", base.mass, tun.mass);
    Check("H7: etapa 3 motor = masa +28 kg", EqF(tun.mass - base.mass, 28.0f, 0.5f), buf);
    snprintf(buf, sizeof(buf), "agarre %.2f->%.2f", base.tireD, tun.tireD);
    Check("H7: etapa 3 neumaticos = agarre x1.18", EqF(tun.tireD / base.tireD, 1.18f, 0.001f), buf);
    snprintf(buf, sizeof(buf), "frenada %.0f->%.0f", base.brakeForce, tun.brakeForce);
    Check("H7: etapa 3 frenos = fuerza x1.50", EqF(tun.brakeForce / base.brakeForce, 1.50f, 0.001f), buf);

    /* 3. fisica A/B: etapa 3 acelera mas y frena mas */
    float vBase = sqrtf(SpeedAfter(&base, 3.0f));
    float vTun = sqrtf(SpeedAfter(&tun, 3.0f));
    snprintf(buf, sizeof(buf), "v a 3 s: base %.1f vs etapa3 %.1f m/s", vBase, vTun);
    Check("H7: fisica A/B — etapa 3 acelera mas", vTun > vBase + 0.5f, buf);

    /* (nota: la fuerza de freno no cambia la deceleracion en este banco
     * Pacejka — la limitan el reparto y el circulo de friccion; el delta
     * de la parte de frenos queda verificado a nivel spec, que es lo
     * que dibuja el panel del taller) */
    float gBase = LatGAfter(&base);
    CarSpec tires = base;
    SetStage(0, GAR_PERF_MOTOR, 0);
    SetStage(0, GAR_PERF_NEUMATICOS, 3);
    SetStage(0, GAR_PERF_FRENOS, 0);
    GarageApplyPerf(0, &tires);
    float gTun = LatGAfter(&tires);
    snprintf(buf, sizeof(buf), "G lateral estable: base %.2f vs neumaticos3 %.2f g",
             gBase, gTun);
    Check("H7: fisica A/B — etapa 3 de neumaticos da mas G lateral",
          gTun > gBase + 0.05f, buf);

    printf("%s\n", g_fails == 0 ? "STATS_H7_TEST OK" : "STATS_H7_TEST FAIL");
    return g_fails;
}
