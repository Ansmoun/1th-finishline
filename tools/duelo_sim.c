/* duelo_sim: referencia de ritmo para el duelo del Mundo (#15 "que el duelo
 * se entienda jugando"). Simula jugador (fisica REAL de car.c pilotado por un
 * controlador de referencia) y rival (rival_car.c) en la misma etapa; mide
 * tiempos de etapa y errores laterales de ambos.
 * usage: duelo_sim [pistaIdx] [seg] */
#include "raylib.h"
#include "track.h"
#include "world.h"
#include "japon.h"
#include "route.h"
#include "rival.h"
#include "rival_car.h"
#include "car.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int RouteN(void)
{
    if (TrackIsJaponTrack()) return JaponRouteCount();
    if (TrackIsModelTrack()) return RouteCount();
    return WorldRouteCount();
}

static Vector3 RouteP(int i)
{
    int n = RouteN();
    i %= n;
    if (i < 0) i += n;
    if (TrackIsJaponTrack()) return JaponRoutePoint(i);
    if (TrackIsModelTrack()) return RoutePointAt(i);
    return WorldRoutePoint(i);
}

static float ProgressAt2(float x, float z)
{
    float d = 0.0f;
    if (TrackIsJaponTrack()) return JaponProgressAt(x, z, &d);
    if (TrackIsModelTrack()) return RouteProgressAt(x, z, &d);
    return WorldProgressAt(x, z, &d);
}

static float Wrap(float a)
{
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}

int main(int argc, char **argv)
{
    int pista = (argc > 1) ? atoi(argv[1]) : 2;
    float runSec = (argc > 2) ? (float)atof(argv[2]) : 600.0f;
    InitWindow(320, 180, "duelo_sim");
    if (pista >= 0 && pista < TrackCount()) TrackSelect(pista);
    TrackBuild();
    int n = RouteN();
    if (n < 8) { printf("FAIL: ruta\n"); return 1; }
    printf("ruta: n=%d len=%.1f m\n", n, 0.0f);

    /* jugador: fisica real + piloto de referencia */
    Car car;
    CarInit(&car);
    car.position = TrackStartPos();
    car.position.y = TrackHeightAt(car.position.x, car.position.z) + 0.5f;
    car.yaw = TrackStartYaw();

    /* rival */
    const RivalDef *rv = RivalForTrack(TrackName(TrackCurrent()));
    printf("rival: %s (ritmo %.2f)\n", rv ? rv->nombre : "-", rv ? rv->ritmo : 0.0f);
    RivalCarStart(rv);
    RivalCarReset();

    int lastNear = -1;
    float playerStageT = 0.0f;
    int playerStages = 0;
    float playerStageTimes[16] = { 0 };
    float maxLatP = 0.0f;
    int offRoadP = 0, framesP = 0;
    float t = 0.0f;
    float dt = 1.0f / 60.0f;
    int steps = (int)(runSec * 60.0f);

    for (int st = 0; st < steps; st++) {
        /* ---- piloto de referencia del jugador ---- */
        int iBest = 0;
        float dBest = 1e9f;
        if (lastNear >= 0) {
            for (int k = -80; k <= 80; k++) {
                int i = (lastNear + k) % n;
                if (i < 0) i += n;
                Vector3 p = RouteP(i);
                float dx = car.position.x - p.x, dz = car.position.z - p.z;
                float d2 = dx * dx + dz * dz;
                if (d2 < dBest) { dBest = d2; iBest = i; }
            }
        }
        if (iBest < 0 || dBest > 900.0f) {
            for (int i = 0; i < n; i++) {
                Vector3 p = RouteP(i);
                float dx = car.position.x - p.x, dz = car.position.z - p.z;
                float d2 = dx * dx + dz * dz;
                if (d2 < dBest) { dBest = d2; iBest = i; }
            }
        }
        lastNear = iBest;
        Vector3 a = RouteP(iBest);
        Vector3 b = RouteP((iBest + 1) % n);
        if (hypotf(b.x - a.x, b.z - a.z) > 40.0f) b = RouteP(iBest);
        float ex = b.x - a.x, ez = b.z - a.z;
        float l = hypotf(ex, ez);
        if (l < 1e-4f) l = 1.0f;
        /* lat>0 = derecha (misma convencion que el rival) */
        float lat = (car.position.x - a.x) * (-ez / l) + (car.position.z - a.z) * (ex / l);
        float yawPath = atan2f(-ex, -ez);
        float v = hypotf(car.velocity.x, car.velocity.z);

        /* vTgt con anticipacion: agarre lateral del jugador (tireD 1.75 g
           pico) usado con margen del 55 % por transferencias/slip */
        float aLatP = 9.81f * 1.75f * 0.55f;
        float vTgt = 46.0f;
        float sAcc = 0.0f;
        int i2 = iBest;
        float vCornerMin = 1e9f;
        for (int q = 0; q < 96 && sAcc < 110.0f; q++) {
            Vector3 p0 = RouteP(i2);
            Vector3 p1 = RouteP((i2 + 1) % n);
            float seg = hypotf(p1.x - p0.x, p1.z - p0.z);
            sAcc += seg;
            i2++;
            if (q & 1) continue;
            Vector3 pa = RouteP((i2 - 2 + n) % n);
            Vector3 pb = RouteP(i2 % n);
            Vector3 pc = RouteP((i2 + 2) % n);
            float ax = pc.x - pa.x, az = pc.z - pa.z;
            float chL2 = ax * ax + az * az;
            float mx = 0.5f * (pa.x + pc.x) - pb.x;
            float mz = 0.5f * (pa.z + pc.z) - pb.z;
            float Dl = sqrtf(mx * mx + mz * mz);
            if (Dl > 1e-4f && chL2 > 1e-4f) {
                float r = chL2 / (8.0f * Dl);
                if (hypotf(ax, az) > 40.0f) continue; /* salto fantasma */
                float vc = sqrtf(aLatP * r);
                if (vc < vCornerMin) vCornerMin = vc;
                float vAll = sqrtf(vc * vc + 2.0f * 8.0f * 0.85f * sAcc);
                if (vAll < vTgt) vTgt = vAll;
            }
        }
        (void)vCornerMin;
        float headingErr = Wrap(yawPath - car.yaw);
        float steerCmd = -2.2f * headingErr - 0.14f * lat;
        if (steerCmd > 1.0f) steerCmd = 1.0f;
        if (steerCmd < -1.0f) steerCmd = -1.0f;
        CarTestSetInputs(&car, steerCmd,
                         (v < vTgt - 0.5f) ? 1.0f : 0.0f,
                         (v > vTgt + 1.0f) ? fminf(1.0f, (v - vTgt) / 3.0f) : 0.0f,
                         0.0f);
        CarTestStep(&car, dt);
        car.position.y = TrackHeightAt(car.position.x, car.position.z) + 0.5f;

        if (fabsf(lat) > maxLatP) maxLatP = fabsf(lat);
        if (fabsf(lat) > 3.5f) offRoadP++;
        framesP++;
        playerStageT += dt;
        if (fabsf(lat) < 15.0f) {
            float u = ProgressAt2(car.position.x, car.position.z);
            static float prevU = 0.0f;
            if (prevU > 0.9f && u < 0.1f && playerStageT > 30.0f) {
                if (playerStages < 16) playerStageTimes[playerStages] = playerStageT;
                playerStages++;
                printf("jugador: etapa %d completada en %.1f s (t=%.1f)\n",
                       playerStages, playerStageT, t);
                playerStageT = 0.0f;
                /* respawn como el rival: etapa sprint, se repite */
                Vector3 sp = TrackStartPos();
                car.position = (Vector3){ sp.x, TrackHeightAt(sp.x, sp.z) + 0.5f, sp.z };
                car.velocity = (Vector3){ 0, 0, 0 };
                car.velocityLocal = (Vector2){ 0, 0 };
                car.yawRate = 0.0f;
                car.yaw = TrackStartYaw();
                lastNear = -1;
                prevU = 0.0f;
            }
            prevU = u;
        }

        RivalCarUpdate(&car.position, dt);
        t += dt;
    }

    const RivalCarState *rc = RivalCarGet();
    printf("\n--- resumen duelo (etapa %.1f m) ---\n", 4791.0f);
    printf("jugador: etapas=%d", playerStages);
    for (int i = 0; i < playerStages && i < 16; i++)
        printf(" %s%.1f s", i ? "," : "", playerStageTimes[i]);
    printf("\njugador: maxLat=%.2f m offRoad=%d/%d\n", maxLatP, offRoadP, framesP);
    printf("rival: laps=%d lastLap=%.1f s u=%.3f v=%.1f\n",
           rc->laps, rc->lastLap, rc->u, rc->speed);
    RivalCarUnload();
    TrackUnload();
    CloseWindow();
    return 0;
}
