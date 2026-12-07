/* Q1: perfil de presupuesto para Celeron 847 (2C/2T, 1.1 GHz, Sandy Bridge).
 *
 * Mide, 100% CPU y sin ventana (igual que japon_test):
 *   1. bake/carga de datos del mundo (JaponLoadData)
 *   2. frame de simulacion/streaming completo: JaponSetListener (trafico +
 *      rivales + lluvia + modos + EnsureTiles) recorriendo la ruta a 25 m/s
 *   3. consultas de altura (JaponHeightAt, base de la fisica del coche)
 *   4. consultas de progreso (JaponProgressAt/RoadQuery, base de IA y modos)
 *   5. coste de stream-in de tiles: peor frame (spike de horneado)
 *
 * El coste de DIBUJADO no es medible headless (necesita GL): se mide in-game
 * con JaponPerfLine() (draw/tiles/build/hm por frame). Ver
 * docs/PRESUPUESTO-CEL847.md para metodologia y extrapolacion.
 *
 * Uso: ./bench   (desde un directorio con assets/)
 */
#include "../include/japon.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    float x, z, y, s;
} RoutePt;

static RoutePt *LoadRoute(int *nOut)
{
    FILE *f = fopen("assets/mundo_japon/roads.bin", "rb");
    if (!f) return NULL;
    unsigned int cnt = 0;
    if (fread(&cnt, 4, 1, f) != 1 || cnt == 0 || cnt > 200000u) {
        fclose(f);
        return NULL;
    }
    unsigned int version = 0;
    if (fread(&version, 4, 1, f) != 1) {
        fclose(f);
        return NULL;
    }
    (void)version;
    RoutePt *pts = (RoutePt *)malloc(sizeof(RoutePt) * (size_t)cnt);
    if (!pts) {
        fclose(f);
        return NULL;
    }
    for (unsigned int i = 0; i < cnt; i++) {
        /* formato real de roads.bin: u32 n + u32 version + por punto
         * 4 floats (x,z,y,s) + 2 bytes (wall,flags) + 2 floats (halfL,
         * halfR). El parser viejo leia 17 bytes/pt y descincronizaba: la
         * ruta media -0.0 m y el bench no simulaba ni un frame. */
        float rec[4];
        unsigned char meta[2];
        float halves[2];
        if (fread(rec, sizeof(float), 4, f) != 4 ||
            fread(meta, 1, 2, f) != 2 ||
            fread(halves, sizeof(float), 2, f) != 2) {
            free(pts);
            fclose(f);
            return NULL;
        }
        pts[i].x = rec[0];
        pts[i].z = rec[1];
        pts[i].y = rec[2];
        pts[i].s = rec[3];
    }
    fclose(f);
    *nOut = (int)cnt;
    return pts;
}

static double MsSince(double t0)
{
    return (GetTime() - t0) * 1000.0;
}

static int CmpFloat(const void *a, const void *b)
{
    float fa = *(const float *)a, fb = *(const float *)b;
    return (fa > fb) - (fa < fb);
}

static float Pct(float *arr, int n, float p)
{
    if (n <= 0) return 0.0f;
    float *copy = (float *)malloc(sizeof(float) * (size_t)n);
    memcpy(copy, arr, sizeof(float) * (size_t)n);
    qsort(copy, (size_t)n, sizeof(float), CmpFloat);
    int idx = (int)(p * (float)(n - 1));
    if (idx < 0) idx = 0;
    if (idx >= n) idx = n - 1;
    float v = copy[idx];
    free(copy);
    return v;
}

int main(void)
{
    int nRoute = 0;
    RoutePt *route = LoadRoute(&nRoute);
    if (!route || nRoute < 2) {
        printf("bench: FALLO al leer assets/mundo_japon/roads.bin (ejecutar desde el repo)\n");
        return 1;
    }
    float routeLen = route[nRoute - 1].s;
    printf("== bench Q1: presupuesto Celeron 847 ==\n");
    printf("ruta: %d pts, %.1f m\n", nRoute, routeLen);

    /* 1. carga/horneado de datos */
    double t0 = GetTime();
    bool loaded = JaponLoadData();
    double loadMs = MsSince(t0);
    printf("carga JaponLoadData: %.1f ms (ok=%d) — una vez por arranque\n",
           loadMs, loaded ? 1 : 0);
    if (!loaded) {
        free(route);
        return 1;
    }

    /* 2. frames de simulacion+streaming: vuelta completa a 25 m/s, dt=1/60 */
    int maxFrames = 12000;
    float *frameMs = (float *)malloc(sizeof(float) * (size_t)maxFrames);
    int nFrames = 0;
    float speed = 25.0f;
    float dt = 1.0f / 60.0f;
    float step = speed * dt;
    float dist = 0.0f;
    int idx = 0;
    int tilesMax = 0, residentsMax = 0;
    double simTotal = 0.0;
    Vector3 prev = { route[0].x, route[0].y, route[0].z };
    JaponSetListener(prev);
    while (dist < routeLen && nFrames < maxFrames) {
        dist += step;
        while (idx < nRoute - 1 && route[idx + 1].s < dist) idx++;
        RoutePt *a = &route[idx];
        RoutePt *b = &route[(idx + 1) % nRoute];
        float segLen = (b->s - a->s);
        if (segLen <= 0.0f) segLen = 1.0f;
        float u = (dist - a->s) / segLen;
        if (u > 1.0f) u = 1.0f;
        Vector3 pos = { a->x + (b->x - a->x) * u,
                        a->y + (b->y - a->y) * u,
                        a->z + (b->z - a->z) * u };
        double tf = GetTime();
        JaponSetListener(pos);
        double ms = MsSince(tf);
        simTotal += ms;
        if (ms < 5000.0f && nFrames < maxFrames) frameMs[nFrames++] = (float)ms;
        int tiles = JaponWorldTileCount();
        int res = JaponWorldResidentCount();
        if (tiles > tilesMax) tilesMax = tiles;
        if (res > residentsMax) residentsMax = res;
        prev = pos;
    }
    float avg = 0.0f;
    for (int i = 0; i < nFrames; i++) avg += frameMs[i];
    avg = nFrames > 0 ? avg / (float)nFrames : 0.0f;
    printf("frame sim+stream (JaponSetListener): avg %.3f ms | p50 %.3f | p95 %.3f | max %.3f ms  (%d frames, %.1f s simulados)\n",
           avg, Pct(frameMs, nFrames, 0.50f), Pct(frameMs, nFrames, 0.95f),
           Pct(frameMs, nFrames, 1.0f), nFrames, (float)nFrames * dt);
    printf("  -> extrapolado a Celeron 847 (x4 conservador): avg %.2f ms | p95 %.2f ms\n",
           avg * 4.0f, Pct(frameMs, nFrames, 0.95f) * 4.0f);
    printf("tiles max residentes: %d (mundo %d)\n", residentsMax, tilesMax);

    /* 3. altura: base de fisica (4 ruedas + suelo por frame) */
    const int NH = 200000;
    t0 = GetTime();
    float acc = 0.0f;
    for (int i = 0; i < NH; i++) {
        float fx = fmodf((float)i * 13.37f, 40.0f) - 20.0f;
        float fz = fmodf((float)i * 7.77f, 40.0f) - 20.0f;
        acc += JaponHeightAt(prev.x + fx, prev.z + fz);
    }
    double hMs = MsSince(t0);
    printf("JaponHeightAt: %.3f us/consulta (%d consultas, %.1f ms, checksum %.1f)\n",
           hMs * 1000.0 / (double)NH, NH, hMs, acc);

    /* 4. progreso: base de IA, modos J2-J6, ghost */
    const int NP = 50000;
    t0 = GetTime();
    float pd = 0.0f;
    for (int i = 0; i < NP; i++) {
        float fx = fmodf((float)i * 11.11f, 30.0f) - 15.0f;
        float fz = fmodf((float)i * 5.55f, 30.0f) - 15.0f;
        pd += JaponProgressAt(prev.x + fx, prev.z + fz, NULL);
    }
    double pMs = MsSince(t0);
    printf("JaponProgressAt: %.3f us/consulta (%d consultas, %.1f ms, checksum %.4f)\n",
           pMs * 1000.0 / (double)NP, NP, pMs, pd);

    /* 5. spike de stream-in: peor frame ya capturado arriba (max frameMs) */
    float worst = Pct(frameMs, nFrames, 1.0f);
    printf("spike de horneado (peor frame): %.2f ms -> a x4: %.2f ms (budget 33.3 ms @30fps)\n",
           worst, worst * 4.0f);

    printf("\nresumen @Celeron 847 estimado (x4): sim+stream avg %.2f ms, p95 %.2f ms, "
           "peor spike %.2f ms, fisica-altura %.2f us/frame (4 ruedas), IA/modos %.2f us/frame (~30 consultas)\n",
           avg * 4.0f, Pct(frameMs, nFrames, 0.95f) * 4.0f, worst * 4.0f,
           hMs * 1000.0 / (double)NH * 4.0f * 4.0f,
           pMs * 1000.0 / (double)NP * 4.0f * 30.0f);
    printf("resto del budget @30fps (33.3 ms): draw in-game con JaponPerfLine()\n");

    free(frameMs);
    free(route);
    return 0;
}
