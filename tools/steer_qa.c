/* G-C (gamefeel): sonda de respuesta de direccion (step-response).
 * Mide, a 3 velocidades, el tiempo hasta el 63% del yawRate asentado
 * (constante de tiempo efectiva del lazo volante->rueda->chasis) y el
 * delay muerto antes de que el yawRate arranque. Solo diagnostico:
 * imprime numeros; falla si la respuesta es groseramente lenta (>0.30 s
 * al 63% a 20 m/s) o si hay delay muerto > 0.10 s (muerte de input).
 * Uso: ./steer_qa [carIndex]
 */
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include "../include/car.h"
#include "../include/parts.h"

static int g_fails = 0;
static void Check(const char *name, bool ok, const char *detail) {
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
    c->position = (Vector3){ 0.0f, 0.5f, 0.0f };
    c->velocity = (Vector3){ 0.0f, 0.0f, 0.0f };
    c->yaw = 0.0f;
    c->yawRate = 0.0f;
    CarSetTerrain(c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
}

/* devuelve t63 y tDead del escalon de direccion a la velocidad dada */
static void StepResponse(int carIdx, float speed, float *t63, float *tDead,
                         float *omegaSteady)
{
    Car c;
    SetupCar(&c, carIdx);
    c.velocity = (Vector3){ 0.0f, 0.0f, -speed };
    const float dt = 1.0f / 240.0f;
    /* crucero: rodar recto hasta que el yawRate sea estable */
    for (float t = 0.0f; t < 3.0f; t += dt) {
        CarTestSetInputs(&c, 0.0f, 0.35f, 0.0f, 0.0f);
        CarTestStep(&c, dt);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    }
    /* escalon: volante a fondo, mantener gas de crucero */
    float omegaMax = 0.0f;
    float tHit = -1.0f, tDeadHit = -1.0f;
    for (float t = 0.0f; t < 6.0f; t += dt) {
        CarTestSetInputs(&c, 1.0f, 0.35f, 0.0f, 0.0f);
        CarTestStep(&c, dt);
        CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        float w = fabsf(c.yawRate);
        if (w > omegaMax) omegaMax = w;
        if (tDeadHit < 0.0f && w > 0.02f * fmaxf(omegaMax, 0.01f))
            tDeadHit = t;
        /* t63 contra el omega del asentamiento (omegaMax visto hasta ahora
           se re-evalua: el criterio 63% se marca cuando cruza 0.63*omega
           estable medido al final; lo registramos y corregimos abajo) */
        if (tHit < 0.0f && w > 0.63f * omegaMax && t > 0.25f)
            tHit = t;
    }
    /* segunda pasada exacta contra el omega asentado real */
    Car c2;
    SetupCar(&c2, carIdx);
    c2.velocity = (Vector3){ 0.0f, 0.0f, -speed };
    for (float t = 0.0f; t < 3.0f; t += dt) {
        CarTestSetInputs(&c2, 0.0f, 0.35f, 0.0f, 0.0f);
        CarTestStep(&c2, dt);
        CarSetTerrain(&c2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    }
    float w63 = 0.63f * omegaMax;
    tHit = -1.0f;
    for (float t = 0.0f; t < 6.0f; t += dt) {
        CarTestSetInputs(&c2, 1.0f, 0.35f, 0.0f, 0.0f);
        CarTestStep(&c2, dt);
        CarSetTerrain(&c2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
        if (tHit < 0.0f && fabsf(c2.yawRate) >= w63) tHit = t;
    }
    *t63 = tHit;
    *tDead = (tDeadHit < 0.0f) ? -1.0f : tDeadHit;
    *omegaSteady = omegaMax;
}

int main(int argc, char **argv)
{
    int carIdx = (argc > 1) ? atoi(argv[1]) : 0;
    const float speeds[3] = { 10.0f, 20.0f, 30.0f };
    char buf[160];
    float worst63 = 0.0f, worstDead = 0.0f;
    for (int i = 0; i < 3; i++) {
        float t63, tDead, w;
        StepResponse(carIdx, speeds[i], &t63, &tDead, &w);
        if (t63 > worst63) worst63 = t63;
        if (tDead > worstDead) worstDead = tDead;
        snprintf(buf, sizeof(buf), "v=%4.0f m/s: t63=%.3f s  tdead=%.3f s  omega*=%.3f rad/s",
                 speeds[i], t63, tDead, w);
        printf("INFO: %s\n", buf);
    }
    Check("G-C: respuesta de direccion al 63% en <= 0.30 s a toda velocidad",
          worst63 > 0.0f && worst63 <= 0.30f, buf);
    Check("G-C: sin muerte de input (arranque del yawRate <= 0.10 s)",
          worstDead >= 0.0f && worstDead <= 0.10f, buf);
    printf("%s\n", g_fails == 0 ? "STEER_QA OK" : "STEER_QA FAIL");
    return g_fails;
}
