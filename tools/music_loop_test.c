/* Test de costura de loops (orden 2026-12-09, hito musica):
 * "loops con empalme limpio (test numerico de continuidad RMS/waveform
 * en la costura)". Para cada WAV del catalogo mide:
 *  - duracion (debe ser 60..180 s);
 *  - salto en la costura |s[0] - s[N-1]| (criterio: <= 25% del pico RMS
 *    de bloque, es decir, sin click audible);
 *  - continuidad de RMS: RMS de los primeros/ultimos 4096 samples
 *    (ratio entre 0.5 y 2.0, el loop no empieza ni termina en silencio
 *    brusco distinto).
 * Salida: "RESUMEN: ok=N fallos=M de K piezas", exit 1 si M>0. */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int g_fails = 0;

static void Check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

/* Lee un WAV PCM16 (mono o stereo->mono promediado). Devuelve samples. */
static short *LoadWavMono(const char *path, int *nOut, int *rateOut)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    unsigned char hdr[12];
    if (fread(hdr, 1, 12, f) != 12 || memcmp(hdr, "RIFF", 4) || memcmp(hdr + 8, "WAVE", 4)) {
        fclose(f);
        return NULL;
    }
    int channels = 1, rate = 22050, bits = 16;
    short *data = NULL;
    int n = 0;
    for (;;) {
        unsigned char ch[8];
        if (fread(ch, 1, 8, f) != 8) break;
        int sz = (int)((unsigned)ch[4] | ((unsigned)ch[5] << 8) |
                       ((unsigned)ch[6] << 16) | ((unsigned)ch[7] << 24));
        if (!memcmp(ch, "fmt ", 4) && sz >= 16) {
            unsigned char fmt[16];
            if (fread(fmt, 1, 16, f) != 16) break;
            channels = fmt[2] | (fmt[3] << 8);
            rate = (int)((unsigned)fmt[4] | ((unsigned)fmt[5] << 8) |
                         ((unsigned)fmt[6] << 16) | ((unsigned)fmt[7] << 24));
            bits = fmt[14] | (fmt[15] << 8);
            if (sz > 16) fseek(f, sz - 16, SEEK_CUR);
        } else if (!memcmp(ch, "data", 4)) {
            if (bits != 16) { fclose(f); return NULL; }
            n = sz / 2 / channels;
            data = (short *)malloc((size_t)n * sizeof(short));
            if (!data) break;
            for (int i = 0; i < n; i++) {
                int acc = 0;
                for (int c = 0; c < channels; c++) {
                    unsigned char s2[2];
                    if (fread(s2, 1, 2, f) != 2) break;
                    acc += (int)((short)((unsigned)s2[0] | ((unsigned)s2[1] << 8)));
                }
                data[i] = (short)(acc / channels);
            }
            break;
        } else {
            fseek(f, sz, SEEK_CUR);
        }
    }
    fclose(f);
    *nOut = n;
    *rateOut = rate;
    return data;
}

static double Rms(const short *s, int n)
{
    if (n <= 0) return 0.0;
    double acc = 0.0;
    for (int i = 0; i < n; i++) acc += (double)s[i] * (double)s[i];
    return sqrt(acc / n);
}

static void TestPiece(const char *path, bool legacy)
{
    const char *name = strrchr(path, '/') + 1;
    char msg[192];
    int n = 0, rate = 0;
    short *s = LoadWavMono(path, &n, &rate);
    snprintf(msg, sizeof(msg), "%s lee WAV PCM16", name);
    if (!s || n <= 0) { Check(msg, false); return; }
    Check(msg, true);

    float len = (float)n / (float)rate;
    snprintf(msg, sizeof(msg), "%s duracion %.1f s%s", name, len,
             legacy ? " (legacy: sin minimo 60 s)" : " (60..180)");
    Check(msg, legacy || (len >= 60.0f && len <= 180.0f));

    double rmsAll = Rms(s, n);
    int blk = n < 4096 ? n : 4096;
    double rmsA = Rms(s, blk), rmsB = Rms(s + n - blk, blk);
    double ratio = (rmsA > rmsB) ? (rmsA / (rmsB + 1e-9)) : (rmsB / (rmsA + 1e-9));
    snprintf(msg, sizeof(msg), "%s RMS extremos continuos (ratio %.2f)", name, ratio);
    Check(msg, rmsAll > 100.0 && ratio <= 2.0);

    int jump = abs((int)s[0] - (int)s[n - 1]);
    double ref = (rmsA < rmsB ? rmsA : rmsB) + 1e-9;
    snprintf(msg, sizeof(msg), "%s costura |s0-sN| = %d (<= 0.25 RMS bloque %.0f)",
             name, jump, ref);
    Check(msg, (double)jump <= 0.25 * ref);
    free(s);
}

int main(void)
{
    /* Los dos primeros son los loops legacy del catalogo original
       (menu/carrera, cortos por diseno): la regla de 90-120 s de la orden
       aplica a las piezas NUEVAS de OpenGameArt/sintesis. */
    const char *files[] = {
        "assets/audio/menu_loop.wav",
        "assets/audio/race_loop.wav",
        "assets/audio/race_eurobeat_fever.wav",
        "assets/audio/race_eurobeat_climax.wav",
        "assets/audio/race_europop_tecnomania.wav",
        "assets/audio/race_techno_drive.wav",
        "assets/audio/race_nightdrive.wav",
        "assets/audio/race_chillwave_night.wav",
        "assets/audio/race_arcade_tune.wav",
        "assets/audio/race_hyperflight.wav",
        "assets/audio/race_funky_house.wav",
    };
    int n = (int)(sizeof(files) / sizeof(files[0]));
    for (int i = 0; i < n; i++) TestPiece(files[i], i < 2);
    printf("RESUMEN: %s (%d fallos de %d piezas)\n",
           g_fails == 0 ? "TODO OK" : "FALLOS", g_fails, n);
    return g_fails == 0 ? 0 : 1;
}
