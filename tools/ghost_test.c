/* C3: test headless del ghost del record.
 *
 * Camina la polilinea de la ruta (roads.bin, misma fuente que carga
 * japon.c) llamando TrackSetListener en cada paso, igual que main.c hace
 * cada frame con el coche del jugador. Verifica:
 *   - la vuelta genera build/ghost_3.bin
 *   - TrackGhostActive() y TrackGhostBestTime() tras el commit
 *   - una vuelta MAS LENTA no sobreescribe la traza
 *
 * Uso: ./ghost_test   (desde un directorio con assets/ y build/)
 */
#include "../include/track.h"
#include "../include/japon.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, int ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static long GhostFileSize(void)
{
    FILE *f = fopen("build/ghost_3.bin", "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}

/* tamano de la traza que RunLap debe esperar tras el cruce: la del coche
 * activo (g_runCar), no la legada — si la legada ya existe el poll saldria
 * al primer paso y el ghost de 10 Hz nunca muestrearia el wrap */
static int g_runCar = 0;

static long GhostFileSizeRun(void)
{
    if (g_runCar > 0) {
        char path[64];
        long sz;
        FILE *f;
        snprintf(path, sizeof(path), "build/ghost_3_%d.bin", g_runCar);
        f = fopen(path, "rb");
        if (!f) return -1;
        fseek(f, 0, SEEK_END);
        sz = ftell(f);
        fclose(f);
        return sz;
    }
    return GhostFileSize();
}

static long FileSize(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}

static float GhostFileBest(void)
{
    FILE *f = fopen("build/ghost_3.bin", "rb");
    if (!f) return 0.0f;
    char magic[8];
    int ver = 0;
    float best = 0.0f;
    int cnt = 0;
    if (fread(magic, 1, 8, f) == 8 && fread(&ver, 4, 1, f) == 1 &&
        fread(&best, 4, 1, f) == 1 && fread(&cnt, 4, 1, f) == 1) {
        if (memcmp(magic, "JPGHOST1", 8) != 0 || ver != 1) best = 0.0f;
    }
    fclose(f);
    return best;
}

typedef struct {
    float x, z, y, s;
} RoutePt;

/* sonda del delta de ghost (coord #18): estadisticas observadas dentro de
 * la vuelta que esta corriendo RunLap */
static int   g_dValidFrames = 0;
static int   g_dFrames = 0;
static float g_dMax = -1e9f;
static float g_dAbsMax = 0.0f;
static int   g_dbgCount = 0;
static float g_dVals[40000];
static int   g_dN = 0;

static void DeltaProbeReset(void)
{
    g_dValidFrames = 0;
    g_dFrames = 0;
    g_dMax = -1e9f;
    g_dAbsMax = 0.0f;
    g_dN = 0;
    g_dbgCount = 0;
}

static int CmpF(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}

static void DeltaProbe(float u)
{
    (void)u;
    g_dFrames++;
    if (!TrackGhostDeltaValid()) return;
    float d = TrackGhostDelta();
    if (d > g_dMax) g_dMax = d;
    if (fabsf(d) > g_dAbsMax) g_dAbsMax = fabsf(d);
    if (g_dN < (int)(sizeof(g_dVals) / sizeof(g_dVals[0])))
        g_dVals[g_dN++] = fabsf(d);
    g_dValidFrames++;
}

static RoutePt *LoadRoute(int *nOut)
{
    FILE *f = fopen("assets/mundo_japon/roads.bin", "rb");
    if (!f) return NULL;
    unsigned int cnt = 0;
    if (fread(&cnt, 4, 1, f) != 1 || cnt == 0 || cnt > 200000u) {
        fclose(f);
        return NULL;
    }
    unsigned int ver = 0;
    if (fread(&ver, 4, 1, f) != 1) {
        fclose(f);
        return NULL;
    }
    /* roads.bin v2: cabecera 8 B (count + version 2002), rec 26 B con s en m */
    if (ver != 2002u) {
        fclose(f);
        return NULL;
    }
    RoutePt *pts = (RoutePt *)malloc(sizeof(RoutePt) * (size_t)cnt);
    if (!pts) {
        fclose(f);
        return NULL;
    }
    for (unsigned int i = 0; i < cnt; i++) {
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

/* recorre la ruta ciclicamente con pasos de ~stepMeters; devuelve el
 * tiempo simulado al cruzar la meta (s) o -1 si no cerro */
static float RunLap(const RoutePt *pts, int n, float stepMeters, int maxSteps)
{
    int seg = 0;
    float t = 0.0f;
    float carry = stepMeters;
    float prevU = -1.0f;
    float yaw0 = 0.0f;
    for (int i = 0; i < maxSteps; i++) {
        float ax = pts[seg].x, az = pts[seg].z;
        float bx = pts[seg + 1].x, bz = pts[seg + 1].z;
        float segLen = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        if (segLen < 1e-4f) {
            seg = (seg + 1) % (n - 1);
            continue;
        }
        if (carry >= segLen) {
            carry -= segLen;
            seg = (seg + 1) % (n - 1);
            continue;
        }
        float k = carry / segLen;
        Vector3 pos = { ax + (bx - ax) * k, 0.0f, az + (bz - az) * k };
        pos.y = JaponHeightAt(pos.x, pos.z) + 0.5f;
        yaw0 = atan2f(-(bx - ax), -(bz - az));
        TrackSetListener(pos);
        t += 1.0f / 60.0f;
        carry += stepMeters;

        float d = 0.0f;
        float u = TrackProgressAt(pos.x, pos.z, &d);
        DeltaProbe(u);
        if (d < 25.0f) {
            if (prevU >= 0.0f && i > 100 &&
                ((prevU > 0.85f && u < 0.15f) ||
                 (prevU < 0.15f && u > 0.85f))) {
                /* el ghost muestrea a 10 Hz: el commit puede tardar unos
                 * pasos en materializarse tras el cruce */
                for (int k = 0; k < 20 && GhostFileSizeRun() < 0; k++) {
                    Vector3 p2 = pos;
                    p2.x += -sinf(yaw0) * stepMeters * (float)(k + 1);
                    p2.z += -cosf(yaw0) * stepMeters * (float)(k + 1);
                    p2.y = JaponHeightAt(p2.x, p2.z) + 0.5f;
                    TrackSetListener(p2);
                    t += 1.0f / 60.0f;
                }
                return t;
            }
            prevU = u;
        }
    }
    return -1.0f;
}

int main(void)
{
    /* JaponBuild sube mallas a GL: en PLATFORM_DESKTOP hace falta contexto
       antes (CI corre con Xvfb; en PLATFORM_MEMORY tambien funciona). */
    InitWindow(320, 240, "ghost_test");
    char buf[256];
    int n = 0;
    RoutePt *pts = LoadRoute(&n);
    if (!pts || n < 100) {
        CloseWindow();
        printf("FAIL: roads.bin no legible (%d pts)\n", n);
        return 1;
    }
    snprintf(buf, sizeof(buf), "%d puntos, s final %.0f m", n, pts[n - 1].s);
    Check("ruta cargada del asset", n > 1000, buf);

    if (!JaponLoadData()) {
        CloseWindow();
        printf("FAIL: no se pudieron cargar los datos japon\n");
        return 1;
    }
    TrackSelect(3);
    Check("pista japon seleccionada", TrackIsJaponTrack(), "TrackSelect(3)");

    remove("build/ghost_3.bin");
    Check("sin traza previa", GhostFileSize() < 0, "remove ok");

    float lap1 = RunLap(pts, n, 4.0f, 40000);
    snprintf(buf, sizeof(buf), "vuelta cerrada a los %.1f s", lap1);
    Check("vuelta completa recorrida (C3)", lap1 > 100.0f, buf);
    Check("traza presente justo tras el cruce (C3)", GhostFileSize() > 400,
          "commit en el wrap");

    long sz = GhostFileSize();
    snprintf(buf, sizeof(buf), "ghost_3.bin = %ld bytes", sz);
    Check("traza guardada tras la vuelta (C3)", sz > 400, buf);
    float best = GhostFileBest();
    snprintf(buf, sizeof(buf), "mejor tiempo %.1f s", best);
    Check("cabecera con tiempo valido (C3)", best > 100.0f && best < 5000.0f, buf);
    /* la recarga de la traza es perezosa (proximo frame en juego) */
    TrackSetListener((Vector3) { pts[0].x, pts[0].y + 0.5f, pts[0].z });
    Check("ghost activo para el HUD (C3)", TrackGhostActive(), "TrackGhostActive");
    snprintf(buf, sizeof(buf), "TrackGhostBestTime %.1f s",
             TrackGhostBestTime());
    Check("tiempo de referencia accesible (C3)",
          fabsf(TrackGhostBestTime() - best) < 0.5f, buf);

    /* segunda vuelta mas lenta (pasos de 2 m = el doble de frames): la
     * traza no debe sobreescribirse (el fichero conserva la vuelta 1) */
    DeltaProbeReset();
    float lap2 = RunLap(pts, n, 2.0f, 90000);
    float best2 = GhostFileBest();
    long sz2 = GhostFileSize();
    snprintf(buf, sizeof(buf), "vuelta 2 %.1f s vs best %.1f s, traza %ld B",
             lap2, best2, sz2);
    Check("vuelta lenta no sobreescribe (C3)",
          lap2 > lap1 && fabsf(best2 - best) < 0.5f && sz2 == sz, buf);

    snprintf(buf, sizeof(buf),
             "delta en %d/%d frames validos, max %+.1f s",
             g_dValidFrames, g_dFrames, g_dMax);
    Check("delta de ghost disponible con vuelta y traza (#18)",
          g_dValidFrames > 100, buf);
    snprintf(buf, sizeof(buf), "delta max de la vuelta lenta %+.1f s",
             g_dMax);
    Check("delta positivo al ir mas lento que el record (#18)",
          g_dMax > 30.0f, buf);

    /* J1: sectores. Tras la vuelta 1, el reloj de sectores debe tener los
     * 3 cortes coherentes: last ~ best en la primera vuelta, suma de los
     * 3 sectores ~ tiempo de vuelta, y lastLap registrado */
    Check("3 sectores definidos (J1)", TrackSectorCount() == 3, "u 0.25/0.50/0.75");
    float sLast = TrackSectorLast(0) + TrackSectorLast(1) + TrackSectorLast(2);
    snprintf(buf, sizeof(buf), "suma sectores %.1f s vs vuelta %.1f s",
             sLast, TrackLastLapTime());
    Check("suma de sectores = vuelta (J1)",
          sLast > 100.0f && fabsf(sLast - TrackLastLapTime()) < 1.0f, buf);
    /* la ultima vuelta fue la LENTA: los best de los sectores 1-2 vienen de
     * la vuelta 1, el delta del sector 3 es 0 (la lenta fue su mejor marca
     * en ese tramo si... no: la lenta tardo el doble, su best del sector 3
     * tambien se actualizo con la vuelta 1). Esperado: delta(0) y delta(1)
     * > 0 (la lenta fue mas lenta) y todos los best > 0 */
    int bestOk = TrackSectorBest(0) > 0.0f && TrackSectorBest(1) > 0.0f &&
                 TrackSectorBest(2) > 0.0f &&
                 TrackSectorDelta(0) > 0.0f && TrackSectorDelta(1) > 0.0f;
    snprintf(buf, sizeof(buf),
             "best %.1f/%.1f/%.1f s, delta %.1f/%.1f/%.1f s",
             TrackSectorBest(0), TrackSectorBest(1), TrackSectorBest(2),
             TrackSectorDelta(0), TrackSectorDelta(1), TrackSectorDelta(2));
    Check("best por sector y deltas positivos tras vuelta lenta (J1)",
          bestOk, buf);
    Check("bestLap accesible (J1)",
          fabsf(TrackBestLapTime() - lap1) < 1.0f,
          "TrackBestLapTime vs vuelta simulada");

    /* C3 extension: ghost por coche. Con TrackSetGhostCar(2) la vuelta
     * debe guardar en ghost_3_2.bin sin tocar la traza legada */
    long legacySz = sz2;
    TrackSetGhostCar(2);
    g_runCar = 2;
    remove("build/ghost_3_2.bin");
    float lap3 = RunLap(pts, n, 4.0f, 40000);
    snprintf(buf, sizeof(buf), "vuelta coche 2 %.1f s", lap3);
    Check("vuelta con coche propio cerrada (C3b)", lap3 > 100.0f, buf);
    long carSz = FileSize("build/ghost_3_2.bin");
    snprintf(buf, sizeof(buf), "ghost_3_2.bin = %ld B, legada = %ld B",
             carSz, legacySz);
    Check("traza por coche separada (C3b)",
          carSz > 400 && legacySz == sz2, buf);
    TrackSetGhostCar(0);
    g_runCar = 0;
    TrackSetListener((Vector3) { pts[0].x, pts[0].y + 0.5f, pts[0].z });
    snprintf(buf, sizeof(buf), "TrackGhostBestTime %.1f s", TrackGhostBestTime());
    Check("vuelta al ghost legado (C3b)",
          TrackGhostActive() && fabsf(TrackGhostBestTime() - best) < 0.5f, buf);

    /* coord #18: al ritmo del record el delta debe mantenerse cerca de 0.
     * Metrica robusta (mediana/p95/p99 + fraccion de outliers): en los
     * cruces de la ruta el progreso u se engancha a la rama equivocada
     * unos frames y el match por u da lecturas desviadas en ESA zona
     * (limitacion conocida del enfoque, ver GhostDeltaUpdate); fuera de
     * los cruces el delta es sub-segundo. Tras el remuestreo C1 de la
     * trazada (BRAVO 2026-12-08) los cruces de horquilla cambiaron de
     * geometria y el peor cruce aislado puede dar un outlier grande: se
     * exige p99 < 10 s y outliers > 5 s por debajo del 1% (debe detectar
     * desincronizacion sistematica, no picos aislados de cruce). */
    DeltaProbeReset();
    RunLap(pts, n, 4.0f, 40000);
    qsort(g_dVals, (size_t)g_dN, sizeof(float), CmpF);
    float med = g_dN > 0 ? g_dVals[g_dN / 2] : 1e9f;
    float p95 = g_dN > 0 ? g_dVals[(g_dN * 95) / 100] : 1e9f;
    float p99 = g_dN > 0 ? g_dVals[(g_dN * 99) / 100] : 1e9f;
    int outliers = 0;
    for (int i = 0; i < g_dN; i++)
        if (g_dVals[i] > 5.0f) outliers++;
    snprintf(buf, sizeof(buf),
             "delta mediana %.3f s, p95 %.2f s, p99 %.2f s, outliers>5s "
             "%d/%d, |max| %.2f s",
             med, p95, p99, outliers, g_dN, g_dAbsMax);
    Check("delta ~0 al ritmo del record (#18)",
          g_dN > 100 && med < 1.0f && p95 < 5.0f && p99 < 10.0f &&
          outliers * 100 < g_dN, buf);

    free(pts);
    CloseWindow();
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS",
           g_fails);
    return g_fails == 0 ? 0 : 1;
}
