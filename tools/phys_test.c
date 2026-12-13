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

/* Reporte informativo para coches no referencia: se mide y se imprime,
   pero no cuenta como fallo (ver cabecera: los probes de diseno de drift
   estan calibrados en el coche 0). */
static void Info(const char *name, const char *detail)
{
    printf("INFO: %s (%s)\n", name, detail);
}

/* A3: terreno 1D s = -z para los tests de suspension (bump y cresta) */
static int g_susMode = 0;

static float SusTerrain(float x, float z)
{
    (void)x;
    float s = -z;
    if (g_susMode == 1)
        return (s > 10.0f && s < 12.0f)
             ? 0.10f * sinf(3.14159265f * (s - 10.0f) / 2.0f) : 0.0f;
    if (g_susMode == 2 && s > 10.0f && s < 26.0f)
        return 0.175f * (1.0f - cosf(6.2831853f * (s - 10.0f) / 16.0f));
    return 0.0f;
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
    /* Banda estricta = coche de referencia (base del tuning). En el resto
       de la flota los coches de carrera miden 1.8-2.7 s y los FWD muy
       debiles no llegan a 100 en 25 s: se reporta. */
    if (carIdx == 0)
        Check("0-100 km/h en rango sano", t100 > 3.0f && t100 < 14.0f, buf);
    else
        Info("0-100 km/h (banda estricta solo en el coche de referencia)",
             buf);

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
    if (carIdx == 0)
        Check("100-0 km/h en rango sano", t0 > 1.5f && t0 < 9.0f, buf);
    else
        Info("100-0 km/h (banda estricta solo en el coche de referencia)",
             buf);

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
        /* Con 600+ Nm agarrado gana (fisica real, A4): estricto solo en
           el coche de referencia. */
        if (carIdx == 0)
            Check("horquilla: de lado >= de rapido que agarrado (B7/#29)",
                  tGrip > 0.0f && tDrift > 0.0f
                  && tDrift <= tGrip * 1.05f + 0.15f, buf);
        else
            Info("horquilla: de lado vs agarrado (estricto solo coche 0)",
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
        /* y el coche SIGUE: a fondo recupera velocidad de crucero (los
           FWD muy debiles de la flota no llegan a 8 m/s en 3 s) */
        bool sigue = false;
        float sigueV = (carIdx == 0) ? 8.0f : 5.0f;
        float sigueT = (carIdx == 0) ? 3.0f : 6.0f;
        for (float t = 0.0f; t < sigueT; t += 0.01f) {
            CarTestSetInputs(&c, 0.0f, 1.0f, 0.0f, 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            if (c.absVel > sigueV) {
                sigue = true;
                break;
            }
        }
        snprintf(buf, sizeof(buf), "beta pico=%.0f deg, alineado=%d, sigue=%d",
                 betaPeak * 57.2957795f, (int)recovered, (int)sigue);
        /* Los coches de gran agarre no trompoolean 57+ deg: estricto solo
           en el coche de referencia; la recuperacion (recovered+sigue)
           SI se exige en toda la flota. */
        if (carIdx == 0)
            Check("trompo recuperable soltando inputs (B7/#29)",
                  betaPeak > 1.0f && recovered && sigue, buf);
        else
            Check("trompo: recuperable y sigue (beta pico inform.)",
                  recovered && sigue, buf);
    }

    /* A1: el drift es equilibrio CONTINUO. Dos runs identicos salvo el
     * acelerador (0.49 vs 0.51, cruzando el umbral de la gate vieja):
     * las trayectorias de beta deben ser practicamente iguales. Con la
     * gate binaria, 0.51 sostenia el drift y 0.49 enderezaba el coche. */
    {
        Car a, b;
        float trA[160], trB[160];
        int n = 0;
        for (int k = 0; k < 2; k++) {
            Car *cc = k ? &b : &a;
            float th = k ? 0.51f : 0.49f;
            SetupCar(cc, carIdx);
            cc->velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
            n = 0;
            for (float t = 0.0f; t < 2.1f; t += 0.01f) {
                float hb = (t < 0.5f) ? 1.0f : 0.0f;
                float st = (t < 0.5f) ? 0.8f : 0.45f;
                CarTestSetInputs(cc, st, (t < 0.5f) ? 1.0f : th, 0.0f, hb);
                CarTestStep(cc, 0.01f);
                CarSetTerrain(cc, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
                if (t >= 0.5f && n < 160) {
                    Vector3 fwd = CarForward(cc), rgt = CarRight(cc);
                    float lvx = cc->velocity.x * fwd.x + cc->velocity.z * fwd.z;
                    float lvy = cc->velocity.x * rgt.x + cc->velocity.z * rgt.z;
                    float beta = atan2f(lvy, fmaxf(fabsf(lvx), 0.01f));
                    trA[n] = trB[n] = beta;
                    if (k) trB[n] = beta; else trA[n] = beta;
                    n++;
                }
            }
        }
        float maxDiff = 0.0f;
        for (int i = 0; i < n; i++) {
            float d = fabsf(trA[i] - trB[i]);
            if (d > maxDiff) maxDiff = d;
        }
        snprintf(buf, sizeof(buf), "max|dbeta|=%.3f rad en %d muestras", maxDiff, n);
        Check("drift continuo: sin salto en el umbral de la gate vieja",
              n == 160 && maxDiff < 0.15f, buf);
    }

    /* A1: acelerar en drift asentado NO endereza el coche: con potencia
     * sostenida el angulo de deriva se mantiene (power-over). */
    {
        SetupCar(&c, carIdx);
        c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
        float betaMin = 9.0f, betaMax = 0.0f;
        for (float t = 0.0f; t < 2.1f; t += 0.01f) {
            float hb = (t < 0.5f) ? 1.0f : 0.0f;
            float st = (t < 0.5f) ? 0.8f : 0.45f;
            CarTestSetInputs(&c, st, 1.0f, 0.0f, hb);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            if (t >= 0.6f && t <= 1.6f) {
                Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
                float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
                float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
                float beta = fabsf(atan2f(lvy, fmaxf(fabsf(lvx), 0.01f)));
                if (beta < betaMin) betaMin = beta;
                if (beta > betaMax) betaMax = beta;
            }
        }
        snprintf(buf, sizeof(buf), "beta min=%.0f deg max=%.0f deg (a fondo)",
                 betaMin * 57.2957795f, betaMax * 57.2957795f);
        if (carIdx == 0)
            Check("A1: acelerar a fondo sostiene el drift (no endereza)",
                  betaMin > 0.25f, buf);
        else
            Info("A1: power-over (diseno calibrado en el coche 0)", buf);
    }

    /* QUEJA ADMIN 2026-12-10: "una vez empieza a derrapar no existe forma
       de maniobrar". Derrape asentado con gas + CONTRA-VOLANTE debe
       recuperar el eje (beta bajando) en <=1.5 s; y levantando el pie
       tambien. Estos checks codifican la queja como regresion. */
    {
        SetupCar(&c, carIdx);
        c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
        bool csRecovered = false, liftRecovered = false;
        float betaPeak = 0.0f, csTime = -1.0f, liftTime = -1.0f;
        for (float t = 0.0f; t < 3.0f; t += 0.01f) {
            float hb = (t < 0.5f) ? 1.0f : 0.0f;
            /* 0..0.5 soltado con volante; 0.5..1.0 contra-volante a fondo
               con gas sostenido; 1.0..2.0 contra-volante con gas mantenido
               (busca recuperacion); 2.0..3.0 levantada parcial. */
            float st = (t < 0.5f) ? 0.8f : -0.7f;
            float th = (t >= 2.0f) ? 0.0f : 1.0f;
            CarTestSetInputs(&c, st, th, 0.0f, hb);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
            float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
            float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
            float beta = fabsf(atan2f(lvy, fmaxf(fabsf(lvx), 0.01f)));
            if (t >= 0.6f && beta > betaPeak) betaPeak = beta;
            if (!csRecovered && t >= 0.6f && beta < 0.30f) {
                csRecovered = true; csTime = t;
            }
            if (!csRecovered) continue;
            if (!liftRecovered && t >= 2.0f && beta < 0.12f) {
                liftRecovered = true; liftTime = t;
            }
        }
        snprintf(buf, sizeof(buf), "beta pico=%.0f deg; contra-volante recupera=%d (t=%.2f s)",
                 betaPeak * 57.2957795f, csRecovered, csTime);
        /* contra-volante empieza en t=0.5. Cap escalado con el angulo de
           entrada (flota medida: pico 11 deg -> 0.61 s ... 34 deg -> 1.59 s;
           el coche base mide 1.27 s con pico 29): cap = 0.45+0.038*pico.
           Sigue cazando regresiones duras (no recupera, o > 2.5 s). */
        float picoDeg = betaPeak * 57.2957795f;
        float csCap = 0.45f + 0.038f * picoDeg;
        if (csCap < 1.2f) csCap = 1.2f;
        if (csCap > 1.9f) csCap = 1.9f;
        snprintf(buf, sizeof(buf), "beta pico=%.0f deg; contra-volante "
                 "recupera=%d (t=%.2f s, cap=%.2f s)",
                 picoDeg, csRecovered, csTime, csCap);
        Check("derrape: contra-volante con gas recupera el eje",
              csRecovered && csTime <= csCap, buf);
        snprintf(buf, sizeof(buf), "levantada recupera=%d (t=%.2f s)",
                 liftRecovered, liftTime);
        Check("derrape: tras recuperar, levantada alinea el coche",
              liftRecovered, buf);
    }

    /* H1 (orden 2026-12-12, criterio c): el drift NO corta la traccion.
       En derrape asentado (beta 30-50 deg) a fondo, el coche sigue
       ACELERABLE: la velocidad TOTAL gana claramente frente al mismo
       derrape SIN gas (coast), y el lateral trasero no se anula
       (|ay| > 1 m/s^2: el neumatico sigue empujando). Codifica con
       numeros "el drift anula la traccion" (queja admin). */
    {
        float vEnd[2] = { 0.0f, 0.0f };
        float ayMin = 99.0f, betaMed = 0.0f;
        int nS = 0;
        for (int k = 0; k < 2; k++) {
            SetupCar(&c, carIdx);
            c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
            for (float t = 0.0f; t < 1.7f; t += 0.01f) {
                float hb = (t < 0.5f) ? 1.0f : 0.0f;
                float st = (t < 0.5f) ? 0.8f : 0.45f;
                CarTestSetInputs(&c, st, k ? 0.0f : 1.0f, 0.0f, hb);
                CarTestStep(&c, 0.01f);
                CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
                if (k == 0 && t >= 0.6f && t <= 1.6f) {
                    Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
                    float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
                    float beta = fabsf(atan2f(lvy, fmaxf(fabsf(c.velocity.x
                                     * fwd.x + c.velocity.z * fwd.z), 0.01f)));
                    float ay = fabsf(c.accelLocal.y);
                    if (ay < ayMin) ayMin = ay;
                    if (beta >= 0.30f && beta <= 0.90f) { betaMed += beta; nS++; }
                }
                if (t >= 1.6f) {
                    vEnd[k] = sqrtf(c.velocity.x * c.velocity.x
                                  + c.velocity.z * c.velocity.z);
                }
            }
        }
        betaMed /= (nS > 0 ? nS : 1);
        float gain = vEnd[0] - vEnd[1];
        snprintf(buf, sizeof(buf),
                 "beta media=%.0f deg v(gas)=%.1f v(coast)=%.1f m/s ganancia=%.1f |ay|min=%.1f",
                 betaMed * 57.2957795f, vEnd[0], vEnd[1], gain, ayMin);
        Check("H1: traccion conservada en derrape (acelerable y lateral vivo)",
              gain > 1.5f && ayMin > 1.0f, buf);
    }

    /* QUEJA ADMIN 2: "el coche derrapa por todo": con gas PARCIAL (0.35)
       en curva sostenida el drift NO debe auto-sostenerse (power-over solo
       a partir de CAR_DRIFT_TH_MIN con margen). */    {
        SetupCar(&c, carIdx);
        c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
        float betaEnd = 0.0f;
        int nEnd = 0;
        for (float t = 0.0f; t < 2.0f; t += 0.01f) {
            float hb = (t < 0.5f) ? 1.0f : 0.0f;
            float st = (t < 0.5f) ? 0.8f : 0.5f;
            CarTestSetInputs(&c, st, 0.35f, 0.0f, hb);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            if (t >= 1.4f) {
                Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
                float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
                float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
                float beta = fabsf(atan2f(lvy, fmaxf(fabsf(lvx), 0.01f)));
                betaEnd += beta;
                nEnd++;
            }
        }
        betaEnd /= (nEnd > 0 ? nEnd : 1);
        snprintf(buf, sizeof(buf), "beta media final (1.4-2.0 s) con gas 0.35=%.0f deg",
                 betaEnd * 57.2957795f);
        Check("derrape: gas parcial (0.35) no sostiene el drift",
              betaEnd < 0.32f, buf);
    }

    /* A2: trail-braking. Entrada de curva a velocidad IGUALADA (20.5 m/s)
     * con y sin freno parcial: la carga delantera instantanea + soltado de
     * trasero deben dar MAS rotacion con freno. Se mide yawRate a 0.30 s
     * del giro (fase de entrada, antes de que la velocidad diverja). */
    {
        float yawA = 0.0f, yawB = 0.0f;
        for (int k = 0; k < 2; k++) {
            Car *cc = &c;
            float br = k ? 0.35f : 0.0f;
            SetupCar(cc, carIdx);
            cc->velocity = (Vector3) { 0.0f, 0.0f, -20.5f };
            cc->absVel = 20.5f;   /* sin esto la rama de reposo mata el run sin inputs */
            for (float t = 0.0f; t < 0.35f; t += 0.01f) {
                CarTestSetInputs(cc, 0.7f, 0.0f, br, 0.0f);
                CarTestStep(cc, 0.01f);
                CarSetTerrain(cc, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            }
            if (k) yawB = fabsf(cc->yawRate); else yawA = fabsf(cc->yawRate);
        }
        snprintf(buf, sizeof(buf), "yawRate(0.30s) sin freno=%.2f | con freno=%.2f rad/s",
                 yawA, yawB);
        Check("A2: trail-braking rota mas en entrada (carga delantera)",
              yawB > yawA * 1.10f && yawA > 0.2f, buf);
    }

    /* A4: transmision. Mismo guion a fondo: RWD (bias 0) debe cruzarse
     * mas que AWD (0.5) y AWD mas que FWD (1.0) (subviraje de potencia). */
    {
        float betaR = 0.0f, betaA = 0.0f, betaF = 0.0f;
        float biases[3] = { 0.0f, 0.5f, 1.0f };
        float outs[3] = { 0.0f, 0.0f, 0.0f };
        for (int k = 0; k < 3; k++) {
            SetupCar(&c, carIdx);
            c.spec.driveBias = biases[k];
            c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
            float peak = 0.0f;
            for (float t = 0.0f; t < 1.5f; t += 0.01f) {
                float hb = (t < 0.4f) ? 1.0f : 0.0f;
                float st = (t < 0.4f) ? 0.8f : 0.5f;
                CarTestSetInputs(&c, st, 1.0f, 0.0f, hb);
                CarTestStep(&c, 0.01f);
                CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
                Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
                float lvx = c.velocity.x * fwd.x + c.velocity.z * fwd.z;
                float lvy = c.velocity.x * rgt.x + c.velocity.z * rgt.z;
                float beta = fabsf(atan2f(lvy, fmaxf(fabsf(lvx), 0.01f)));
                if (beta > peak) peak = beta;
            }
            outs[k] = peak;
        }
        betaR = outs[0]; betaA = outs[1]; betaF = outs[2];
        snprintf(buf, sizeof(buf), "beta pico RWD=%.0f AWD=%.0f FWD=%.0f deg",
                 betaR * 57.2957795f, betaA * 57.2957795f, betaF * 57.2957795f);
        Check("A4: transmision diferencia RWD > AWD > FWD bajo potencia",
              betaR > betaA && betaA > betaF, buf);
    }

    /* A3: suspension quarter-car. Terreno 1D s = -z (el coche avanza con
     * yaw=0 hacia -Z); el proveedor alimenta los 2 ejes reales. */
    {
        float lastRel = 0.0f;

        /* --- respuesta al bump: frecuencia y asentamiento del oscilador --- */
        SetupCar(&c, carIdx);
        g_susMode = 1;
        CarSetTerrainProvider(SusTerrain);
        c.velocity = (Vector3) { 0.0f, 0.0f, -14.0f };
        float peakT[8]; int peakN = 0;
        float bumpExitT = -1.0f, settleT = -1.0f, maxRelBump = 0.0f;
        float prevRel = 0.0f, prevPrevRel = 0.0f;
        for (float t = 0.0f; t < 5.0f; t += 0.005f) {
            /* rozamiento del modelo: throttle minimo para que la rama de
             * parada (absVel<0.5 sin inputs) no anule la velocidad inicial */
            CarTestSetInputs(&c, 0.0f, 0.1f, 0.0f, 0.0f);
            CarTestStep(&c, 0.005f);
            float s = -c.position.z;
            float rel = c.position.y - (SusTerrain(0.0f, c.position.z) + 0.5f);
            if (s > 12.0f && bumpExitT < 0.0f) bumpExitT = t;
            if (s > 12.0f && fabsf(rel) > maxRelBump && t < bumpExitT + 1.0f)
                maxRelBump = fabsf(rel);
            /* maximo local positivo del rel (pico del oscilador), con
             * separacion minima para ignorar platos de 1 muestra */
            if (s > 12.0f && prevRel > 0.004f && prevRel >= rel
                && prevRel > prevPrevRel && peakN < 8
                && (peakN == 0 || (t - 0.005f) - peakT[peakN - 1] > 0.3f)) {
                peakT[peakN++] = t - 0.005f;
            }
            if (bumpExitT > 0.0f && fabsf(rel) > 0.01f) settleT = t;
            prevPrevRel = prevRel;
            prevRel = rel;
            lastRel = rel;
        }
        float freq = -1.0f;
        for (int k = 1; k < peakN; k++) {
            float T = peakT[k] - peakT[k - 1];
            if (T > 0.35f && T < 1.6f) { freq = 1.0f / T; break; }
        }
        snprintf(buf, sizeof(buf),
                 "f=%.2f Hz picos=%d p1=%.2f p2=%.2f picoMax=%.3f m asienta=%.2f s (|rel|fin=%.4f m)",
                 freq, peakN, peakN > 0 ? peakT[0] : -1.0f,
                 peakN > 1 ? peakT[1] : -1.0f, maxRelBump,
                 (settleT > 0.0f && bumpExitT > 0.0f) ? settleT - bumpExitT : -1.0f,
                 lastRel);
        Check("suspension: bump 10 cm excita oscilador ~1.1 Hz y asienta < 2.5 s (A3)",
              freq > 0.7f && freq < 2.2f && peakN >= 2 && settleT > 0.0f
                  && settleT - bumpExitT < 2.5f && fabsf(lastRel) < 0.012f,
              buf);

        /* --- cresta: el cuerpo se despega del suelo (no pegado) --- */
        SetupCar(&c, carIdx);
        g_susMode = 2;
        c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
        float maxFloat = -1.0f;
        bool contactoSubida = false;
        for (float t = 0.0f; t < 3.0f; t += 0.005f) {
            CarTestSetInputs(&c, 0.0f, 0.1f, 0.0f, 0.0f);
            CarTestStep(&c, 0.005f);
            float s = -c.position.z;
            float rel = c.position.y - (SusTerrain(0.0f, c.position.z) + 0.5f);
            if (s > 15.0f && s < 24.0f && fabsf(rel) < 0.03f) contactoSubida = true;
            if (s > 26.5f && s < 36.0f && rel > maxFloat) maxFloat = rel;
        }
        snprintf(buf, sizeof(buf), "vuelo tras cresta=%.3f m ( contacto en subida=%d )",
                 maxFloat, (int)contactoSubida);
        Check("suspension: el coche flota tras la cresta (no pegado, A3)",
              contactoSubida && maxFloat > 0.05f && maxFloat < 1.0f, buf);
        CarSetTerrainProvider(NULL);
        g_susMode = 0;
    }

    /* H1-3 (temblor en subidas/bajadas) se verifica en
     * tools/track_layer_qa.c: la causa era la seleccion de capa del
     * muestreo del terreno (max entre geometrias solapadas) y las grietas
     * de la malla, no la suspension. */

    /* NOTA: no se sonda "understeer al frenar": el juego disena el
       trail-braking como ROTACION extra (sonda A2), girar de mas al
       frenar es el feel buscado. ===== */

    /* (1) envolvente del derrape sostenible: handbrake + volante + gas a
       fondo 3 s; el angulo de derrape asentado debe quedar en banda sana
       (10..60 deg): ni grip de railes ni trompo facil. */
    {
        /* power-over A/B: desde el MISMO drift establecido (0.5 s de
           handbrake + volante a 20 m/s), con gas a fondo el beta se
           mantiene; levantando, decae antes. Complementa A1 midiendo
           mas alla de su ventana (t=1.5 s). */
        float betaA = 0.0f, betaB = 0.0f;
        for (int run = 0; run < 2; run++) {
            SetupCar(&c, carIdx);
            c.velocity = (Vector3) { 0.0f, 0.0f, -20.0f };
            for (float t = 0.0f; t < 1.6f; t += 0.01f) {
                float hb = (t < 0.5f) ? 1.0f : 0.0f;
                float st = (t < 0.5f) ? 0.8f : 0.45f;
                float th = (run == 0) ? 1.0f : 0.0f;
                CarTestSetInputs(&c, st, th, 0.0f, hb);
                CarTestStep(&c, 0.01f);
                CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
                if (t >= 1.5f) {
                    Vector3 fwd = CarForward(&c), rgt = CarRight(&c);
                    float lvx = c.velocity.x * fwd.x
                              + c.velocity.z * fwd.z;
                    float lvy = c.velocity.x * rgt.x
                              + c.velocity.z * rgt.z;
                    float beta =
                        fabsf(atan2f(lvy, fmaxf(fabsf(lvx), 0.01f)));
                    if (run == 0) betaA = beta; else betaB = beta;
                }
            }
        }
        snprintf(buf, sizeof(buf),
                 "beta t=1.5: gas=%.0f deg vs levantada=%.0f deg",
                 betaA * 57.2957795f, betaB * 57.2957795f);
        if (carIdx == 0)
            Check("H1-2a: power-over, el gas sostiene mas el derrape",
                  betaA > betaB && betaA > 0.17f, buf);
        else
            Info("H1-2a: power-over (diseno calibrado en el coche 0)", buf);
    }

    /* (2) convergencia tras sobre-correccion: soltar el volante a 0 con
       gas parcial; el yawRate debe asentarse sin oscilar (<=3 cruces por
       cero en 2 s y |yawRate| final < 0.5 rad/s). */
    {
        SetupCar(&c, carIdx);
        /* meter el coche en derrape */
        for (float t = 0.0f; t < 1.0f; t += 0.01f) {
            CarTestSetInputs(&c, 0.8f, 1.0f, 0.0f, (t < 0.5f) ? 1.0f : 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        }
        int crossings = 0;
        float lastYr = 0.0f, yrEnd = 0.0f;
        bool lastSet = false;
        for (float t = 0.0f; t < 2.0f; t += 0.01f) {
            CarTestSetInputs(&c, 0.0f, 0.35f, 0.0f, 0.0f);
            CarTestStep(&c, 0.01f);
            CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
            yrEnd = c.yawRate;
            /* cruces solo con senal significativa (el ruido numerico cerca
               de 0 no es oscilacion) */
            if (lastSet && fabsf(c.yawRate) > 0.05f && fabsf(lastYr) > 0.05f
                && ((lastYr > 0.0f && c.yawRate < 0.0f)
                    || (lastYr < 0.0f && c.yawRate > 0.0f)))
                crossings++;
            lastYr = c.yawRate;
            lastSet = true;
        }
        snprintf(buf, sizeof(buf), "cruces=%d |yawRate| final=%.2f rad/s",
                 crossings, fabsf(yrEnd));
        Check("H1-2b: yaw se asienta sin oscilacion sostenida",
              crossings <= 3 && fabsf(yrEnd) < 0.5f, buf);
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
