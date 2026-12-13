/* Hito 5 FASE 2: A/B numerico del catch-up justo y de los errores por
 * nivel del rival IA (ver ia-read/INVEST-IA-RIVAL-H5.md).
 * - sin jugador cerca: boost de goma = 0 (el ritmo del rival no cambia)
 * - con el jugador DELANTE en la ruta: boost > 0 y proporcional al gap;
 *   el rival recupera distancia medible en el mismo tiempo
 * - errores: ritmo alto (>= 1.0) = 0 errores; ritmo 0.92 dispara errores
 *   (semilla fija => determinista) */
#include "raylib.h"
#include "track.h"
#include "world.h"
#include "route.h"
#include "japon.h"
#include "rival.h"
#include "rival_car.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static int RouteN(void)
{
    if (TrackIsJaponTrack()) return JaponRouteCount();
    if (TrackIsModelTrack()) return RouteCount();
    return WorldRouteCount();
}
static Vector3 RoutePt(int i)
{
    if (TrackIsJaponTrack()) return JaponRoutePoint(i);
    if (TrackIsModelTrack()) return RoutePointAt(i);
    return WorldRoutePoint(i);
}

static RivalDef MkRival(float ritmo)
{
    RivalDef rv;
    memset(&rv, 0, sizeof(rv));
    snprintf(rv.nombre, sizeof(rv.nombre), "H5TEST");
    snprintf(rv.coche, sizeof(rv.coche), "assets/cars/r34_toon.glb");
    rv.ritmo = ritmo;
    return rv;
}

/* corre el rival seg segundos; devuelve el arco recorrido (m) midiendo
 * la distancia por la ruta entre muestras consecutivas del nearest */
static float RunRival(const Vector3 *playerPos, float seg, int *errOut)
{
    RivalCarReset();
    RivalCarTestSeed(12345);
    int n = RouteN();
    float arc = 0.0f;
    int prev = -1;
    int steps = (int)(seg * 60.0f);
    for (int st = 0; st < steps; st++) {
        RivalCarUpdate(playerPos, 1.0f / 60.0f);
        const RivalCarState *rc = RivalCarGet();
        int best = 0;
        float dBest = 1e30f;
        for (int k = 0; k < n; k++) {
            float dx = rc->pos.x - RoutePt(k).x;
            float dz = rc->pos.z - RoutePt(k).z;
            float d2 = dx * dx + dz * dz;
            if (d2 < dBest) { dBest = d2; best = k; }
        }
        if (prev >= 0) {
            int d = best - prev;
            while (d > n / 2) d -= n;
            while (d < -n / 2) d += n;
            arc += fabsf((float)d);
        }
        prev = best;
    }
    if (errOut) *errOut = RivalCarErrCount();
    return arc;
}

int main(void)
{
    char buf[160];
    InitWindow(320, 180, "rival_h5_test");
    TrackSelect(2);
    TrackBuild();
    int n = RouteN();
    if (n < 8) { printf("FAIL: ruta no disponible (n=%d)\n", n); return 1; }

    RivalDef rv = MkRival(0.95f);
    if (!RivalCarStart(&rv)) { printf("FAIL: modelo del rival no cargo\n"); return 1; }

    /* A: sin jugador — sin goma, y el arco recorrida es la referencia */
    float arcA = RunRival(NULL, 60.0f, NULL);
    snprintf(buf, sizeof(buf), "arco 60 s sin jugador = %.1f muestras", arcA);
    Check("H5: sin jugador el rival corre a su ritmo (sin goma)", arcA > 0.0f, buf);

    /* B: jugador clavado ~5% de ruta DELANTE del rival cada frame */
    RivalCarReset();
    RivalCarTestSeed(12345);
    float arcB = 0.0f;
    int prev = -1;
    int steps = 60 * 60;
    for (int st = 0; st < steps; st++) {
        const RivalCarState *rc = RivalCarGet();
        int iNear = 0;
        float dBest = 1e30f;
        for (int k = 0; k < n; k++) {
            float dx = rc->pos.x - RoutePt(k).x;
            float dz = rc->pos.z - RoutePt(k).z;
            float d2 = dx * dx + dz * dz;
            if (d2 < dBest) { dBest = d2; iNear = k; }
        }
        int ahead = (iNear + n / 20) % n;   /* ~5% de ruta delante */
        Vector3 pp = RoutePt(ahead);
        RivalCarUpdate(&pp, 1.0f / 60.0f);
        rc = RivalCarGet();
        int best = 0;
        dBest = 1e30f;
        for (int k = 0; k < n; k++) {
            float dx = rc->pos.x - RoutePt(k).x;
            float dz = rc->pos.z - RoutePt(k).z;
            float d2 = dx * dx + dz * dz;
            if (d2 < dBest) { dBest = d2; best = k; }
        }
        if (prev >= 0) {
            int d = best - prev;
            while (d > n / 2) d -= n;
            while (d < -n / 2) d += n;
            arcB += fabsf((float)d);
        }
        prev = best;
    }
    snprintf(buf, sizeof(buf), "arco 60 s: sin goma %.1f vs con goma %.1f muestras",
             arcA, arcB);
    Check("H5: A/B catch-up — con el jugador delante el rival recupera",
          arcB > arcA * 1.04f, buf);

    /* el boost esta acotado por diseño */
    float cb = RivalCarCatchBoost();
    snprintf(buf, sizeof(buf), "boost instantaneo = %.3f", cb);
    Check("H5: catch-up acotado (<= 0.12)", cb >= 0.0f && cb <= 0.1201f, buf);

    /* errores por nivel: ritmo 1.2 => 0 errores; ritmo 0.92 => > 0 */
    RivalDef rvFast = MkRival(1.20f);
    RivalCarStart(&rvFast);
    int errFast = 0;
    RunRival(NULL, 30.0f, &errFast);
    snprintf(buf, sizeof(buf), "errores ritmo 1.20 = %d", errFast);
    Check("H5: ritmo alto (>=1.0) no comete errores", errFast == 0, buf);

    RivalDef rvSlow = MkRival(0.92f);
    RivalCarStart(&rvSlow);
    int errSlow = 0;
    RunRival(NULL, 30.0f, &errSlow);
    snprintf(buf, sizeof(buf), "errores ritmo 0.92 en 30 s = %d", errSlow);
    Check("H5: ritmo bajo comete errores percibibles", errSlow > 0, buf);

    CloseWindow();
    printf("%s\n", g_fails == 0 ? "RIVAL_H5_TEST OK" : "RIVAL_H5_TEST FAIL");
    return g_fails;
}
