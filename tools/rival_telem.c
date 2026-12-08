/* rival_telem: telemetria numerica del rival IA (BACKLOG #15).
   Simula RivalCarUpdate sobre una pista y mide:
   - anticipacion de frenada: distancia entre el inicio de la frenada y el apex
   - velocidad en el apex por horquilla (radio < 35 m)
   - error lateral maximo vs centerline y salidas de via (|lat| > ROAD_HALF)
   usage: rival_telem [pistaIdx] [segundos]   (pista 2 = Mundo por defecto) */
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

#define ROAD_HALF 3.5f
#define N_APEX_MAX 64

typedef struct {
    int   idx;      /* indice de muestra del apex */
    float s;        /* arco del apex */
    float r;        /* radio en el apex */
} Apex;


static Vector3 *g_pts;
static float   *g_ss;
static float   *g_rr;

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

static float SDist(float a, float b, float len)
{
    float d = a - b;
    while (d > 0.5f * len) d -= len;
    while (d < -0.5f * len) d += len;
    return d;
}

int main(int argc, char **argv)
{
    int pista = (argc > 1) ? atoi(argv[1]) : 2;
    float runSec = (argc > 2) ? (float)atof(argv[2]) : 400.0f;
    InitWindow(320, 180, "rival_telem");

    if (pista >= 0 && pista < TrackCount()) TrackSelect(pista);
    printf("pista: %s\n", TrackName(TrackCurrent()));
    TrackBuild();
    int n = RouteN();
    if (n < 8) { printf("FAIL: ruta no disponible (n=%d)\n", n); return 1; }

    g_pts = malloc(sizeof(Vector3) * (size_t)n);
    g_ss  = malloc(sizeof(float) * (size_t)(n + 1));
    g_rr  = malloc(sizeof(float) * (size_t)n);
    for (int i = 0; i < n; i++) g_pts[i] = RoutePt(i);
    g_ss[0] = 0.0f;
    for (int i = 1; i <= n; i++) {
        int j = i % n;
        float dx = g_pts[j].x - g_pts[i - 1].x;
        float dz = g_pts[j].z - g_pts[i - 1].z;
        g_ss[i] = g_ss[i - 1] + sqrtf(dx * dx + dz * dz);
    }
    float lapLen = g_ss[n];
    printf("ruta: n=%d len=%.1f m (%.2f m/muestra)\n", n, lapLen, lapLen / n);

    /* radio por cuerda +-2 muestras: r = chL^2 / (8*Dl) */
    for (int i = 0; i < n; i++) {
        int a = (i - 2 + n) % n, c = (i + 2) % n;
        float ax = g_pts[c].x - g_pts[a].x, az = g_pts[c].z - g_pts[a].z;
        float chL = sqrtf(ax * ax + az * az);
        float bx = g_pts[i].x - g_pts[a].x, bz = g_pts[i].z - g_pts[a].z;
        float l2 = ax * ax + az * az;
        float t = (l2 > 1e-6f) ? (bx * ax + bz * az) / l2 : 0.0f;
        float px = bx - t * ax, pz = bz - t * az;
        float Dl = sqrtf(px * px + pz * pz);
        g_rr[i] = (Dl > 1e-4f) ? chL * chL / (8.0f * Dl) : 1e9f;
    }

    /* apexes: minimos locales de r por debajo de 35 m, separados >= 30 m */
    Apex apexes[N_APEX_MAX];
    int nApex = 0;
    for (int i = 0; i < n && nApex < N_APEX_MAX; i++) {
        if (g_rr[i] >= 35.0f) continue;
        if (!(g_rr[i] < g_rr[(i - 1 + n) % n] && g_rr[i] <= g_rr[(i + 1) % n])) continue;
        float s = g_ss[i];
        bool dup = false;
        for (int k = 0; k < nApex; k++)
            if (fabsf(SDist(s, apexes[k].s, lapLen)) < 30.0f) { dup = true; break; }
        if (dup) continue;
        apexes[nApex].idx = i;
        apexes[nApex].s = s;
        apexes[nApex].r = g_rr[i];
        nApex++;
    }
    printf("apexes: %d\n", nApex);

    /* rival */
    RivalDef rv;
    memset(&rv, 0, sizeof(rv));
    snprintf(rv.nombre, sizeof(rv.nombre), "TELEM");
    snprintf(rv.coche, sizeof(rv.coche), "assets/cars/sr_y7.glb");
    rv.ritmo = 0.92f;
    if (!RivalCarStart(&rv)) { printf("FAIL: modelo del rival no cargo\n"); return 1; }
    RivalCarReset();

    int steps = (int)(runSec * 60.0f);
    float *tS = malloc(sizeof(float) * (size_t)steps);
    float *tV = malloc(sizeof(float) * (size_t)steps);
    float *tL = malloc(sizeof(float) * (size_t)steps);
    int nT = 0;
    float maxLat = 0.0f;
    int offRoad = 0, offWall = 0;

    for (int st = 0; st < steps && nT < steps; st++) {
        RivalCarUpdate(NULL, 1.0f / 60.0f);
        const RivalCarState *rc = RivalCarGet();
        /* geometria pura: muestra mas cercana + normal del segmento real.
           La proyeccion global u salta al cierre fantasma del tramo abierto
           del Mundo cuando el rival se separa unos metros de la via, y
           falseaba lat/s (crecimientos de 42 m/s imposibles a v=24.8). */
        int i = 0;
        float dBest = 1e9f;
        for (int k = 0; k < n; k++) {
            float dx = rc->pos.x - g_pts[k].x, dz = rc->pos.z - g_pts[k].z;
            float d2 = dx * dx + dz * dz;
            if (d2 < dBest) { dBest = d2; i = k; }
        }
        int ip = (i + 1) % n, im = (i - 1 + n) % n;
        float ex = g_pts[ip].x - g_pts[i].x, ez = g_pts[ip].z - g_pts[i].z;
        if (sqrtf(ex * ex + ez * ez) > 50.0f) {
            ex = g_pts[i].x - g_pts[im].x; ez = g_pts[i].z - g_pts[im].z;
        }
        float l = sqrtf(ex * ex + ez * ez);
        if (l < 1e-5f) l = 1.0f;
        float nx = -ez / l, nz = ex / l; /* normal IZQUIERDA (convencion world.c) */
        float lat = (rc->pos.x - g_pts[i].x) * nx + (rc->pos.z - g_pts[i].z) * nz;
        if (fabsf(lat) > maxLat) maxLat = fabsf(lat);
        if (fabsf(lat) > ROAD_HALF) offRoad++;
        if (fabsf(lat) > 4.65f) offWall++;
        tS[nT] = g_ss[i];
        tV[nT] = rc->speed;
        tL[nT] = lat;
        nT++;
    }

    /* trazado: cada 5 s, donde esta el rival */
    printf("\n--- trayectoria cada 5 s ---\n");
    printf("   t    s(m)   v(m/s)   lat(m)\n");
    for (int q = 0; q < nT; q += 300)
        printf("%5.1f %7.1f %7.2f %8.2f\n", q / 60.0f, tS[q], tV[q], tL[q]);

    /* anticipacion de frenada por apex: desde el apex hacia atras la fase de
       frenado es monota creciente; el onset es donde deja de crecer */
    printf("\n--- por apex (idx = muestra de ruta, s = arco m) ---\n");
    for (int k = 0; k < nApex; k++)
        printf("apex %d: idx=%d s=%.1f r=%.1f\n", k, apexes[k].idx, apexes[k].s, apexes[k].r);
    printf("apex  radio  v_apex  frenada_antes(m)  |lat|_ventana\n");
    float sumAnt = 0.0f;
    int   cntAnt = 0;
    for (int k = 0; k < nApex; k++) {
        float apexS = apexes[k].s;
        int jClose = -1;
        float dBest = 1e9f;
        for (int q = 0; q < nT; q++) {
            float dd = fabsf(SDist(tS[q], apexS, lapLen));
            if (dd < dBest) { dBest = dd; jClose = q; }
        }
        int j = jClose;
        for (int q = 0; q < (int)(200.0f * n / lapLen); q++) {
            int jm = (j - 1 + nT) % nT;
            if (tV[jm] < tV[j] - 0.01f) break;
            j = jm;
        }
        float ant = fabsf(SDist(tS[j], apexS, lapLen));
        float vApex = tV[jClose];
        float latWin = 0.0f;
        int span = (int)(40.0f * n / lapLen);
        for (int q = jClose - span; q <= jClose + span; q++) {
            int idx = (q + nT) % nT;
            if (fabsf(tL[idx]) > latWin) latWin = fabsf(tL[idx]);
        }
        printf("%4d  %5.1f  %6.2f  %13.1f  %12.2f\n", k, apexes[k].r, vApex,
               ant, latWin);
        if (ant > 1.0f) { sumAnt += ant; cntAnt++; }
    }
    const RivalCarState *rc = RivalCarGet();
    printf("\n--- resumen ---\n");
    printf("vueltas=%d lastLap=%.1f s\n", rc->laps, rc->lastLap);
    printf("anticipacion media de frenada: %.1f m (sobre %d apexes con frenada)\n",
           cntAnt ? sumAnt / cntAnt : 0.0f, cntAnt);
    printf("error lateral maximo: %.2f m\n", maxLat);
    printf("muestras fuera de via (|lat|>3.5): %d / %d\n", offRoad, nT);
    printf("muestras tras el muro (|lat|>4.65): %d\n", offWall);

    RivalCarUnload();
    TrackUnload();
    CloseWindow();
    free(g_pts); free(g_ss); free(g_rr); free(tS); free(tV); free(tL);
    printf("ok\n");
    return 0;
}
