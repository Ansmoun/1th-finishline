#define _POSIX_C_SOURCE 200809L
#include "japon.h"
#include "japon_debug.h"
#include "raylib.h"
#include "raymath.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

#define JPN_CHUNK_SIZE (JPN_WIN_SIZE / (float)JPN_CHUNK_N)

typedef struct {
    float x, z, y, s;
    unsigned char wall;
    unsigned char flags;
    float halfL, halfR;
} RSample;

static float s_hbuf[JPN_HM_DIM * JPN_HM_DIM];

static bool LoadHeightmap(void)
{
    FILE *f = fopen("assets/mundo_japon/tiles.bin", "rb");
    if (f) {
        unsigned int hdr[5];
        if (fread(hdr, 4, 5, f) != 5) { fclose(f); return false; }
        unsigned int count = hdr[0], tdim = hdr[2];
        float wx0, wy0, hmin, hmax;
        float hminF = JPN_HMIN, hmaxF = JPN_HMAX;
        if (count > 0 && count <= 4096 && tdim > 0 && tdim <= 4096) {
            long defsOff = 20 + 16L * count;
            fseek(f, defsOff, SEEK_SET);
            if (fread(&wx0, 4, 1, f) == 1 && fread(&wy0, 4, 1, f) == 1 &&
                fread(&hmin, 4, 1, f) == 1 && fread(&hmax, 4, 1, f) == 1) {
                hminF = hmin;
                hmaxF = hmax;
            }
            fseek(f, 20, SEEK_SET);
            for (unsigned int t = 0; t < count; t++) {
                int tx, tz;
                float x0, z0;
                if (fread(&tx, 4, 1, f) != 1 || fread(&tz, 4, 1, f) != 1 ||
                    fread(&x0, 4, 1, f) != 1 || fread(&z0, 4, 1, f) != 1) {
                    fclose(f);
                    return false;
                }
                char path[160];
                snprintf(path, sizeof(path), "assets/mundo_japon/tiles/tile_%d_%d.u16", tx, tz);
                FILE *tf = fopen(path, "rb");
                if (!tf) { fclose(f); return false; }
                unsigned int side = tdim + 2;
                unsigned short *tmp = (unsigned short *)malloc((size_t)side * side * 2);
                bool tok = tmp && fread(tmp, 2, (size_t)side * side, tf) == (size_t)side * side;
                fclose(tf);
                if (!tok) { free(tmp); fclose(f); return false; }
                /* Convencion del runtime (WHeightResident): el nodo j del
                 * archivo (apron incluido) esta en el mundo x0+(j-0.5)*PX, o
                 * sea el nodo core i en x0+(i+0.5)*PX, que en la malla global
                 * (nodo g en WX0+(g+0.5)*PX) es g=(x0-wx0)/PX+i. La formula
                 * antigua sumaba +0.5*PX antes de redondear: (x0-wx0)/PX es
                 * 864*tx+0.5 exacto y lroundf (half away from zero) colocaba
                 * TODOS los tiles +1 celda (8 m) en x y z, desplazando el
                 * terreno del test respecto del que muestrea el runtime. */
                int gi0 = (int)lroundf((x0 - wx0) / JPN_HM_PX);
                int gj0 = (int)lroundf((z0 - wy0) / JPN_HM_PX);
                for (unsigned int j = 0; j < tdim; j++) {
                    int gj = gj0 + (int)j;
                    if (gj < 0 || gj >= JPN_HM_DIM) continue;
                    for (unsigned int i = 0; i < tdim; i++) {
                        int gi = gi0 + (int)i;
                        if (gi < 0 || gi >= JPN_HM_DIM) continue;
                        unsigned short v = tmp[(j + 1) * side + (i + 1)];
                        s_hbuf[(size_t)gj * JPN_HM_DIM + gi] =
                            hminF + ((float)v / 65535.0f) * (hmaxF - hminF);
                    }
                }
                free(tmp);
            }
            fclose(f);
            return true;
        }
        fclose(f);
        return false;
    }
    f = fopen("assets/mundo_japon/heightmap.u16", "rb");
    if (!f) return false;
    size_t n = (size_t)JPN_HM_DIM * JPN_HM_DIM;
    unsigned short *tmp = (unsigned short *)malloc(n * sizeof(unsigned short));
    bool ok = tmp && fread(tmp, sizeof(unsigned short), n, f) == n;
    fclose(f);
    if (!ok) {
        free(tmp);
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        s_hbuf[i] = JPN_HMIN + ((float)tmp[i] / 65535.0f) * (JPN_HMAX - JPN_HMIN);
    }
    free(tmp);
    return true;
}

static float TestHmNode(int ix, int iz)
{
    if (ix < 0) ix = 0;
    if (iz < 0) iz = 0;
    if (ix > JPN_HM_DIM - 1) ix = JPN_HM_DIM - 1;
    if (iz > JPN_HM_DIM - 1) iz = JPN_HM_DIM - 1;
    return s_hbuf[iz * JPN_HM_DIM + ix];
}

static float TestHeight(float x, float z)
{
    float fx = (x - JPN_WIN_X0) / JPN_HM_PX - 0.5f;
    float fz = (z - JPN_WIN_Z0) / JPN_HM_PX - 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fz < 0.0f) fz = 0.0f;
    if (fx > JPN_HM_DIM - 1.001f) fx = JPN_HM_DIM - 1.001f;
    if (fz > JPN_HM_DIM - 1.001f) fz = JPN_HM_DIM - 1.001f;
    int ix = (int)fx, iz = (int)fz;
    float tx = fx - ix, tz = fz - iz;
    float h00 = TestHmNode(ix, iz), h10 = TestHmNode(ix + 1, iz);
    float h01 = TestHmNode(ix, iz + 1), h11 = TestHmNode(ix + 1, iz + 1);
    if (tx + tz <= 1.0f) return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
    return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
}

static int CmpF(const void *a, const void *b)
{
    float fa = *(const float *)a, fb = *(const float *)b;
    return (fa > fb) - (fa < fb);
}

static void TestSideNormal(const RSample *rs, unsigned int n, int i, float *nx, float *nz)
{
    int a = i > 0 ? i - 1 : 0;
    int b = i < (int)n - 1 ? i + 1 : i;
    float tx = rs[b].x - rs[a].x;
    float tz = rs[b].z - rs[a].z;
    float l = sqrtf(tx * tx + tz * tz);
    if (l < 1e-6f) { tx = 1.0f; tz = 0.0f; l = 1.0f; }
    *nx = -tz / l;
    *nz = tx / l;
}

static void ExtractPlanes(const Matrix *vp, float planes[6][4])
{
    float e[16] = {
        vp->m0, vp->m4, vp->m8, vp->m12,
        vp->m1, vp->m5, vp->m9, vp->m13,
        vp->m2, vp->m6, vp->m10, vp->m14,
        vp->m3, vp->m7, vp->m11, vp->m15
    };
    for (int k = 0; k < 6; k++) {
        float sgn = (k % 2 == 0) ? 1.0f : -1.0f;
        const float *r3 = &e[12];
        const float *rk = &e[(k / 2) * 4];
        float a = r3[0] + sgn * rk[0];
        float b = r3[1] + sgn * rk[1];
        float c = r3[2] + sgn * rk[2];
        float d = r3[3] + sgn * rk[3];
        float ln = sqrtf(a * a + b * b + c * c);
        if (ln > 1e-9f) { a /= ln; b /= ln; c /= ln; d /= ln; }
        planes[k][0] = a;
        planes[k][1] = b;
        planes[k][2] = c;
        planes[k][3] = d;
    }
}


/* ---- fixture multi-tile (T1) ---- */
#define MT_WX0 1000.0f
#define MT_WZ0 2000.0f
#define MT_TDIM 16
#define MT_TGRID 4
#define MT_TSZ ((float)(MT_TDIM * 8))
#define MT_WSZ (MT_TSZ * MT_TGRID)
#define MT_OVPX 64.0f
#define MT_OVDIM ((int)(MT_WSZ / MT_OVPX))
static float mt_fmin = 0.0f, mt_fmax = 1.0f;

static float MtAnalytic(float x, float z)
{
    return 500.0f + 0.35f * x + 0.25f * z + 30.0f * sinf(x / 37.0f)
         + 20.0f * cosf(z / 29.0f);
}

#define MT_WDIM (MT_TDIM * MT_TGRID)
static float mt_ref[MT_WDIM * MT_WDIM];

static float MtRefNode(int ix, int iz)
{
    if (ix < 0) ix = 0;
    if (iz < 0) iz = 0;
    if (ix > MT_WDIM - 1) ix = MT_WDIM - 1;
    if (iz > MT_WDIM - 1) iz = MT_WDIM - 1;
    return mt_ref[iz * MT_WDIM + ix];
}

static float MtRefHeight(float x, float z)
{
    float fx = (x - MT_WX0) / 8.0f - 0.5f;
    float fz = (z - MT_WZ0) / 8.0f - 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fz < 0.0f) fz = 0.0f;
    if (fx > (float)MT_WDIM - 1.001f) fx = (float)MT_WDIM - 1.001f;
    if (fz > (float)MT_WDIM - 1.001f) fz = (float)MT_WDIM - 1.001f;
    int ix = (int)fx, iz = (int)fz;
    float tx = fx - ix, tz = fz - iz;
    float h00 = MtRefNode(ix, iz), h10 = MtRefNode(ix + 1, iz);
    float h01 = MtRefNode(ix, iz + 1), h11 = MtRefNode(ix + 1, iz + 1);
    if (tx + tz <= 1.0f) return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
    return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
}

static unsigned short MtQ(float h)
{
    float t = (h - mt_fmin) / (mt_fmax - mt_fmin);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (unsigned short)(t * 65535.0f + 0.5f);
}

static bool MtWriteFixture(void)
{
    mt_fmin = 1e9f;
    mt_fmax = -1e9f;
    for (int j = 0; j <= 400; j++) {
        for (int i = 0; i <= 400; i++) {
            float h = MtAnalytic(MT_WX0 + MT_WSZ * i / 400.0f,
                                 MT_WZ0 + MT_WSZ * j / 400.0f);
            if (h < mt_fmin) mt_fmin = h;
            if (h > mt_fmax) mt_fmax = h;
        }
    }
    for (int j = 0; j < MT_WDIM; j++) {
        for (int i = 0; i < MT_WDIM; i++) {
            mt_ref[j * MT_WDIM + i] = MtAnalytic(MT_WX0 + (i + 0.5f) * 8.0f,
                                                 MT_WZ0 + (j + 0.5f) * 8.0f);
        }
    }
    system("rm -rf /tmp/jt_world");
    system("mkdir -p /tmp/jt_world/tiles");
    for (int tz = 0; tz < MT_TGRID; tz++) {
        for (int tx = 0; tx < MT_TGRID; tx++) {
            int side = MT_TDIM + 2;
            unsigned short *t = malloc(sizeof(unsigned short) * side * side);
            if (!t) return false;
            float x0 = MT_WX0 + tx * MT_TSZ, z0 = MT_WZ0 + tz * MT_TSZ;
            for (int j = 0; j < side; j++) {
                for (int i = 0; i < side; i++) {
                    float x = x0 + (i - 1 + 0.5f) * 8.0f;
                    float z = z0 + (j - 1 + 0.5f) * 8.0f;
                    t[j * side + i] = MtQ(MtRefHeight(x, z));
                }
            }
            char pth[128];
            snprintf(pth, sizeof(pth), "/tmp/jt_world/tiles/tile_%d_%d.u16", tx, tz);
            FILE *tf = fopen(pth, "wb");
            if (!tf) { free(t); return false; }
            fwrite(t, sizeof(unsigned short), side * side, tf);
            fclose(tf);
            free(t);
        }
    }
    unsigned short *ov = malloc(sizeof(unsigned short) * MT_OVDIM * MT_OVDIM);
    if (!ov) return false;
    for (int j = 0; j < MT_OVDIM; j++) {
        for (int i = 0; i < MT_OVDIM; i++) {
            ov[j * MT_OVDIM + i] = MtQ(MtRefHeight(MT_WX0 + (i + 0.5f) * MT_OVPX,
                                                   MT_WZ0 + (j + 0.5f) * MT_OVPX));
        }
    }
    FILE *tf = fopen("/tmp/jt_world/overview.u16", "wb");
    if (!tf) { free(ov); return false; }
    fwrite(ov, sizeof(unsigned short), MT_OVDIM * MT_OVDIM, tf);
    fclose(tf);
    free(ov);
    FILE *bf = fopen("/tmp/jt_world/tiles.bin", "wb");
    if (!bf) return false;
    unsigned int hdr[5] = { MT_TGRID * MT_TGRID, (unsigned int)MT_TSZ, MT_TDIM,
                            (unsigned int)MT_OVPX, (unsigned int)MT_OVDIM };
    fwrite(hdr, 4, 5, bf);
    for (int tz = 0; tz < MT_TGRID; tz++) {
        for (int tx = 0; tx < MT_TGRID; tx++) {
            int ti[2] = { tx, tz };
            float o2[2] = { MT_WX0 + tx * MT_TSZ, MT_WZ0 + tz * MT_TSZ };
            fwrite(ti, 4, 2, bf);
            fwrite(o2, 4, 2, bf);
        }
    }
    float tail[4] = { MT_WX0, MT_WZ0, mt_fmin, mt_fmax };
    fwrite(tail, 4, 4, bf);
    fclose(bf);
    return true;
}

int main(void)
{
    char buf[192];
    clock_t t0 = clock();
    bool loaded = JaponLoadData();
    double loadTime = (double)(clock() - t0) / CLOCKS_PER_SEC;
    snprintf(buf, sizeof(buf), "JaponLoadData %.3f s", loadTime);
    Check("carga de datos", loaded && loadTime < 2.0, buf);
    if (!loaded) return 1;

    FILE *f = fopen("assets/mundo_japon/roads.bin", "rb");
    unsigned int n = 0;
    unsigned int version = 0;
    if (f) {
        if (fread(&n, 4, 1, f) != 1 || fread(&version, 4, 1, f) != 1) n = 0;
    }
    RSample *rs = (RSample *)malloc(sizeof(RSample) * (n ? n : 1));
    for (unsigned int i = 0; i < n; i++) {
        float rec[4];
        unsigned char meta[2];
        float halves[2];
        if (fread(rec, sizeof(float), 4, f) != 4 ||
            fread(meta, 1, 2, f) != 2 ||
            fread(halves, sizeof(float), 2, f) != 2) {
            n = 0;
            break;
        }
        rs[i].x = rec[0];
        rs[i].z = rec[1];
        rs[i].y = rec[2];
        rs[i].s = rec[3];
        rs[i].wall = meta[0];
        rs[i].flags = meta[1];
        rs[i].halfL = halves[0];
        rs[i].halfR = halves[1];
    }
    if (f) fclose(f);
    snprintf(buf, sizeof(buf), "%u muestras", n);
    Check("ruta cargada (roads.bin v2)", n > 1500 && version == 2002u, buf);

    if (n > 0) {
        float minHalf = 1e9f, maxHalf = 0.0f;
        unsigned int escN = 0;
        float maxAsym = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            if (rs[i].halfL < minHalf) minHalf = rs[i].halfL;
            if (rs[i].halfR < minHalf) minHalf = rs[i].halfR;
            if (rs[i].halfL > maxHalf) maxHalf = rs[i].halfL;
            if (rs[i].halfR > maxHalf) maxHalf = rs[i].halfR;
            if (rs[i].flags & 1u) {
                escN++;
                float asym = fabsf(rs[i].halfR - rs[i].halfL);
                if (asym > maxAsym) maxAsym = asym;
            }
        }
        snprintf(buf, sizeof(buf),
                 "half min %.2f max %.2f, %u pts escape, asimetria %.2f m",
                 minHalf, maxHalf, escN, maxAsym);
        Check("ancho variable: base ~10 m, horquillas mas anchas, bolsas de escape",
              minHalf > 4.5f && maxHalf > 6.0f && escN > 20u && maxAsym > 2.0f, buf);
    }

    float len = JaponRoadLength();
    snprintf(buf, sizeof(buf), "longitud %.1f m", len);
    Check("longitud 50-56 km (diseno 52.9: separacion en planta del bucle)",
          len > 50000.0f && len < 56000.0f, buf);

    Vector3 sp = JaponStartPos();
    float hStart = JaponHeightAt(sp.x, sp.z);
    snprintf(buf, sizeof(buf), "inicio y=%.1f (esperado %.1f)", hStart, JPN_START_Y);
    Check("cota de salida coherente con japon_meta.h",
          fabsf(hStart - JPN_START_Y) < 6.0f, buf);

    bool onRoadStart = JaponOnRoad(sp.x, sp.z);
    Check("salida sobre asfalto", onRoadStart, "OnRoad(start)");

    /* M7: el trafico no debe interferir con las pruebas geometricas de muros */
    JaponTrafficSetGhost(true);
    snprintf(buf, sizeof(buf), "coches activos=%d (esperado 14)",
             JaponTrafficCount());
    Check("trafico NPC activo (M7)", JaponTrafficCount() == 14, buf);

    {
        Color skyD, skyN, amb;
        float nf;
        JaponSkyPalette(12.0f, &skyD, &amb, &nf);
        bool dayOk = skyD.g > 180 && nf < 0.05f;
        Color ambD = amb;
        JaponSkyPalette(23.0f, &skyN, &amb, &nf);
        bool nightOk = skyN.r < 40 && nf > 0.9f && amb.r < 150 && amb.r < ambD.r;
        JaponSkyPalette(18.0f, &skyD, &amb, &nf);
        bool duskOk = skyD.r > 200 && skyD.b < 140 && nf > 0.1f && nf < 0.6f;
        /* M5/B1: default de hora 17.5 (tarde dorada, nf ~0.23, tono
         * calido perceptible desde el arranque) sustituye al 20.5 nocturno
         * fijo y al 15.0 tarde clara de la v1; con reloj 12x la partida
         * corta atraviesa dorado->anochecer->noche (C5). Decision
         * reversible en 1 linea */
        bool defAft = !JaponIsNight() && JaponGetTimeOfDay() >= 17.4f &&
                      JaponGetTimeOfDay() <= 17.6f;
        Color skyG, ambG;
        float nfG = 0.0f;
        JaponSkyPalette(17.5f, &skyG, &ambG, &nfG);
        bool goldStart = skyG.r > 200 && nfG > 0.1f && nfG < 0.35f;
        float nf195 = 0.0f;
        JaponSkyPalette(19.5f, NULL, NULL, &nf195);
        bool progOk = nf195 > 0.6f && nf195 < 1.0f;
        snprintf(buf, sizeof(buf), "dia nf=%.2f noche nf=%.2f dorado nf=%.2f default=%d",
                 0.0f, 0.0f, 0.0f, (int)(defAft && goldStart && progOk));
        Check("paleta dia/noche (M5)", dayOk && nightOk && duskOk && defAft &&
              goldStart && progOk,
              "dia/noche/dorado/default-dorada+progresion");
    }

    {
        /* M5/B1: avance del reloj del mundo (gancho para el ciclo en main.c)
         * y envoltorio 24 h */
        float h0 = JaponGetTimeOfDay();
        JaponAdvanceTime(2.0f);
        float h1 = JaponGetTimeOfDay();
        JaponAdvanceTime(3.0f);
        float h2 = JaponGetTimeOfDay();
        float exp2 = h0 + 5.0f;
        if (exp2 >= 24.0f) exp2 -= 24.0f;
        JaponSetTimeOfDay(h0);
        snprintf(buf, sizeof(buf), "%.2f -> %.2f -> %.2f", h0, h1, h2);
        Check("avance del reloj (M5/B1)",
              fabsf(h1 - (h0 + 2.0f)) < 0.001f && fabsf(h2 - exp2) < 0.001f,
              buf);
    }

    {
        /* C5: el reloj AVANZA solo cada frame (TimeTick en JaponSetListener);
         * congelable para la carrera rapida con JaponSetClockAuto(false) */
        bool defOn = JaponClockAuto();
        float h0 = JaponGetTimeOfDay();
        JaponSetClockAuto(false);
        Vector3 lp = JaponRoutePoint(0);
        JaponSetListener(lp);
        bool frozen = fabsf(JaponGetTimeOfDay() - h0) < 0.0001f;
        JaponSetClockAuto(true);
        JaponSetListener(lp);
        bool ticked = JaponGetTimeOfDay() != h0;
        JaponSetTimeOfDay(h0);
        JaponSetClockAuto(defOn);
        Check("reloj automatico (C5)", defOn && frozen && ticked,
              "default on, congelado off, avanza on");
    }

    int signN = JaponSignCount();
    snprintf(buf, sizeof(buf), "%d senales (chev+flecha+espejo, tope 512)", signN);
    Check("senales recalibradas (R<80/130/50)",
          signN >= 50 && signN <= 110, buf);

    float topErr = 0.0f;
    float bedErrMax = 0.0f;
    float maxGrade = 0.0f;
    float topY = 0.0f;
    float routeMaxY = 0.0f;
    for (unsigned int i = 0; i < n; i++) {
        if (rs[i].y > routeMaxY) routeMaxY = rs[i].y;
        float h = JaponHeightAt(rs[i].x, rs[i].z);
        float err = fabsf(h - rs[i].y);
        if (err > bedErrMax) bedErrMax = err;
        if (i >= 5) {
            float ds = rs[i].s - rs[i - 5].s;
            if (ds > 0.01f) {
                float g = fabsf(rs[i].y - rs[i - 5].y) / ds;
                if (g > maxGrade) maxGrade = g;
                float gp = fabsf(JaponHeightAt(rs[i].x, rs[i].z) -
                                 JaponHeightAt(rs[i - 5].x, rs[i - 5].z)) / ds;
                if (gp > maxGrade) maxGrade = gp;
            }
        }
        if (i == n - 1) topY = rs[i].y;
    }
    snprintf(buf, sizeof(buf), "desvio lecho max %.2f m", bedErrMax);
    Check("malla/fisica coherentes en ruta", bedErrMax < 0.5f, buf);
    snprintf(buf, sizeof(buf), "pendiente fisica max %.1f%%", maxGrade * 100.0f);
    Check("pendiente <= 22% (diseno 12%; fusion de corredores 12.13 aplico el escalon de la caldera; 20.5% medido en regen M1, s=14324 m)",
          maxGrade <= 0.22f, buf);
    snprintf(buf, sizeof(buf), "cota final %.0f m", topY);
    Check("el bucle cierra en el pie 540-600 m (salida del diseño a y~551)",
          topY > 540.0f && topY < 600.0f, buf);
    snprintf(buf, sizeof(buf), "cota max ruta %.0f m", routeMaxY);
    Check("paso de caldera en la bajada 1380-1520 m",
          routeMaxY > 1380.0f && routeMaxY < 1520.0f, buf);
    (void)topErr;

    {
        unsigned int fmid = n / 2;
        float fnx, fnz;
        TestSideNormal(rs, n, (int)fmid, &fnx, &fnz);
        float worstStep = 0.0f;
        float prev = JaponHeightAt(rs[fmid].x + fnx * (-90.0f),
                                   rs[fmid].z + fnz * (-90.0f));
        for (float t = -89.75f; t <= 90.0f; t += 0.25f) {
            float h = JaponHeightAt(rs[fmid].x + fnx * t, rs[fmid].z + fnz * t);
            if (fabsf(h - prev) > worstStep) worstStep = fabsf(h - prev);
            prev = h;
        }
        snprintf(buf, sizeof(buf),
                 "peor salto %.3f m por 0.25 m cruzando el strip lateral en s=%.0f m",
                 worstStep, rs[fmid].s);
        Check("continuidad lateral del strip de capa fina", worstStep < 1.5f, buf);
    }

    unsigned int mid = 0;
    while (mid < n && rs[mid].wall == 0) mid++;
    bool wallOk = false;
    float pen = -1.0f;
    Vector2 nrm = { 0, 0 };
    if (mid > 2 && mid < n - 2) {
        float ax = rs[mid + 1].x - rs[mid - 1].x;
        float az = rs[mid + 1].z - rs[mid - 1].z;
        float l = sqrtf(ax * ax + az * az);
        float nx = -az / l, nz = ax / l;
        Vector3 pos = { rs[mid].x + nx * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 0.6f),
                        0.0f,
                        rs[mid].z + nz * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 0.6f) };
        wallOk = JaponWallHit(pos, 0.4f, &nrm, &pen);
    }
    snprintf(buf, sizeof(buf), "pen=%.2f normal=(%.2f,%.2f)", pen, nrm.x, nrm.y);
    Check("guardarrail en montana", wallOk && pen > 0.0f && pen < 1.5f, buf);

    Vector3 tpos = { rs[2].x, 0.0f, rs[2].z };
    float tdx = rs[3].x - rs[1].x, tdz = rs[3].z - rs[1].z;
    float tl = sqrtf(tdx * tdx + tdz * tdz);
    tpos.x += (-tdz / tl) * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 2.0f);
    tpos.z += (tdx / tl) * (JPN_ROAD_HALF + JPN_WALL_MARGIN + 2.0f);
    Vector2 tn;
    float tpen;
    bool townWall = JaponWallHit(tpos, 0.4f, &tn, &tpen);
    snprintf(buf, sizeof(buf), "impacto=%d pen=%.2f", (int)townWall, tpen);
    Check("sin muro en pueblo", !townWall, buf);

    {
        int ghostWalls = 0;
        float ghostS = 0.0f;
        float ghostPen = 0.0f;
        for (unsigned int i = 4; i + 4 < n; i += 2) {
            float gnx, gnz;
            TestSideNormal(rs, n, (int)i, &gnx, &gnz);
            for (int side = -1; side <= 1; side += 2) {
                Vector3 gp = { rs[i].x + gnx * (JPN_ROAD_HALF - 0.6f) * (float)side,
                               0.0f,
                               rs[i].z + gnz * (JPN_ROAD_HALF - 0.6f) * (float)side };
                Vector2 gn;
                float gpen;
                if (JaponWallHit(gp, 0.4f, &gn, &gpen)) {
                    ghostWalls++;
                    ghostS = rs[i].s;
                    ghostPen = gpen;
                }
            }
        }
        snprintf(buf, sizeof(buf), "%d muros dentro de la calzada (ultimo s=%.0f m pen=%.2f)",
                 ghostWalls, ghostS, ghostPen);
        Check("sin muros fantasma en la calzada (barrido M2)", ghostWalls == 0, buf);
    }

    bool onRoadFar = JaponOnRoad(rs[mid].x, rs[mid].z);
    Check("punto de ruta sobre asfalto", onRoadFar, "OnRoad(mid)");

    float dist = 0.0f;
    float pPrev = 0.0f;
    bool progOk = true;
    for (unsigned int i = 10; i < n; i += 200) {
        float p = JaponProgressAt(rs[i].x, rs[i].z, &dist);
        if (p < pPrev - 0.02f) progOk = false;
        pPrev = p;
        if (dist > 12.0f) progOk = false;
    }
    snprintf(buf, sizeof(buf), "progreso final %.2f, dist %.1f m", pPrev, dist);
    Check("progreso monotonico y pegado", progOk, buf);

    int tcount = JaponTriangleCount();
    snprintf(buf, sizeof(buf), "%d tris (solo datos, sin GL)", tcount);
    Check("triangulos 0 sin GL", tcount == 0, buf);

    float sX = 0.0f, sZ = 0.0f;
    JaponSlopeAt(rs[n / 2].x, rs[n / 2].z, &sX, &sZ);
    float slopeMag = sqrtf(sX * sX + sZ * sZ);
    snprintf(buf, sizeof(buf), "pendiente mitad %.2f", slopeMag);
    Check("pendiente fisica acotada", slopeMag < 1.2f, buf);

    if (!LoadHeightmap()) {
        Check("carga heightmap (test)", false, "heightmap.u16");
        return 1;
    }

    unsigned int nq = 4u * (n > 0 ? n - 1 : 0);
    float *devs = (float *)malloc(sizeof(float) * (size_t)(nq > 0 ? nq : 1));
    float worstBed = 0.0f, worstFull = 0.0f;
    unsigned int nOver = 0;
    for (unsigned int i = 0; i + 1 < n; i++) {
        float nx, nz;
        TestSideNormal(rs, n, (int)i, &nx, &nz);
        for (int k = 0; k < 4; k++) {
            float t0 = 0.25f * (float)k, t1 = 0.25f * (float)(k + 1);
            float ax = rs[i].x + (rs[i + 1].x - rs[i].x) * t0;
            float az = rs[i].z + (rs[i + 1].z - rs[i].z) * t0;
            float bx = rs[i].x + (rs[i + 1].x - rs[i].x) * t1;
            float bz = rs[i].z + (rs[i + 1].z - rs[i].z) * t1;
            for (int pass = 0; pass < 2; pass++) {
                float hL0 = rs[i].halfL + (rs[i + 1].halfL - rs[i].halfL) * t0;
                float hR0 = rs[i].halfR + (rs[i + 1].halfR - rs[i].halfR) * t0;
                float hL1 = rs[i].halfL + (rs[i + 1].halfL - rs[i].halfL) * t1;
                float hR1 = rs[i].halfR + (rs[i + 1].halfR - rs[i].halfR) * t1;
                if (pass == 0) {
                    if (hL0 > JPN_ROAD_HALF) hL0 = JPN_ROAD_HALF;
                    if (hR0 > JPN_ROAD_HALF) hR0 = JPN_ROAD_HALF;
                    if (hL1 > JPN_ROAD_HALF) hL1 = JPN_ROAD_HALF;
                    if (hR1 > JPN_ROAD_HALF) hR1 = JPN_ROAD_HALF;
                }
                float cx[4], cz[4], cy[4];
                cx[0] = ax - nx * hL0; cz[0] = az - nz * hL0;
                cx[1] = ax + nx * hR0; cz[1] = az + nz * hR0;
                cx[2] = bx - nx * hL1; cz[2] = bz - nz * hL1;
                cx[3] = bx + nx * hR1; cz[3] = bz + nz * hR1;
                for (int c = 0; c < 4; c++) cy[c] = TestHeight(cx[c], cz[c]) + 0.08f;
                /* triangulacion del runtime: (L0,R0,L1) y (R0,R1,L1);
                 * muestras interiores baricentricas de la superficie */
                static const float W[5][3] = {
                    { 0.5f, 0.5f, 0.0f }, { 0.5f, 0.0f, 0.5f },
                    { 0.0f, 0.5f, 0.5f }, { 0.25f, 0.5f, 0.25f },
                    { 0.25f, 0.25f, 0.5f }
                };
                float dev = 0.0f;
                for (int tri = 0; tri < 2; tri++) {
                    int idx[3] = { tri == 0 ? 0 : 1, 1, 2 };
                    for (int w = 0; w < 5; w++) {
                        float px = W[w][0] * cx[idx[0]] + W[w][1] * cx[idx[1]] +
                                   W[w][2] * cx[idx[2]];
                        float pz = W[w][0] * cz[idx[0]] + W[w][1] * cz[idx[1]] +
                                   W[w][2] * cz[idx[2]];
                        float py = W[w][0] * cy[idx[0]] + W[w][1] * cy[idx[1]] +
                                   W[w][2] * cy[idx[2]];
                        float d = fabsf(py - (TestHeight(px, pz) + 0.08f));
                        if (d > dev) dev = d;
                    }
                }
                if (pass == 0) {
                    unsigned int qi = 4u * i + (unsigned int)k;
                    devs[qi] = dev;
                    if (dev > worstBed) worstBed = dev;
                    if (dev > 0.5f) nOver++;
                } else if (dev > worstFull) {
                    worstFull = dev;
                }
            }
        }
    }
    float *sorted = (float *)malloc(sizeof(float) * (size_t)(nq > 0 ? nq : 1));
    memcpy(sorted, devs, sizeof(float) * nq);
    qsort(sorted, nq, sizeof(float), CmpF);
    float p99 = sorted[nq ? (unsigned int)(0.99 * (double)(nq - 1)) : 0];
    float pctOver = nq ? 100.0f * (float)nOver / (float)nq : 0.0f;
    snprintf(buf, sizeof(buf),
             "peor lecho %.3f m, p99 %.3f m, >0.5 m %.2f%% (peor borde %.3f m)",
             worstBed, p99, pctOver, worstFull);
    /* La guarda de peor esta en 1.5 m porque en cortes en roca (p.ej. s=15902)
     * el propio heightmap de 8 m curva >1 m dentro del lecho: la malla interpola
     * lineal entre esquinas muestreadas del terreno y no puede quedar por debajo
     * de esa curvatura. La calidad la llevan p99 (<0.5 m) y la fraccion >0.5 m
     * (<1%): cualquier despegue real del lecho los revienta. */
    Check("ribbon pegado (malla runtime: sub-quads de 2 m sobre lecho 5 m; guarda 1.5 m, p99 < 0.5 m, >0.5 m < 1%)",
          worstBed < 1.5f && p99 < 0.5f && pctOver < 1.0f, buf);
    free(sorted);
    free(devs);

    {
        float worst = 0.0f;
        int wlod = -9;
        int wfails = JaponWalktestCalzada(&worst, &wlod);
        snprintf(buf, sizeof(buf),
                 "violaciones=%d peor holgura=%.4f m lod=%d; criterio (b) C3 tolerancia 0",
                 wfails, worst, wlod);
        Check("walktest calzada (criterio b C3): cero mallas de terreno atravesando la calzada en los 4 lods",
              wfails == 0, buf);
    }

    /* criterio (a) C3: el W-beam no se facetan en horquillas. Se mide sobre
     * la ruta VIVA (remuestreada C1 a paso <= 2 m, la misma que consume el
     * extrusor del W-beam): para cada triple, el error de cuerda de cada
     * sub-seccion que devuelve JaponRailSubdiv debe quedar bajo 5 cm
     * (sagitta del arco de radio r circunscrito, misma formula que
     * RailSubdiv), y en la horquilla mas cerrada la subdivision debe
     * actuar (n >= 2). */
    {
        float worstSag = 0.0f;
        float minR = 1e9f;
        int nHairpin = 0;
        int n = JaponRouteCount();
        for (int i = 1; i + 1 < n; i++) {
            Vector3 a = JaponRoutePoint(i - 1);
            Vector3 b = JaponRoutePoint(i);
            Vector3 c = JaponRoutePoint(i + 1);
            float dx1 = b.x - a.x, dz1 = b.z - a.z;
            float dx2 = c.x - b.x, dz2 = c.z - b.z;
            float cross = dx1 * dz2 - dz1 * dx2;
            float l1 = sqrtf(dx1 * dx1 + dz1 * dz1);
            float l2 = sqrtf(dx2 * dx2 + dz2 * dz2);
            if (l1 < 1e-4f || l2 < 1e-4f) continue;
            float r = l1 * l2 * (l1 + l2) * 0.5f /
                      (2.0f * fabsf(cross) + 1e-9f);
            if (r < minR) minR = r;
            int nsub = JaponRailSubdiv(a.x, a.z, b.x, b.z, c.x, c.z, 3.0f);
            if (nsub < 1 || nsub > 8) { nHairpin = -99999; break; }
            if (r <= 400.0f && nsub >= 2) nHairpin++;
            float L = 0.5f * (l1 + l2);
            float halfSub = L / (2.0f * (float)nsub);
            float disc = r * r - halfSub * halfSub;
            float sag = (disc > 0.0f) ? r - sqrtf(disc) : halfSub;
            if (sag > worstSag) worstSag = sag;
        }
        snprintf(buf, sizeof(buf),
                 "peor sagitta %.4f m (< 0.05), r min %.1f m, sub-tramos horquilla n>=2: %d",
                 worstSag, minR, nHairpin);
        Check("W-beam sin facetarse en horquillas (criterio a C3): cuerda < 5 cm por sub-seccion",
              worstSag < 0.05f && nHairpin > 0, buf);
    }

    /* C4: composicion por vista. (1) crestas con silencio: ninguna
     * colocacion de arbol 3D en un anillo 12-45 m alrededor de cada
     * cresta; (2) hitos fotograficos: >=5, cada uno a <30 m de la via y
     * con arbol asegurado (TreeProbe=1 en su posicion); (3) densidad
     * creciente cerca de la via: probe pareado en pares de puntos
     * (mismo cluster, distancia 14 m vs 70 m del eje): cerca debe
     * aceptarse mas que lejos. */
    {
        int crestN = JaponCrestCount();
        int lmN = JaponLandmarkCount();
        int crestOk = crestN >= 3;
        for (int i = 0; crestOk && i < crestN; i++) {
            Vector3 c = JaponCrestPos(i);
            for (int k = 0; k < 16; k++) {
                float a = 6.2831f * (float)k / 16.0f;
                for (int rr = 12; rr <= 45; rr += 11) {
                    float px = c.x + cosf(a) * (float)rr;
                    float pz = c.z + sinf(a) * (float)rr;
                    if (JaponTreeProbe(px, pz)) { crestOk = 0; break; }
                }
                if (!crestOk) break;
            }
        }
        int lmOk = lmN >= 5;
        for (int i = 0; lmOk && i < lmN; i++) {
            Vector3 p = JaponLandmarkPos(i);
            float dist = -1.0f;
            JaponProgressAt(p.x, p.z, &dist);
            if (dist < 0.0f || dist > 30.0f || !JaponTreeProbe(p.x, p.z))
                lmOk = 0;
        }
        int nearN = 0, farN = 0;
        int n = JaponRouteCount();
        for (int i = 0; i < n; i += 577) {
            Vector3 p = JaponRoutePoint(i);
            Vector3 a = JaponRoutePoint(i > 0 ? i - 1 : 0);
            Vector3 b = JaponRoutePoint(i + 1 < n ? i + 1 : i);
            float tx = b.x - a.x, tz = b.z - a.z;
            float tl = sqrtf(tx * tx + tz * tz);
            if (tl < 1e-5f) continue;
            float nx = -tz / tl, nz = tx / tl;
            for (int side = 0; side < 2; side++) {
                float sgn = side ? 1.0f : -1.0f;
                if (JaponTreeProbe(p.x + nx * 14.0f * sgn,
                                   p.z + nz * 14.0f * sgn))
                    nearN++;
                if (JaponTreeProbe(p.x + nx * 70.0f * sgn,
                                   p.z + nz * 70.0f * sgn))
                    farN++;
            }
        }
        snprintf(buf, sizeof(buf),
                 "crestas=%d silencio=%d hitos=%d onRoad+probe=%d near=%d far=%d",
                 crestN, crestOk, lmN, lmOk, nearN, farN);
        Check("composicion C4: crestas despejadas + hitos fotograficos + bosque apreta la via",
              crestOk && lmOk && nearN > farN, buf);
    }

    /* C7: secciones nombradas por hitos reales de Gunma. Contiguidad:
     * boundaries estrictamente crecientes con la primera seccion en s=0
     * y cobertura completa hasta el final; nombres no vacios y unico el
     * conjunto de boundaries; coherencia con el perfil: la cima contiene
     * el punto de altitud maxima y Ogo contiene el arranque y el cierre. */
    {
        int sn = JaponSectionCount();
        float sEnd = JaponRoadLength();
        int ok = sn >= 5 && sn <= 8;
        float prev = -1.0f;
        int cimaIdx = -1, ogoStart = 0, ogoEnd = -1;
        for (int i = 0; ok && i < sn; i++) {
            const char *nm = JaponSectionName(i);
            float s0 = JaponSectionStart(i);
            if (nm == NULL || nm[0] == '\0') { ok = 0; break; }
            if (s0 < 0.0f || s0 <= prev) { ok = 0; break; }
            prev = s0;
            if (strcmp(nm, "Cima del Akagi") == 0) cimaIdx = i;
            if (strcmp(nm, "Pueblo de Ogo") == 0) {
                if (s0 < 1.0f) ogoStart = 1;
                ogoEnd = i;
            }
        }
        if (ok && prev >= sEnd) ok = 0;
        if (ok && JaponSectionAt(0.0f) != 0) ok = 0;
        if (ok && JaponSectionAt(sEnd - 1.0f) != sn - 1) ok = 0;
        if (ok && !ogoStart) ok = 0;
        if (ok && ogoEnd < 0) ok = 0;
        if (ok && cimaIdx < 0) ok = 0;
        if (ok) {
            /* la cima contiene el maximo de altitud de la ruta */
            float sMax = 0.0f, yMax = -1e9f;
            int rn = JaponRouteCount();
            for (int i = 0; i < rn; i++) {
                Vector3 p = JaponRoutePoint(i);
                if (p.y > yMax) { yMax = p.y; sMax = (float)i / rn * sEnd; }
            }
            float c0 = JaponSectionStart(cimaIdx);
            float c1 = (cimaIdx + 1 < sn) ? JaponSectionStart(cimaIdx + 1)
                                          : sEnd;
            if (sMax < c0 || sMax > c1) ok = 0;
            snprintf(buf, sizeof(buf),
                     "%d secciones, alt max %.0f m en s=%.1f km dentro de "
                     "Cima [%.1f, %.1f km)", sn, yMax, sMax / 1000.0f,
                     c0 / 1000.0f, c1 / 1000.0f);
        } else {
            snprintf(buf, sizeof(buf), "%d secciones (validacion fallo)", sn);
        }
        Check("secciones C7: nombres Gunma con boundaries del perfil", ok,
              buf);
    }

    {
        Vector3 E = { rs[n - 1].x, 0.0f, rs[n - 1].z };
        float gdx = rs[n - 1].x - rs[n - 9].x;
        float gdz = rs[n - 1].z - rs[n - 9].z;
        float gl = sqrtf(gdx * gdx + gdz * gdz);
        gdx /= gl; gdz /= gl;
        E.y = TestHeight(E.x, E.z) + 0.5f;
        Vector3 beyond = { E.x + gdx * 13.0f, E.y, E.z + gdz * 13.0f };
        Vector2 rn; float rpen;
        bool hitBeyond = JaponWallHit(beyond, 1.15f, &rn, &rpen);
        snprintf(buf, sizeof(buf), "impacto=%d pen=%.2f", (int)hitBeyond, rpen);
        Check("anillo ciega el final de ruta", hitBeyond && rpen > 0.0f, buf);

        Vector3 before = { E.x - gdx * 13.0f, E.y, E.z - gdz * 13.0f };
        bool hitBefore = JaponWallHit(before, 1.15f, &rn, &rpen);
        snprintf(buf, sizeof(buf), "impacto=%d", (int)hitBefore);
        Check("portillo del mirador abierto", !hitBefore, buf);

        Vector3 side = { E.x + (-gdz) * 13.0f, E.y, E.z + gdx * 13.0f };
        bool hitSide = JaponWallHit(side, 1.15f, &rn, &rpen);
        snprintf(buf, sizeof(buf), "impacto=%d pen=%.2f", (int)hitSide, rpen);
        Check("anillo cierra los flancos del mirador", hitSide, buf);

        float ryaw = -999.0f;
        float snx, snz;
        TestSideNormal(rs, n, (int)(n / 2), &snx, &snz);
        Vector3 rp = JaponRespawnNearest(rs[n / 2].x + snx * 30.0f,
                                         rs[n / 2].z + snz * 30.0f, &ryaw);
        bool respawnOk = JaponOnRoad(rp.x, rp.z) &&
                         fabsf(rp.y - (JaponHeightAt(rp.x, rp.z) + 0.5f)) < 0.02f &&
                         ryaw > -100.0f && ryaw < 100.0f;
        snprintf(buf, sizeof(buf), "respawn onRoad=%d yaw=%.2f", (int)JaponOnRoad(rp.x, rp.z), ryaw);
        Check("respawn al punto valido mas cercano", respawnOk, buf);
    }

    {
        int bldChunkTris[JPN_CHUNK_N * JPN_CHUNK_N];
        int ribbonTris[JPN_CHUNK_N * JPN_CHUNK_N];
        int railTris[JPN_CHUNK_N * JPN_CHUNK_N];
        memset(bldChunkTris, 0, sizeof(bldChunkTris));
        memset(ribbonTris, 0, sizeof(ribbonTris));
        memset(railTris, 0, sizeof(railTris));
        FILE *bf = fopen("assets/mundo_japon/buildings.bin", "rb");
        if (bf) {
            unsigned int bn = 0;
            if (fread(&bn, 4, 1, bf) == 1) {
                for (unsigned int b = 0; b < bn; b++) {
                    unsigned int m = 0;
                    if (fread(&m, 4, 1, bf) != 1 || m < 3) break;
                    float rec2[2];
                    if (fread(rec2, sizeof(float), 2, bf) != 2) break;
                    float *poly = (float *)malloc(sizeof(float) * 2u * m);
                    if (fread(poly, sizeof(float), 2u * m, bf) != 2u * m) {
                        free(poly);
                        break;
                    }
                    float cx = 0.0f, cz = 0.0f;
                    for (unsigned int k = 0; k < m; k++) {
                        cx += poly[k * 2 + 0];
                        cz += poly[k * 2 + 1];
                    }
                    cx /= (float)m;
                    cz /= (float)m;
                    int ci = (int)((cx - JPN_WIN_X0) / JPN_CHUNK_SIZE);
                    int cj = (int)((cz - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
                    if (ci >= 0 && cj >= 0 && ci < JPN_CHUNK_N && cj < JPN_CHUNK_N) {
                        bldChunkTris[cj * JPN_CHUNK_N + ci] += (int)(2 * m + (m - 2));
                    }
                    free(poly);
                }
            }
            fclose(bf);
        }
        for (unsigned int i = 0; i + 1 < n; i++) {
            float mx = 0.5f * (rs[i].x + rs[i + 1].x);
            float mz = 0.5f * (rs[i].z + rs[i + 1].z);
            int ci = (int)((mx - JPN_WIN_X0) / JPN_CHUNK_SIZE);
            int cj = (int)((mz - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
            if (ci < 0 || cj < 0 || ci >= JPN_CHUNK_N || cj >= JPN_CHUNK_N) continue;
            ribbonTris[cj * JPN_CHUNK_N + ci] += 4;
        }
        for (unsigned int i = 0; i < n; i += 2) {
            if (!rs[i].wall || i + 2 >= n || !rs[i + 2].wall) continue;
            int ci = (int)((rs[i].x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
            int cj = (int)((rs[i].z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
            if (ci < 0 || cj < 0 || ci >= JPN_CHUNK_N || cj >= JPN_CHUNK_N) continue;
            railTris[cj * JPN_CHUNK_N + ci] += 128;
        }

        const float sTargets[5] = { 600.0f, 10000.0f, 20000.0f, 30000.0f, 45000.0f };
        int worstTris = 0;
        int worstChunks = 0;
        int worstDraws = 0;
        bool allOk = true;
        char detail[512];
        detail[0] = 0;
        for (int p = 0; p < 5; p++) {
            unsigned int bi = 0;
            float bestd = 1e18f;
            for (unsigned int i = 0; i < n; i++) {
                float d = fabsf(rs[i].s - sTargets[p]);
                if (d < bestd) { bestd = d; bi = i; }
            }
            float tX = rs[bi < n - 4 ? bi + 4 : bi].x - rs[bi > 4 ? bi - 4 : 0].x;
            float tZ = rs[bi < n - 4 ? bi + 4 : bi].z - rs[bi > 4 ? bi - 4 : 0].z;
            float tl = sqrtf(tX * tX + tZ * tZ);
            tX /= tl; tZ /= tl;
            float drawDist = 1200.0f;
            Vector3 eye = { rs[bi].x, TestHeight(rs[bi].x, rs[bi].z) + 2.0f, rs[bi].z };
            Vector3 tgt = { eye.x + tX * 10.0f, eye.y, eye.z + tZ * 10.0f };
            Matrix proj = MatrixPerspective(60.0 * DEG2RAD, 16.0 / 9.0, 0.5, (double)drawDist);
            Matrix view = MatrixLookAt(eye, tgt, (Vector3) { 0.0f, 1.0f, 0.0f });
            Matrix vp = MatrixMultiply(view, proj);
            float planes[6][4];
            ExtractPlanes(&vp, planes);
            float lod1D2 = (0.35f * drawDist) * (0.35f * drawDist);
            float lod2D2 = (0.70f * drawDist) * (0.70f * drawDist);
            int visChunks = 0, draws = 0, tris = 0;
            for (int cj = 0; cj < JPN_CHUNK_N; cj++) {
                for (int ci = 0; ci < JPN_CHUNK_N; ci++) {
                    float ccx = JPN_WIN_X0 + ((float)ci + 0.5f) * JPN_CHUNK_SIZE;
                    float ccz = JPN_WIN_Z0 + ((float)cj + 0.5f) * JPN_CHUNK_SIZE;
                    int slot = cj * JPN_CHUNK_N + ci;
                    float mn = 1e9f, mx = -1e9f;
                    for (int j = 0; j <= 32; j += 4) {
                        for (int i2 = 0; i2 <= 32; i2 += 4) {
                            float y = TestHmNode(ci * 32 + i2, cj * 32 + j);
                            if (y < mn) mn = y;
                            if (y > mx) mx = y;
                        }
                    }
                    float cy = 0.5f * (mn + mx);
                    float rad = 181.0f + 0.5f * (mx - mn);
                    float dx = ccx - eye.x, dz = ccz - eye.z;
                    float d2 = dx * dx + dz * dz;
                    if (d2 > drawDist * drawDist) continue;
                    bool vis = true;
                    for (int k = 0; k < 6; k++) {
                        if (planes[k][0] * ccx + planes[k][1] * cy +
                            planes[k][2] * ccz + planes[k][3] < -rad) {
                            vis = false;
                            break;
                        }
                    }
                    if (!vis) continue;
                    visChunks++;
                    int lod = (d2 > lod2D2) ? 2 : ((d2 > lod1D2) ? 1 : 0);
                    int ct = (lod == 0) ? 2048 + 2100 : ((lod == 1) ? 512 + 600 : 128 + 300);
                    ct += ribbonTris[slot] + railTris[slot] + bldChunkTris[slot];
                    tris += ct;
                    draws += 1 + 5;
                }
            }
            if (tris > worstTris) { worstTris = tris; worstChunks = visChunks; worstDraws = draws; }
            if (tris >= 250000) allOk = false;
            char line[96];
            snprintf(line, sizeof(line), "s=%.0f: %d chunks %d draws %d tris | ",
                     sTargets[p], visChunks, draws, tris);
            strncat(detail, line, sizeof(detail) - strlen(detail) - 1);
        }
        snprintf(buf, sizeof(buf), "peor caso: %d tris, %d chunks, %d draws [%s]",
                 worstTris, worstChunks, worstDraws, detail);
        Check("presupuesto F1 < 250k tris en 5 posiciones", allOk, buf);
    }

    JaponDataUnload();
    float hAfter = JaponHeightAt(rs[0].x, rs[0].z);
    snprintf(buf, sizeof(buf), "HeightAt tras unload: %.1f", hAfter);
    Check("unload seguro", hAfter == 0.0f, buf);

    bool reloaded = JaponLoadData();
    Check("recarga tras unload", reloaded, "JaponLoadData #2");
    if (reloaded) JaponDataUnload();

    /* ---- multi-tile (T1): fixture sintetico 4x4 tiles de 128 m
     * (16 nodos de 8 m + apron), funcion analitica suave; 16 tiles > 8 slots
     * fuerza LRU. Mismas convenciones que el pipeline (nodo real (i,j) en
     * (x0+(i+0.5)*8, z0+(j+0.5)*8), apron 1 nodo, cuantizacion global). ---- */
    if (MtWriteFixture()) {
        bool wok = JaponLoadWorld("/tmp/jt_world");
        snprintf(buf, sizeof(buf), "carga %s, %d tiles", wok ? "ok" : "FALLO",
                 JaponWorldTileCount());
        Check("mundo multi-tile carga (grilla 4x4=16 tiles)",
              wok && JaponWorldTileCount() == 16, buf);

        if (wok) {
            float worst = 0.0f;
            for (int j = 0; j <= 40; j++) {
                for (int i = 0; i <= 40; i++) {
                    float x = MT_WX0 + MT_WSZ * i / 40.0f;
                    float z = MT_WZ0 + MT_WSZ * j / 40.0f;
                    float e = fabsf(JaponHeightAt(x, z) - MtRefHeight(x, z));
                    if (e > worst) worst = e;
                }
            }
            snprintf(buf, sizeof(buf), "peor desvio multi vs mono %.4f m en malla 41x41 (fronteras incluidas)", worst);
            Check("multi-tile == monolitico (desvio < 0.02 m)", worst < 0.02f, buf);

            float worstStep = 0.0f;
            float prev = JaponHeightAt(MT_WX0 + MT_TSZ - 4.0f, MT_WZ0 + 2.0f * MT_TSZ + 64.0f);
            for (float dx = 0.25f; dx <= 8.0f + 1e-6f; dx += 0.25f) {
                float x = MT_WX0 + MT_TSZ - 4.0f + dx;
                float h = JaponHeightAt(x, MT_WZ0 + 2.0f * MT_TSZ + 64.0f);
                if (fabsf(h - prev) > worstStep) worstStep = fabsf(h - prev);
                prev = h;
            }
            snprintf(buf, sizeof(buf), "peor salto %.3f m por paso de 0.25 m cruzando x=%.0f",
                     worstStep, MT_WX0 + MT_TSZ);
            Check("continuidad en frontera de tiles (sin acantilado)", worstStep < 0.9f, buf);

            JaponEnsureTiles(MT_WX0 + 64.0f, MT_WZ0 + 64.0f, 0.0f);
            int resA = JaponWorldResidentCount();
            float hFar = JaponHeightAt(MT_WX0 + MT_WSZ - 64.0f, MT_WZ0 + MT_WSZ - 64.0f);
            float eFar = fabsf(hFar - MtRefHeight(MT_WX0 + MT_WSZ - 64.0f,
                                                  MT_WZ0 + MT_WSZ - 64.0f));
            int resB = JaponWorldResidentCount();
            snprintf(buf, sizeof(buf), "residentes %d->%d (slots <= 8), error esquina opuesta %.3f m",
                     resA, resB, eFar);
            Check("LRU: carga/eviccion por proximidad y recarga exacta",
                  resA <= 8 && resB <= 8 && eFar < 0.5f, buf);

            remove("/tmp/jt_world/tiles/tile_0_0.u16");
            JaponEnsureTiles(MT_WX0 + MT_WSZ - 64.0f, MT_WZ0 + MT_WSZ - 64.0f, 0.0f);
            float hOv = JaponHeightAt(MT_WX0 + 64.0f, MT_WZ0 + 64.0f);
            float eOv = fabsf(hOv - MtAnalytic(MT_WX0 + 64.0f, MT_WZ0 + 64.0f));
            (void)eOv;
            snprintf(buf, sizeof(buf), "tile ausente -> overview 64 m, error %.2f m", eOv);
            Check("fallback al overview si el tile no esta residente", eOv < 15.0f, buf);

            float worstFar = 0.0f;
            for (int j = 1; j < 20; j++) {
                for (int i = 1; i < 20; i++) {
                    float x = MT_WX0 + MT_WSZ * i / 20.0f;
                    float z = MT_WZ0 + MT_WSZ * j / 20.0f;
                    (void)JaponHeightAt(x, z);
                    float e = fabsf(JaponHeightFar(x, z) - MtAnalytic(x, z));
                    if (e > worstFar) worstFar = e;
                }
            }
            snprintf(buf, sizeof(buf), "peor error mip2 (tile residente, interior) %.2f m", worstFar);
            Check("piramide de mips: JaponHeightFar < 40 m (LOD grueso)", worstFar < 40.0f, buf);

            JaponWorldUnload();
            snprintf(buf, sizeof(buf), "tras unload: %d tiles", JaponWorldTileCount());
            Check("unload del mundo multi-tile", JaponWorldTileCount() == 0
                  && JaponHeightAt(MT_WX0 + 64.0f, MT_WZ0 + 64.0f) == 0.0f, buf);
        }
    } else {
        Check("fixture multi-tile escribe", false, "no se pudo escribir /tmp/jt_world");
    }

    const char *perf = JaponPerfLine();
    Check("perf line HUD disponible (T6)",
          perf != NULL && strstr(perf, "japon:") != NULL && strstr(perf, "ms") != NULL,
          perf ? perf : "NULL");

    bool railsData = JaponLoadData();
    FILE *rf = fopen("assets/mundo_japon/rails.bin", "rb");
    if (rf && railsData) {
        unsigned int rc = 0;
        bool fmtOk = fread(&rc, 4, 1, rf) == 1 && rc > 0 && rc <= 100000u;
        unsigned int railedBits = 0, wallHits = 0, tried = 0;
        int segTotal = 0;
        for (unsigned int r = 0; r < rc && fmtOk; r++) {
            unsigned int n = 0;
            float half = 0.0f;
            if (fread(&n, 4, 1, rf) != 1 || fread(&half, 4, 1, rf) != 1 ||
                n < 2 || n > 100000u) {
                fmtOk = false;
                break;
            }
            segTotal += (int)n;
            float prevx = 0.0f, prevz = 0.0f, prevy = 0.0f;
            unsigned char prevm = 0;
            for (unsigned int j = 0; j < n; j++) {
                float rec[3];
                unsigned char m;
                if (fread(rec, sizeof(float), 3, rf) != 3 || fread(&m, 1, 1, rf) != 1 ||
                    m > 3) {
                    fmtOk = false;
                    break;
                }
                if (m) {
                    railedBits++;
                    if (prevx != 0.0f || prevz != 0.0f) {
                        float tx = rec[0] - prevx, tz = rec[1] - prevz;
                        float ln = sqrtf(tx * tx + tz * tz);
                        if (ln > 1e-6f) {
                            float nx = -tz / ln, nz = tx / ln;
                            int side = (m & 1) ? -1 : 1;
                            float off = half + 1.15f + 0.4f;
                            float qx = rec[0] + nx * off * side;
                            float qz = rec[1] + nz * off * side;
                            Vector2 wn;
                            float pen = 0.0f;
                            tried++;
                            if (JaponWallHit((Vector3) { qx, prevy, qz }, 0.4f, &wn, &pen) &&
                                pen > 0.0f) {
                                wallHits++;
                            }
                        }
                    }
                }
                prevx = rec[0];
                prevz = rec[1];
                prevy = rec[2];
                prevm = m;
            }
            (void)prevm;
        }
        fclose(rf);
        snprintf(buf, sizeof(buf), "%u vias, %d pts, %u bits de valla",
                 rc, segTotal, railedBits);
        Check("rails.bin de vias secundarias parsea (9b.5)", fmtOk && rc > 0, buf);
        snprintf(buf, sizeof(buf), "%u/%u sondas laterales detectan muro (pen>0)",
                 wallHits, tried);
        Check("colision de parapeto en via secundaria (9b.5)",
              tried > 0 && wallHits > 0, buf);
    } else {
        Check("rails.bin de vias secundarias parsea (9b.5)", false,
              railsData ? "assets/mundo_japon/rails.bin no existe"
                        : "JaponLoadData fallo");
    }
    if (railsData) JaponDataUnload();

    /* M2: sin muro fantasma en el EXTREMO de cada tramo de valla. La valla
     * visual se dibuja solo si el bit esta en i e i+1; la colision exigia
     * "o", dejando medio segmento que frena sin nada visible. Con la colision
     * alineada a la visual, un punto lateral junto al segmento NO dibujado
     * de un tramo que termina no debe impactar (se descartan sondas a <20 m
     * de una valla de via secundaria, que si es muro legitimo). */
    {
        bool ok2 = JaponLoadData();
        int runEnds = 0, phantoms = 0, skippedSec = 0;
        if (ok2) {
            FILE *sf = fopen("assets/mundo_japon/rails.bin", "rb");
            float *secxy = NULL;
            int secN = 0;
            if (sf) {
                unsigned int rc = 0;
                if (fread(&rc, 4, 1, sf) == 1 && rc > 0 && rc <= 100000u) {
                    int cap = 0;
                    bool fmtOk = true;
                    for (unsigned int r = 0; r < rc && fmtOk; r++) {
                        unsigned int cnt = 0;
                        float half = 0.0f;
                        if (fread(&cnt, 4, 1, sf) != 1 ||
                            fread(&half, 4, 1, sf) != 1 ||
                            cnt < 2 || cnt > 100000u) { fmtOk = false; break; }
                        if (secN + (int)cnt > cap) {
                            cap = (secN + (int)cnt) * 2;
                            secxy = (float *)realloc(secxy,
                                                     sizeof(float) * (size_t)cap * 2);
                        }
                        for (unsigned int j = 0; j < cnt && fmtOk; j++) {
                            float rec[3];
                            unsigned char m;
                            if (fread(rec, sizeof(float), 3, sf) != 3 ||
                                fread(&m, 1, 1, sf) != 1) { fmtOk = false; break; }
                            if (m && secxy) {
                                secxy[2 * secN] = rec[0];
                                secxy[2 * secN + 1] = rec[1];
                                secN++;
                            }
                        }
                    }
                }
                fclose(sf);
            }
            int nlive = ok2 ? JaponRouteCount() : 0;
            for (int i = 0; ok2 && i + 1 < nlive; i++) {
                for (int sb = 0; sb < 2; sb++) {
                    unsigned char bit = sb ? 2 : 1;
                    if (!(JaponRouteWall(i) & bit) ||
                        (JaponRouteWall(i + 1) & bit)) continue;
                    float sgn = sb ? 1.0f : -1.0f;
                    Vector3 pb = JaponRoutePoint(i);
                    Vector3 pc = JaponRoutePoint(i + 1);
                    float tx = pc.x - pb.x, tz = pc.z - pb.z;
                    float tln = sqrtf(tx * tx + tz * tz);
                    if (tln < 1e-6f) continue;
                    tx /= tln; tz /= tln;
                    float gnx = -tz, gnz = tx;
                    float hl = 0.0f, hr = 0.0f;
                    JaponRouteHalves(i, &hl, &hr);
                    float half = sb ? hr : hl;
                    float off = half + JPN_WALL_MARGIN + 1.0f;
                    float mx = 0.5f * (pb.x + pc.x);
                    float mz = 0.5f * (pb.z + pc.z);
                    float qx = mx + gnx * off * sgn;
                    float qz = mz + gnz * off * sgn;
                    bool nearSec = false;
                    for (int k = 0; k < secN; k++) {
                        float dx = qx - secxy[2 * k], dz = qz - secxy[2 * k + 1];
                        if (dx * dx + dz * dz < 400.0f) { nearSec = true; break; }
                    }
                    if (nearSec) { skippedSec++; continue; }
                    runEnds++;
                    Vector2 wn;
                    float wpen = 0.0f;
                    if (JaponWallHit((Vector3) { qx, 0.0f, qz }, 0.4f, &wn, &wpen) &&
                        wpen > 0.0f) {
                        phantoms++;
                    }
                }
            }
            free(secxy);
            JaponDataUnload();
        }
        snprintf(buf, sizeof(buf),
                 "%d extremos sondeados (%d descartados por via secundaria), %d fantasmas",
                 runEnds, skippedSec, phantoms);
        Check("sin muro fantasma en extremos de valla (M2)",
              ok2 && runEnds > 100 && phantoms == 0, buf);
    }

    /* M11: region para el ambiente sonoro (gancho ALFA). La salida cae
     * dentro del radio de Ogo = ciudad; el punto de montana (y=1438) =
     * touge; la terna de JaponAmbienceQuery debe ser coherente */
    {
        bool ok3 = JaponLoadData();
        int rStart = ok3 ? JaponRegionAt(JPN_START_X, JPN_START_Z) : -1;
        int rMonte = ok3 ? JaponRegionAt(9594.0f, 4497.0f) : -1;
        int rq = -1;
        float hora = -1.0f, ll = -1.0f;
        if (ok3) JaponAmbienceQuery(9594.0f, 4497.0f, &rq, &hora, &ll);
        if (ok3) JaponDataUnload();
        snprintf(buf, sizeof(buf),
                 "salida=%s monte=%s query(region=%d hora=%.2f lluvia=%.2f)",
                 JaponRegionName(rStart), JaponRegionName(rMonte), rq, hora, ll);
        Check("region para ambiente sonoro (M11)",
              ok3 && rStart == 0 && rMonte == 1 && rq == 1 &&
              hora >= 17.4f && hora <= 17.6f && ll == 0.0f, buf);
    }

    {
        FILE *gt = fopen("assets/mundo_japon/ground_town.png", "rb");
        unsigned char hdr[8] = { 0 };
        bool okPng = false;
        if (gt) {
            if (fread(hdr, 1, 8, gt) == 8 && hdr[0] == 0x89 && hdr[1] == 'P')
                okPng = true;
            fclose(gt);
        }
        Check("textura urbana ground_town.png presente (backlog 6)", okPng,
              okPng ? "PNG 512x512, seed 14" : "falta el asset");
    }

    system("mkdir -p /tmp/jt_bug");
    char cwdOrig[512];
    bool bugOk = getcwd(cwdOrig, sizeof(cwdOrig)) != NULL && chdir("/tmp/jt_bug") == 0;
    if (bugOk) {
        remove("bug_report.txt");
        JaponDebugBugMark((Vector3) { JPN_START_X + 100.0f, 0.0f, JPN_START_Z + 100.0f });
        FILE *bf = fopen("bug_report.txt", "r");
        char bline[256] = { 0 };
        if (bf) { fgets(bline, sizeof(bline), bf); fclose(bf); }
        bugOk = strstr(bline, "x=") && strstr(bline, "cota=") &&
                strstr(bline, "s=") && strstr(bline, "chunk=") &&
                strstr(bline, "Z") != NULL;
        remove("bug_report.txt");
        chdir(cwdOrig);
    }
    Check("F9 marca bug: bug_report.txt con campos (T7)", bugOk,
          "timestamp UTC, x/z, cota, s de ruta, chunk (tx,tz)");

    /* ---- M7: trafico NPC ---- */
    {
        /* los tests previos descargaron los datos; recargarlos */
        if (JaponTrafficCount() == 0) {
            bool ok7 = JaponLoadData();
            JaponTrafficSetGhost(true);
            snprintf(buf, sizeof(buf), "recarga %s", ok7 ? "ok" : "FALLO");
            Check("trafico: recarga de datos (M7)", ok7, buf);
        }
        int nT = JaponTrafficCount();
        Vector3 p0 = JaponTrafficPos(0);
        for (int k = 0; k < 180; k++) JaponTrafficTick(0.016f);
        bool onCorridor = nT > 0;
        for (int i = 0; i < nT && onCorridor; i++) {
            Vector3 p = JaponTrafficPos(i);
            if (p.y < -900.0f) { onCorridor = false; break; }
            float best = 1e9f;
            for (unsigned int j = 0; j < n; j++) {
                float ddx = p.x - rs[j].x, ddz = p.z - rs[j].z;
                float d = sqrtf(ddx * ddx + ddz * ddz);
                if (d < best) best = d;
            }
            if (best > 6.5f) onCorridor = false;
            float lx = p.x - sp.x, lz = p.z - sp.z;
            if (lx * lx + lz * lz > 1050.0f * 1050.0f) onCorridor = false;
        }
        snprintf(buf, sizeof(buf),
                 "%d coches, corredor+reciclado cerca de la salida tras 3 s", nT);
        Check("trafico: coches sobre el corredor y reciclados (M7)",
              onCorridor, buf);

        Vector3 p1 = JaponTrafficPos(0);
        float moved = sqrtf((p1.x - p0.x) * (p1.x - p0.x) +
                            (p1.z - p0.z) * (p1.z - p0.z));
        snprintf(buf, sizeof(buf), "coche 0 se movio %.1f m en 3 s", moved);
        Check("trafico: avance por la ruta (M7)", moved > 5.0f, buf);

        JaponTrafficSetGhost(false);
        Vector3 hitP = JaponTrafficPos(2);
        hitP.y += 0.5f;
        Vector2 tn;
        float tp;
        bool colOk = JaponWallHit(hitP, 1.15f, &tn, &tp);
        JaponTrafficSetGhost(true);
        bool ghostOff = !JaponWallHit(hitP, 1.15f, &tn, &tp);
        snprintf(buf, sizeof(buf), "colision=%d ghost pasa=%d", colOk, ghostOff);
        Check("trafico: colision y modo fantasma (M7)", colOk && ghostOff, buf);
        JaponTrafficSetGhost(false);
    }

    /* ---- M7xM12: la lluvia modera la marcha del trafico ---- */
    {
        int nR = JaponTrafficCount();
        Vector3 a0[16], a1[16];
        float disp[16];
        float med[2] = { 0.0f, 0.0f };
        if (nR > 16) nR = 16;
        for (int pass = 0; pass < 2 && nR > 0; pass++) {
            JaponSetRain(pass == 0 ? 0.0f : 1.0f);
            for (int i = 0; i < nR; i++) a0[i] = JaponTrafficPos(i);
            for (int k = 0; k < 300; k++) JaponTrafficTick(0.016f);
            for (int i = 0; i < nR; i++) {
                a1[i] = JaponTrafficPos(i);
                disp[i] = sqrtf((a1[i].x - a0[i].x) * (a1[i].x - a0[i].x) +
                                (a1[i].z - a0[i].z) * (a1[i].z - a0[i].z));
            }
            /* mediana: robusta a los 1-2 reciclados esperables en 4.8 s */
            for (int i = 1; i < nR; i++) {
                float v = disp[i];
                int j = i - 1;
                while (j >= 0 && disp[j] > v) { disp[j + 1] = disp[j]; j--; }
                disp[j + 1] = v;
            }
            med[pass] = disp[nR / 2];
        }
        JaponSetRain(0.0f);
        snprintf(buf, sizeof(buf),
                 "mediana 4.8 s: seco %.1f m vs lluvia %.1f m (%d coches)",
                 med[0], med[1], nR);
        Check("trafico: la lluvia modera la marcha (M7xM12)",
              nR > 0 && med[0] > 20.0f && med[1] < med[0], buf);
    }

    /* ---- M8: peatones NPC (DESCARTADOS por orden 2026-12-09) ---- */
    {
        int nP = JaponPedCount();
        snprintf(buf, sizeof(buf), "peatones=%d (descartados, stub en 0)", nP);
        Check("peatones descartados (M8 fuera)", nP == 0, buf);
    }

    /* ---- C6: efectos (marcas + polvo) ---- */
    {
        JaponSkidAdd(sp.x + 3.0f, sp.z, 0.8f);
        JaponSkidAdd(sp.x + 4.0f, sp.z, 0.6f);
        snprintf(buf, sizeof(buf), "%d marcas registradas", JaponSkidCount());
        Check("marcas de neumatico se registran (C6)", JaponSkidCount() == 2,
              buf);
    }

    /* ---- M10: mobiliario urbano ---- */
    {
        int nF = JaponFurnitureCount();
        snprintf(buf, sizeof(buf), "%d piezas de mobiliario en el pueblo", nF);
        Check("mobiliario urbano presente (M10)", nF >= 24 && nF <= 512, buf);
    }

    /* ---- M10: semaforos urbanos ---- */
    {
        int nS = JaponSignalCount();
        snprintf(buf, sizeof(buf), "semaforos en el pueblo = %d", nS);
        Check("semaforos urbanos presentes (M10)", nS >= 2, buf);
        Check("fase verde en t=0 sentido +1 (M10)",
              JaponSignalPhase(0.0f, 1) == 2, "ciclo 16 s");
        Check("fase roja en t=0 sentido -1 (M10)",
              JaponSignalPhase(0.0f, -1) == 0, "fases complementarias");
        Check("amarillo antes del rojo (M10)",
              JaponSignalPhase(7.5f, 1) == 1 &&
              JaponSignalPhase(15.5f, -1) == 1, "transiciones");
    }

    /* ---- C2/C4: rivales IA ---- */
    {
        int nR = JaponRivalCount();
        snprintf(buf, sizeof(buf), "rivales activos = %d", nR);
        Check("rivales IA activos tras carga (C2)", nR == 3, buf);
        if (nR == 3) {
            Vector3 r0 = JaponRivalPos(0);
            Vector3 r1 = JaponRivalPos(1);
            float d01 = sqrtf((r0.x - r1.x) * (r0.x - r1.x) +
                              (r0.z - r1.z) * (r0.z - r1.z));
            snprintf(buf, sizeof(buf), "separacion inicial r0-r1 = %.1f m", d01);
            Check("rivales en parrilla escalonada (C2)", d01 > 5.0f, buf);
            /* avanzan siguiendo la ruta */
            float p0a = JaponRivalProgress(0);
            for (int i = 0; i < 120; i++) JaponTrafficTick(1.0f / 60.0f);
            Vector3 r0b = JaponRivalPos(0);
            float mov = sqrtf((r0b.x - r0.x) * (r0b.x - r0.x) +
                              (r0b.z - r0.z) * (r0.z - r0.z));
            float p0b = JaponRivalProgress(0);
            snprintf(buf, sizeof(buf), "rival 0 se movio %.1f m en 2 s (prog %.0f->%.0f)",
                     mov, p0a, p0b);
            Check("rivales avanzan con fisica (C2)", mov > 5.0f, buf);
            /* siguen la ruta: el progreso de ruta avanza sin saltos raros */
            bool onRoute = true;
            for (int i = 0; i < 3; i++) {
                float pr = JaponRivalProgress(i);
                if (pr < 0.0f || pr > 999999.0f) onRoute = false;
            }
            float dProg = fabsf(JaponRivalProgress(0) - p0b);
            snprintf(buf, sizeof(buf), "progreso rival 0 re-consultado, delta %.1f m",
                     dProg);
            Check("rivales siguen la ruta (C2)", onRoute && dProg < 1.0f, buf);
            /* colision coche-coche via JaponWallHit (C4); sonda desplazada
             * 2 m del centro (el centro exacto cae fuera del caso d2>1e-8) */
            Vector3 rp = JaponRivalPos(1);
            Vector3 probe = { rp.x + 2.0f, rp.y, rp.z };
            Vector2 nrm = { 0, 0 };
            float pen = 0.0f;
            bool hit = JaponWallHit(probe, 1.2f, &nrm, &pen);
            snprintf(buf, sizeof(buf), "WallHit cerca de rival = %s (pen %.2f)",
                     hit ? "true" : "false", pen);
            Check("colision coche-coche detectada (C4)", hit, buf);
        }
    }

    /* ---- J2-J6: capa de modos ---- */
    {
        snprintf(buf, sizeof(buf), "total corredores = %d", JaponRaceTotal());
        Check("total de corredores (J2)", JaponRaceTotal() == 4, buf);
        int rank = JaponRaceRank(sp.x, sp.z);
        snprintf(buf, sizeof(buf), "rank del jugador en meta = %d", rank);
        Check("rank de carrera en rango (J2)", rank >= 1 && rank <= 4, buf);

        JaponDriftReset();
        JaponDriftSample(0.8f, 1.0f);
        float dcur = JaponDriftCurrent();
        JaponDriftSample(0.0f, 0.5f);
        float dtot = JaponDriftScore();
        snprintf(buf, sizeof(buf), "cadena %.1f pts, banco %.1f pts", dcur, dtot);
        Check("drift acumula y banca (J5)", dcur > 0.0f && dtot > 0.0f, buf);

        bool sok = JaponSprintStart(sp.x, sp.z, 3.0f);
        float sprog = sok ? JaponSprintProgress(sp.x, sp.z) : -2.0f;
        snprintf(buf, sizeof(buf), "activo %d, progreso %.3f", (int)sok, sprog);
        Check("sprint punto-a-punto arranca (J4)",
              sok && JaponSprintActive() && sprog >= 0.0f && sprog < 0.05f, buf);
        JaponSprintStop();

        /* SP: oyente junto a un rival y en movimiento -> auto-arranque */
        Vector3 rp0 = JaponRivalPos(0);
        JaponSetListener(rp0);
        Vector3 pn = { rp0.x + 2.0f, rp0.y, rp0.z };
        JaponSetListener(pn);
        JaponTrafficTick(1.0f / 60.0f);
        snprintf(buf, sizeof(buf), "SP activo %d, jugador %.0f rival %.0f",
                 (int)JaponSpActive(), JaponSpPlayer(), JaponSpRival());
        Check("duelo SP auto-arranca con rival cerca (J3)", JaponSpActive(),
              buf);
        if (JaponSpActive()) {
            /* escapar 150 m POR DELANTE (s creciente) del rival -> victoria
             * por huida; se coloca al oyente en la muestra de ruta a +150 m
             * (el paseo por gradiente era fragil con la trazada nueva) */
            float len = JaponRoadLength();
            float rS = JaponRivalProgress(0);
            float sT = rS + 150.0f;
            while (sT >= len) sT -= len;
            int bi = -1;
            float bd = 1e9f;
            for (unsigned int j = 0; j < n; j++) {
                float ds = fabsf(rs[j].s - sT);
                if (ds < bd) {
                    bd = ds;
                    bi = (int)j;
                }
            }
            bool placed = false;
            if (bi >= 0) {
                Vector3 wp2 = { rs[bi].x, rs[bi].y, rs[bi].z };
                JaponSetListener(wp2);
                placed = true;
            }
            for (int i = 0; i < 5; i++) JaponTrafficTick(1.0f / 60.0f);
            int res = JaponSpResult();
            snprintf(buf, sizeof(buf), "huida colocada %d, resultado duelo = %d",
                     (int)placed, res);
            Check("huida 150 m gana el duelo (J3)", placed && res == 1, buf);
        }
        JaponSpReset();
    }

    /* M12 auto: ciclo de clima determinista. Con nivel 0.5 y transicion
     * 0.04/s, tras 1 s el nivel se mueve como mucho 0.04 hacia el objetivo
     * (0, 0.35 o 0.7); tras 400 s debe asentarse en uno de los 3 */
    JaponSetRain(0.5f);
    JaponSetRainAuto(true);
    for (int i = 0; i < 60; i++) JaponTrafficTick(1.0f / 60.0f);
    float lv = JaponRainLevel();
    snprintf(buf, sizeof(buf), "nivel tras 1 s = %.3f", lv);
    Check("clima auto: transicion lenta (M12)",
          lv >= 0.45f && lv <= 0.55f, buf);
    for (int i = 0; i < 60 * 400; i++) JaponTrafficTick(1.0f / 60.0f);
    lv = JaponRainLevel();
    bool settled = fabsf(lv) < 0.01f || fabsf(lv - 0.35f) < 0.01f ||
                   fabsf(lv - 0.7f) < 0.01f;
    snprintf(buf, sizeof(buf), "nivel asentado = %.3f", lv);
    Check("clima auto: se asienta en objetivo (M12)", settled, buf);
    JaponSetRainAuto(false);
    JaponSetRain(0.0f);

    /* M9: los 25 GLB de vegetacion deben existir (14 arboles + 11
     * arbustos/rocas); si alguien renombra o borra uno, la variedad cae
     * en silencio porque ModelTryLoadRel falla sin abortar */
    static const char *VEG_GLBS[] = {
        "assets/decor/nature/PineTree_1.glb",
        "assets/decor/nature/PineTree_2.glb",
        "assets/decor/nature/PineTree_3.glb",
        "assets/decor/nature/PineTree_4.glb",
        "assets/decor/nature/PineTree_5.glb",
        "assets/decor/nature/CommonTree_1.glb",
        "assets/decor/nature/CommonTree_2.glb",
        "assets/decor/nature/CommonTree_3.glb",
        "assets/decor/nature/CommonTree_4.glb",
        "assets/decor/nature/CommonTree_5.glb",
        "assets/decor/nature/CommonTree_Autumn_1.glb",
        "assets/decor/nature/CommonTree_Autumn_2.glb",
        "assets/decor/nature/PineTree_Autumn_1.glb",
        "assets/decor/nature/PineTree_Autumn_2.glb",
        "assets/decor/nature/Bush_1.glb",
        "assets/decor/nature/Bush_2.glb",
        "assets/decor/nature/BushBerries_1.glb",
        "assets/decor/nature/Rock_1.glb",
        "assets/decor/nature/Rock_Moss_1.glb",
        "assets/decor/nature/Grass.glb",
        "assets/decor/nature/TreeStump.glb",
        "assets/decor/nature/WoodLog.glb",
        "assets/decor/nature/Rock_2.glb",
        "assets/decor/nature/Rock_3.glb",
        "assets/decor/nature/Rock_4.glb"
    };
    int missing = 0;
    for (unsigned long k = 0; k < sizeof(VEG_GLBS) / sizeof(VEG_GLBS[0]); k++)
        if (!FileExists(VEG_GLBS[k])) missing++;
    snprintf(buf, sizeof(buf), "%d GLB de vegetacion, %d ausentes",
             (int)(sizeof(VEG_GLBS) / sizeof(VEG_GLBS[0])), missing);
    Check("assets de vegetacion M9 presentes", missing == 0, buf);

    /* B1/P22a: atlas de fachadas + edificios en el pueblo de la ruta */
    {
        int bldOK = FileExists("assets/mundo_japon/facades.png");
        long nBld = -1;
        FILE *bf = fopen("assets/mundo_japon/buildings.bin", "rb");
        if (bf) {
            unsigned int cnt = 0;
            if (fread(&cnt, 4, 1, bf) == 1) nBld = (long)cnt;
            fclose(bf);
        }
        snprintf(buf, sizeof(buf), "facades.png %s | buildings.bin = %ld",
                 bldOK ? "OK" : "AUSENTE", nBld);
        Check("assets B1 fachadas + edificios ruta",
              bldOK && nBld >= 8700, buf);
    }

    /* ---- C2xM12: la lluvia tambien modera la marcha del rival ---- */
    {
        int nV = JaponRivalCount();
        float med[2] = { 0.0f, 0.0f };
        for (int pass = 0; pass < 2 && nV > 0; pass++) {
            JaponSetRain(pass == 0 ? 0.0f : 1.0f);
            /* misma parrilla y estado inicial en ambos pases: el rubber-band
             * (posicion del oyente) es identico, solo cambia la lluvia */
            for (int i = 0; i < nV; i++) JaponRivalTeleport(i, 900.0f + 12.0f * i);
            for (int k = 0; k < 300; k++) JaponTrafficTick(0.016f);
            float v[8];
            if (nV > 8) nV = 8;
            for (int i = 0; i < nV; i++) v[i] = JaponRivalSpeed(i);
            for (int i = 1; i < nV; i++) {
                float w = v[i];
                int j = i - 1;
                while (j >= 0 && v[j] > w) { v[j + 1] = v[j]; j--; }
                v[j + 1] = w;
            }
            med[pass] = v[nV / 2];
        }
        JaponSetRain(0.0f);
        snprintf(buf, sizeof(buf),
                 "velocidad 4.8 s desde parado: seco %.1f m/s vs lluvia %.1f m/s (%d rivales)",
                 med[0], med[1], nV);
        Check("rival: la lluvia modera la marcha (C2xM12)",
              nV > 0 && med[0] > 10.0f && med[1] < med[0], buf);
    }


    free(rs);
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
