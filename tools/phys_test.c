/* C9: harness de regresion de fisica (headless).
 *
 * Umbrales guardianes: si alguien toca car.c y rompe el manejo, esto
 * avisa ANTES de que el admin lo pruebe.
 *   - 0-100 km/h del coche base en rango sano
 *   - frenada 100-0 en rango sano
 *   - lat-g maxima en curva sostenida coherente (ni tren ni patinador)
 *   - handbrake genera deslizamiento (drift)
 *   - marcha atras funciona
 *
 * Uso: ./phys_test [carIndex]
 */
#include <stdlib.h>
#include <stdbool.h>
#include "../include/car.h"
#include "../include/parts.h"
#include <math.h>
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static void SetupCar(Car *c, int carIdx)
{
    CarInit(c);
    const CarBuild *build = PartsBuildFor(carIdx);
    if (build) {
        CarSpec sp;
        PartsCompose(&sp, build);
        CarApplySpec(c, &sp);
    }
    c->position = (Vector3) { 0.0f, 0.5f, 0.0f };
    c->velocity = (Vector3) { 0.0f, 0.0f, 0.0f };
    c->yaw = 0.0f;
    c->yawRate = 0.0f;
    CarSetTerrain(c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
}

int main(int argc, char **argv)
{
    int carIdx = (argc > 1) ? atoi(argv[1]) : 0;
    char buf[128];
    snprintf(buf, sizeof(buf), "coche %d", carIdx);

    Car c;
    SetupCar(&c, carIdx);

    /* 0-100 km/h */
    float t100 = -1.0f;
    float v100 = 0.0f;
    for (float t = 0.0f; t < 25.0f; t += 0.01f) {
        CarTestSetInputs(&c, 0.0f, 1.0f, 0.0f, 0.0f);
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        if (c.absVel >= 27.78f) {
            t100 = t;
            v100 = c.absVel;
            break;
        }
    }
    snprintf(buf, sizeof(buf), "t=%.2f s (v=%.1f m/s)", t100, v100);
    Check("0-100 km/h en rango sano", t100 > 3.0f && t100 < 14.0f, buf);

    /* 100-0 km/h */
    float t0 = -1.0f;
    if (t100 > 0.0f) {
        SetupCar(&c, carIdx);
        c.velocity = (Vector3) { 0.0f, 0.0f, -27.78f };
        for (float t = 0.0f; t < 12.0f; t += 0.01f) {
            CarTestSetInputs(&c, 0.0f, 0.0f, 1.0f, 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            if (c.absVel <= 0.5f) {
                t0 = t;
                break;
            }
        }
    }
    snprintf(buf, sizeof(buf), "t=%.2f s", t0);
    Check("100-0 km/h en rango sano", t0 > 1.5f && t0 < 9.0f, buf);

    /* lat-g en curva sostenida a 20 m/s */
    SetupCar(&c, carIdx);
    c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
    float yaw0 = c.yaw;
    float latG = 0.0f;
    float travel = 0.0f;
    for (float t = 0.0f; t < 4.0f; t += 0.01f) {
        CarTestSetInputs(&c, 1.0f, 0.35f, 0.0f, 0.0f);
        float vx = c.velocity.x, vz = c.velocity.z;
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        travel += sqrtf((c.velocity.x - vx) * (c.velocity.x - vx) +
                        (c.velocity.z - vz) * (c.velocity.z - vz));
        (void)yaw0;
    }
    {
        float dvx = c.velocity.x, dvz = c.velocity.z;
        float speed = sqrtf(dvx * dvx + dvz * dvz);
        float omega = c.yawRate;
        latG = fabsf(speed * omega) / 9.81f;
    }
    snprintf(buf, sizeof(buf), "lat-g=%.2f, desplaz=%.1f m", latG, travel);
    Check("lat-g de curva sostenida coherente",
          latG > 0.05f && latG < 4.0f && travel > 30.0f, buf);

    /* handbrake: deslizamiento detectado */
    SetupCar(&c, carIdx);
    c.velocity = (Vector3) { 0.0f, 0.0f, -22.0f };
    bool drifted = false;
    for (float t = 0.0f; t < 2.0f; t += 0.01f) {
        CarTestSetInputs(&c, 0.9f, 0.0f, 0.0f, 1.0f);
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        if (c.driftAmount > 0.25f) drifted = true;
    }
    snprintf(buf, sizeof(buf), "driftAmount max=%.2f", c.driftAmount);
    Check("handbrake provoca deslizamiento (drift)", drifted, buf);

    /* marcha atras */
    SetupCar(&c, carIdx);
    for (float t = 0.0f; t < 6.0f; t += 0.01f) {
        CarTestSetInputs(&c, 0.0f, 0.0f, 1.0f, 0.0f);
        CarTestStep(&c, 0.01f);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    }
    snprintf(buf, sizeof(buf), "vz=%.2f m/s (delante +)", c.velocity.z);
    Check("frenado total acaba en marcha atras o parado",
          c.velocity.z >= -0.5f, buf);

    /* B7/#29: horquilla cerrada - la linea de lado (ebrake + contra-volante
     * + potencia) no debe ser mas lenta que la de agarrado (frenar y girar) */
    {
        float tGrip = -1.0f, tDrift = -1.0f, vGrip = 0.0f, vDrift = 0.0f;
        {
            Car g;
            SetupCar(&g, carIdx);
            g.velocity = (Vector3) { 0.0f, 0.0f, -22.0f };
            float yaw0 = g.yaw;
            for (float t = 0.0f; t < 8.0f; t += 0.01f) {
                float br = (t < 0.9f) ? 0.85f : 0.0f;
                CarTestSetInputs(&g, 1.0f, (t < 0.9f) ? 0.0f : 1.0f, br, 0.0f);
                CarTestStep(&g, 0.01f);
                CarSetTerrain(&g, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
                if (fabsf(g.yaw - yaw0) > 1.5707963f) {
                    tGrip = t;
                    vGrip = g.absVel;
                    break;
                }
            }
        }
        {
            Car d;
            SetupCar(&d, carIdx);
            d.velocity = (Vector3) { 0.0f, 0.0f, -22.0f };
            float yaw0 = d.yaw;
            for (float t = 0.0f; t < 8.0f; t += 0.01f) {
                float hb = (t < 0.55f) ? 1.0f : 0.0f;
                float st = (t < 0.55f) ? 1.0f : 0.45f;
                CarTestSetInputs(&d, st, 1.0f, 0.0f, hb);
                CarTestStep(&d, 0.01f);
                CarSetTerrain(&d, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
                if (fabsf(d.yaw - yaw0) > 1.5707963f) {
                    tDrift = t;
                    vDrift = d.absVel;
                    break;
                }
            }
        }
        snprintf(buf, sizeof(buf),
                 "agarrado t=%.2f s v=%.1f | de lado t=%.2f s v=%.1f",
                 tGrip, vGrip, tDrift, vDrift);
        Check("horquilla: de lado >= de rapido que agarrado (B7/#29)",
              tGrip > 0.0f && tDrift > 0.0f && tDrift <= tGrip * 1.05f + 0.15f,
              buf);
    }

    /* B7/#29: trompo recuperable sin input perfecto (soltar y esperar) */
    {
        SetupCar(&c, carIdx);
        c.velocity = (Vector3) { 0.0f, 0.0f, -18.0f };
        float betaPeak = 0.0f;
        for (float t = 0.0f; t < 1.0f; t += 0.01f) {
            CarTestSetInputs(&c, 1.0f, 1.0f, 0.0f, 1.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
            float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
            float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
            float beta = atan2f(lvy, fmaxf(fabsf(lvx), 0.01f));
            if (fabsf(beta) > betaPeak) betaPeak = fabsf(beta);
        }
        /* soltar: sin volante y sin acelerar fuerte el trompo se alinea */
        bool recovered = false;
        for (float t = 0.0f; t < 3.0f; t += 0.01f) {
            CarTestSetInputs(&c, 0.0f, 0.4f, 0.0f, 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
            float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
            float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
            float beta = atan2f(lvy, fmaxf(fabsf(lvx), 0.01f));
            if (fabsf(beta) < 0.35f) {
                recovered = true;
                break;
            }
        }
        /* y el coche SIGUE: a fondo recupera velocidad de crucero */
        bool sigue = false;
        for (float t = 0.0f; t < 3.0f; t += 0.01f) {
            CarTestSetInputs(&c, 0.0f, 1.0f, 0.0f, 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            if (c.absVel > 8.0f) {
                sigue = true;
                break;
            }
        }
        snprintf(buf, sizeof(buf), "beta pico=%.0f deg, alineado=%d, sigue=%d",
                 betaPeak * 57.2957795f, (int)recovered, (int)sigue);
        Check("trompo recuperable soltando inputs (B7/#29)",
              betaPeak > 1.0f && recovered && sigue, buf);
    }

    /* determinismo: dos runs con misma semilla -> misma trayectoria */
    Car a, b;
    SetupCar(&a, carIdx);
    SetupCar(&b, carIdx);
    for (float t = 0.0f; t < 3.0f; t += 0.016f) {
        CarTestSetInputs(&a, 0.5f, 0.8f, 0.0f, 0.0f);
        CarTestSetInputs(&b, 0.5f, 0.8f, 0.0f, 0.0f);
        CarTestStep(&a, 0.016f);
        CarTestStep(&b, 0.016f);
        CarSetTerrain(&a, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        CarSetTerrain(&b, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    }
    float dd = sqrtf((a.position.x - b.position.x) * (a.position.x - b.position.x) +
                     (a.position.z - b.position.z) * (a.position.z - b.position.z));
    snprintf(buf, sizeof(buf), "delta=%.6f m", dd);
    Check("integracion determinista", dd < 1e-4f, buf);

    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS",
           g_fails);
    return g_fails == 0 ? 0 : 1;
}
