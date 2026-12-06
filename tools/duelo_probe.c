/* duelo_probe: verificacion #15 — duelo COMPLETO en Mundo (prototipo) con
   piloto automatico del jugador (persecucion de la ruta). Mide el hueco
   rival<->jugador a lo largo de la carrera (legibilidad: el rival debe
   mantenerse a la vista), vueltas de ambos y el veredicto con la misma
   formula de main.c (laps==0 || lastLap <= rivalLastLap).
   usage: duelo_probe [vueltasMax] [segundosMax] */
#include "raylib.h"
#include "track.h"
#include "world.h"
#include "car.h"
#include "parts.h"
#include "garage.h"
#include "rival.h"
#include "rival_car.h"
#include "route.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

#define GAP_SAMPLES 2048
#define MAX_LAPS_DEFAULT 3
#define MAX_SECS_DEFAULT 240.0f

static Vector3 PathPoint(int i)
{
    int n = TrackIsModelTrack() ? RouteCount() : WorldRouteCount();
    if (n < 2) return (Vector3){0, 0, 0};
    i = ((i % n) + n) % n;
    return TrackIsModelTrack() ? RoutePointAt(i) : WorldRoutePoint(i);
}

static int PathCount(void)
{
    int n = TrackIsModelTrack() ? RouteCount() : WorldRouteCount();
    return (n >= 2) ? n : 0;
}

static float WrapAngle(float a)
{
    while (a > PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

static float PathLapLength(void)
{
    if (TrackIsModelTrack()) return TrackLapLength();
    int n = PathCount();
    float sum = 0.0f;
    for (int i = 0; i < n; i++) {
        Vector3 a = PathPoint(i), b = PathPoint(i + 1);
        sum += sqrtf((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
    }
    return sum;
}

/* igual que RaceProgressAny de main.c: Mundo NO es pista modelo */
static float PathProgress(float x, float z, float *dist)
{
    if (!TrackIsModelTrack()) return WorldProgressAt(x, z, dist);
    return TrackProgressAt(x, z, dist);
}

int main(int argc, char **argv)
{
    int maxLaps = (argc > 1) ? atoi(argv[1]) : MAX_LAPS_DEFAULT;
    float maxSecs = (argc > 2) ? (float)atof(argv[2]) : MAX_SECS_DEFAULT;

    InitWindow(320, 240, "duelo_probe");
    TrackSelect(2); /* Mundo (prototipo) */
    TrackBuild();

    const RivalDef *rv = RivalForTrack(TrackName(TrackCurrent()));
    RivalCarStart(rv);
    RivalCarReset();
    printf("pista=%s  rival=%s (activo=%d)  ritmo=%.2f\n", TrackName(TrackCurrent()),
           rv ? rv->nombre : "-", RivalCarActive(), rv ? rv->ritmo : -1.0f);
    printf("longitud de vuelta: %.0f m\n", PathLapLength());
    if (!RivalCarActive()) { printf("ok=0 (sin rival)\n"); CloseWindow(); return 1; }

    Car car; CarInit(&car);
    {
        CarSpec sp;
        const CarBuild *build = PartsBuildFor(0);
        PartsCompose(&sp, build);
        GarageApplyPerf(0, &sp);
        CarApplySpec(&car, &sp);
    }
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();

    float dt = 1.0f / 60.0f;
    int frames = (int)(maxSecs / dt);
    int hint = 0;
    int n = PathCount();

    /* la ruta puede arrancar en direccion distinta a TrackStartYaw: el
       piloto sigue la RUTA, no el yaw de salida */
    if (n >= 2) {
        int best = 0;
        float bestD = 1e9f;
        for (int i = 0; i < n; i++) {
            Vector3 p = PathPoint(i);
            float d = (p.x - car.position.x) * (p.x - car.position.x)
                    + (p.z - car.position.z) * (p.z - car.position.z);
            if (d < bestD) { bestD = d; best = i; }
        }
        hint = best;
        Vector3 a = PathPoint(best), b = PathPoint(best + 1);
        car.yaw = atan2f(-(b.x - a.x), -(b.z - a.z));
        printf("spawn: punto mas cercano %d (dist %.1f m), yaw ruta=%.2f\n",
               best, sqrtf(bestD), car.yaw);
    }

    float lapT = 0.0f, bestLap = 0.0f, lastLap = 0.0f;
    int laps = 0;
    float prevU = PathProgress(car.position.x, car.position.z, NULL);
    float lapLen = PathLapLength();

    float gapS[GAP_SAMPLES];
    int gapN = 0;
    float gapMax = 0.0f, gapSum = 0.0f;
    int within120 = 0;
    int nanSeen = 0;
    float rvMax = 0.0f;
    float steerSign = 1.0f;
    float calibT = 0.0f;
    float errAt0 = 0.0f;
    bool calibrated = false;

    for (int f = 0; f < frames; f++) {
        /* avance del indice de ruta al punto mas cercano */
        for (int k = 0; k < n; k++) {
            Vector3 a = PathPoint(hint), b = PathPoint(hint + 1);
            float da = (a.x - car.position.x) * (a.x - car.position.x)
                     + (a.z - car.position.z) * (a.z - car.position.z);
            float db = (b.x - car.position.x) * (b.x - car.position.x)
                     + (b.z - car.position.z) * (b.z - car.position.z);
            if (db < da) hint++;
            else break;
        }
        /* objetivo a ~12 m por delante */
        Vector3 tgt = PathPoint(hint);
        for (int k = 0; k < n; k++) {
            Vector3 p = PathPoint(hint + k);
            float dx = p.x - car.position.x, dz = p.z - car.position.z;
            if (sqrtf(dx * dx + dz * dz) >= 12.0f) { tgt = p; break; }
            tgt = p;
        }
        float yawT = atan2f(-(tgt.x - car.position.x), -(tgt.z - car.position.z));
        float err = WrapAngle(yawT - car.yaw);

        /* calibracion del signo del steering en el primer segundo:
           si el error crece, el signo esta invertido */
        if (!calibrated) {
            calibT += dt;
            if (calibT < dt * 2.0f) errAt0 = fabsf(err);
            else if (calibT > 1.0f) {
                if (fabsf(err) > errAt0 * 1.5f) steerSign = -1.0f;
                calibrated = true;
            }
        }

        float steer = clampf(err * 2.2f, -1.0f, 1.0f) * steerSign;
        float brake = 0.0f, throttle = 1.0f;
        /* frenada por curvatura venidera (como la IA del rival) */
        {
            Vector3 a = PathPoint(hint + 2), b = PathPoint(hint + 7);
            float hx = b.x - a.x, hz = b.z - a.z;
            float hl = sqrtf(hx * hx + hz * hz);
            if (hl > 0.5f) {
                float hYaw = atan2f(-hx, -hz);
                float curve = fabsf(WrapAngle(hYaw - car.yaw));
                if (curve > 0.55f) { throttle = 0.25f; brake = 0.45f; }
                else if (curve > 0.30f) throttle = 0.6f;
            }
        }
        if (car.absVel > 33.0f) throttle = 0.0f;
        /* recuperacion: atascado contra muro -> marcha atras un momento */
        {
            static float stuckT = 0.0f, revT = 0.0f;
            if (revT > 0.0f) {
                revT -= dt;
                throttle = 0.0f; brake = 1.0f; steer = -steer;
            } else if (car.absVel < 1.5f && throttle > 0.0f) {
                stuckT += dt;
                if (stuckT > 2.0f) { revT = 1.3f; stuckT = 0.0f; }
            } else stuckT = 0.0f;
        }
        CarTestSetInputs(&car, steer, throttle, brake, 0.0f);
        float sX = 0.0f, sZ = 0.0f;
        TrackSlopeAt(car.position.x, car.position.z, &sX, &sZ);
        Vector3 cf = CarForward(&car);
        Vector3 cr = CarRight(&car);
        float hAxle = car.wheelBase * 0.5f, hTrack = 0.9f;
        float hF = TrackHeightAt(car.position.x + cf.x * hAxle, car.position.z + cf.z * hAxle);
        float hR = TrackHeightAt(car.position.x - cf.x * hAxle, car.position.z - cf.z * hAxle);
        float hRt = TrackHeightAt(car.position.x + cr.x * hTrack, car.position.z + cr.z * hTrack);
        float hLt = TrackHeightAt(car.position.x - cr.x * hTrack, car.position.z - cr.z * hTrack);
        float gY = TrackHeightAt(car.position.x, car.position.z);
        if (gY < -999.0f) gY = car.position.y - 0.5f;
        CarSetTerrain(&car, gY, sX * cf.x + sZ * cf.z, sX * cr.x + sZ * cr.z,
                      atan2f(hF - hR, car.wheelBase),
                      atan2f(hRt - hLt, 2.0f * hTrack),
                      TrackOnRoad(car.position.x, car.position.z));
        CarTestStep(&car, dt);   /* respeta los inputs de CarTestSetInputs */
        RivalCarUpdate(&car.position, dt);
        TrackSetListener(car.position);

        const RivalCarState *r = RivalCarGet();
        if (isnan(car.position.x) || isnan(r->pos.x) || isnan(r->speed)) nanSeen++;
        if (r->speed > rvMax) rvMax = r->speed;

        float u = PathProgress(car.position.x, car.position.z, NULL);
        lapT += dt;
        if (prevU > 0.9f && u < 0.1f && lapT > 5.0f) {
            laps++;
            lastLap = lapT;
            if (bestLap <= 0.0f || lapT < bestLap) bestLap = lapT;
            lapT = 0.0f;
        }
        prevU = u;

        float du = r->u - u;
        while (du > 0.5f) du -= 1.0f;
        while (du < -0.5f) du += 1.0f;
        float gap = du * lapLen;
        if (f % 15 == 0 && gapN < GAP_SAMPLES) {
            gapS[gapN++] = gap;
            float ag = fabsf(gap);
            gapSum += ag;
            if (ag > gapMax) gapMax = ag;
            if (ag < 120.0f) within120++;
        }

        if (f % (60 * 5) == 0)
            printf("[t=%3.0fs] vel=%.1f m/s  u=%.3f  err=%.2f  hint=%d  laps=%d  gap=%.0f m | rival u=%.3f vel=%.1f laps=%d\n",
                   f * dt, car.absVel, u, err, hint, laps, gap,
                   r->u, r->speed, r->laps);

        if (laps >= maxLaps) break;
    }

    const RivalCarState *r = RivalCarGet();
    /* veredicto con la formula de main.c */
    bool beatRival = r->laps == 0 || lastLap <= r->lastLap;
    float meanGap = gapN > 0 ? gapSum / gapN : 0.0f;
    float pct120 = gapN > 0 ? 100.0f * within120 / gapN : 0.0f;
    printf("jugador: vueltas=%d ultima=%.1fs mejor=%.1fs  rival: vueltas=%d ultima=%.1fs\n",
           laps, lastLap, bestLap, r->laps, r->lastLap);
    printf("hueco rival: media=%.0f m  max=%.0f m  dentro de 120 m: %.0f%% de %d muestras\n",
           meanGap, gapMax, pct120, gapN);
    printf("NaN=%d  ritmo del duelo: vuelta de %.0f m; a ~%.0f m/s de media el rival\n"
           "       tarda ~%.0f s por vuelta (%.0f s por carrera de %d vueltas)\n",
           nanSeen, lapLen, rvMax * 0.85f, lapLen / (rvMax * 0.85f),
           3.0f * lapLen / (rvMax * 0.85f), maxLaps);
    printf("veredicto con la formula actual: %s\n", beatRival ? "DUELO GANADO" : "DUELO PERDIDO");
    /* instrumento de medicion: la sonda es valida si no hay NaN y ambos
       progresan; el ritmo del duelo se reporta, no se aprueba aqui */
    bool ok = nanSeen == 0 && gapN > 100 && rvMax > 15.0f;
    printf("ok=%d\n", ok);
    RivalCarUnload();
    CloseWindow();
    return ok ? 0 : 1;
}
