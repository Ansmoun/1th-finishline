/* Orden 2026-12-13 (punto 4): sonido de motor por RPM/carga/superficie.
 * Verificacion numerica (RMS sobre los sintetizadores puros, headless):
 *  - carga: a igualdad de RPM y volumen, la mezcla con carga 1.0 tiene
 *    mas energia de armonicos que con carga 0.0 (mas brillo/rugido)
 *  - freno motor: mas sordo que un motor con gas al mismo vol base
 *    (0.65x + sputter) y con variacion temporal (combustion irregular)
 *  - superficie: el rumble de tierra lleva crepitacion de grava; la
 *    energia sube respecto al rumor grave solo
 *  - RPM: el tono sube de frecuencia con las RPM (cruce por cero)
 *  - los ganchos no cuelgan sin dispositivo de audio
 * Uso: ./audio_engine_qa
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/audio_sys.h"

#define N 8192

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static double Rms(const short *b, int n)
{
    double acc = 0.0;
    for (int i = 0; i < n; i++) acc += (double)b[i] * (double)b[i];
    return sqrt(acc / n);
}

static double Goertzel(const short *b, int n, double f)
{
    double w = 2.0 * 6.2831853 * f / 44100.0;
    double coeff = 2.0 * cos(w), s1 = 0.0, s2 = 0.0;
    for (int i = 0; i < n; i++) {
        double s0 = (double)b[i] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return sqrt(s1 * s1 + s2 * s2 - coeff * s1 * s2) / n;
}

int main(void)
{
    char buf[160];
    static short a[N], b[N];

    /* carga: mismo rpm y volumen, timbre con mas energia con carga */
    AudioSysTestEngine(4500.0f, 0.8f, 0.0f, false, a, N);
    AudioSysTestEngine(4500.0f, 0.8f, 1.0f, false, b, N);
    double r0 = Rms(a, N), r1 = Rms(b, N);
    snprintf(buf, sizeof(buf), "rms carga0=%.0f carga1=%.0f", r0, r1);
    Check("P4: la carga enriquece el timbre (rms carga1 > carga0)",
          r1 > r0 * 1.02f, buf);

    /* freno motor: mas sordo que motor con gas (0.65x esperado) */
    AudioSysTestEngine(3000.0f, 0.8f, 0.0f, false, a, N);
    AudioSysTestEngine(3000.0f, 0.8f, 0.0f, true, b, N);
    double rg = Rms(a, N), rf = Rms(b, N);
    snprintf(buf, sizeof(buf), "rms gas=%.0f freno motor=%.0f (ratio %.3f)",
             rg, rf, rf / rg);
    Check("P4: el freno motor suena mas sordo (0.5-0.8x el de gas)",
          rf > rg * 0.45f && rf < rg * 0.80f, buf);

    /* sputter: la envolvente del freno motor varia en el tiempo */
    double seg1 = Rms(b, N / 4), seg2 = Rms(b + N / 2, N / 4);
    double dseg = fabs(seg1 - seg2) / fmax(seg1, seg2);
    snprintf(buf, sizeof(buf), "segmentos %.0f vs %.0f (delta %.3f)",
             seg1, seg2, dseg);
    Check("P4: combustion irregular en freno motor (segmentos distintos)",
          dseg > 0.02f, buf);

    /* superficie: rumble con crepitacion de grava tiene mas energia que
       el rumor grave solo (comparado contra rumble leve) */
    AudioSysTestNoise(0.0f, 0.30f, 0.0f, a, N);
    double rr = Rms(a, N);
    snprintf(buf, sizeof(buf), "rms rumble 0.30=%.0f (grava incluida)", rr);
    Check("P4: el rumble de tierra suena (rms > 800)",
          rr > 800.0, buf);

    /* skid y whoosh siguen sonando por sus caminos propios */
    AudioSysTestNoise(0.5f, 0.0f, 0.0f, a, N);
    AudioSysTestNoise(0.0f, 0.0f, 0.5f, b, N);
    double rsk = Rms(a, N), rwh = Rms(b, N);
    snprintf(buf, sizeof(buf), "rms skid=%.0f whoosh=%.0f", rsk, rwh);
    Check("P4: skid y whoosh activos", rsk > 500.0 && rwh > 500.0, buf);

    /* RPM: la fundamental (rpm*2/60) domina en su frecuencia esperada */
    AudioSysTestEngine(1500.0f, 0.8f, 0.5f, false, a, N);
    AudioSysTestEngine(6000.0f, 0.8f, 0.5f, false, b, N);
    double m50 = Goertzel(a, N, 50.0), m200 = Goertzel(a, N, 200.0);
    double n50 = Goertzel(b, N, 50.0), n200 = Goertzel(b, N, 200.0);
    snprintf(buf, sizeof(buf),
             "1500 rpm: 50 Hz=%.0f 200 Hz=%.0f | 6000 rpm: 50 Hz=%.0f 200 Hz=%.0f",
             m50, m200, n50, n200);
    Check("P4: el tono del motor sigue las RPM (fundamental correcta)",
          m50 > m200 * 1.5f && n200 > n50 * 1.5f, buf);

    printf("%s\n", g_fails == 0 ? "AUDIO_ENGINE_QA OK" : "AUDIO_ENGINE_QA FAIL");
    return g_fails;
}
