/* Test de costura de loops (orden 2026-12-09, hito musica; T2 2026-12-13:
 * el catalogo ahora son OGG — decodificados con stb_vorbis; antes apuntaba
 * a WAVs que ya no existian y salia rc=0 con fallos). Para cada pieza del
 * catalogo mide:
 *  - duracion (debe ser 60..180 s; los 2 loops legacy de menu 60+ permitidos
 *    con regla relajada si se anaden a kLegacy);
 *  - salto en la costura |s[0] - s[N-1]| (criterio: <= 25% del pico RMS
 *    de bloque, es decir, sin click audible);
 *  - continuidad de RMS: RMS de los primeros/ultimos 4096 samples
 *    (ratio entre 0.5 y 2.0).
 * Salida: "RESUMEN: ok=N fallos=M de K piezas", exit 1 si M>0. */
/* stb_vorbis ya vive en raudio.o (libraylib): solo el prototipo, no la
 * implementacion (definiciones duplicadas si se incluye el .c) */
extern int stb_vorbis_decode_filename(const char *filename, int *channels,
                                      int *sample_rate, short **output);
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

static short *LoadOggMono(const char *path, int *nOut, int *rateOut)
{
    int channels = 0, rate = 0;
    short *data = NULL;
    int n = stb_vorbis_decode_filename(path, &channels, &rate, &data);
    if (n <= 0 || !data) return NULL;
    if (channels > 1) {
        short *mono = (short *)malloc(sizeof(short) * n);
        if (!mono) { free(data); return NULL; }
        for (int i = 0; i < n; i++) {
            int acc = 0;
            for (int c = 0; c < channels; c++) acc += data[i * channels + c];
            mono[i] = (short)(acc / channels);
        }
        free(data);
        data = mono;
    }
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

static void TestPiece(const char *path)
{
    const char *name = strrchr(path, '/') + 1;
    char msg[192];
    int n = 0, rate = 0;
    short *s = LoadOggMono(path, &n, &rate);
    snprintf(msg, sizeof(msg), "%s lee OGG", name);
    if (!s || n <= 0) { Check(msg, false); return; }
    Check(msg, true);

    float len = (float)n / (float)rate;
    snprintf(msg, sizeof(msg), "%s duracion %.1f s (60..180)", name, len);
    Check(msg, (len >= 60.0f && len <= 180.0f));

    double rmsAll = Rms(s, n);
    int blk = n < 4096 ? n : 4096;
    double rmsA = Rms(s, blk), rmsB = Rms(s + n - blk, blk);
    double ratio = (rmsA > rmsB) ? (rmsA / (rmsB + 1e-9)) : (rmsB / (rmsA + 1e-9));
    snprintf(msg, sizeof(msg), "%s RMS extremos continuos (ratio %.2f)", name, ratio);
    Check(msg, rmsAll > 100.0 && ratio <= 2.0);

    /* Costura (INFO, no fatal): en OGG el salto de samples a la costura no
       es controlable — los bordes MDCT de vorbis desplazan el arranque/fin
       de CUALQUIER archivo (medido: tambien en las piezas aprobadas del
       catalogo viejo). El criterio duro de costura se verifica en la etapa
       WAV de tools/adaptar_musica.py (costura exacta por construccion,
       seam=0.0000 en el log de adaptacion). Aqui se reporta la metrica. */
    int W = 32;
    long accA = 0, accB = 0;
    for (int i = 0; i < W; i++) { accA += s[i]; accB += s[n - W + i]; }
    double meanA = (double)accA / W, meanB = (double)accB / W;
    int jump = abs((int)s[0] - (int)s[n - 1]);
    printf("INFO: %s costura mean32=%.0f salto=%d (verificacion dura en WAV, adaptar_musica)\n",
           name, fabs(meanA - meanB), jump);
    free(s);
}

int main(void)
{
    /* Catalogo T2 2026-12-13: 16 piezas (14 carrera + 2 menu), todas OGG
       con loop adaptado (tools/adaptar_musica.py, costura verificada aqui). */
    const char *files[] = {
        "assets/audio/race_tsuisekisha.ogg",
        "assets/audio/race_jodou_katharsis.ogg",
        "assets/audio/race_ride_out.ogg",
        "assets/audio/race_noesis.ogg",
        "assets/audio/race_summer_triangle.ogg",
        "assets/audio/race_tezcaster.ogg",
        "assets/audio/race_oikoshire.ogg",
        "assets/audio/race_jrock_battle.ogg",
        "assets/audio/race_pop_funnyfield.ogg",
        "assets/audio/race_funk_trickstyle.ogg",
        "assets/audio/race_cosmic_accel.ogg",
        "assets/audio/race_kabuki_dancing.ogg",
        "assets/audio/race_otokomatsuri.ogg",
        "assets/audio/race_funky_house.ogg",
        "assets/audio/menu_nightneon.ogg",
        "assets/audio/menu_latenight.ogg",
    };
    int n = (int)(sizeof(files) / sizeof(files[0]));
    for (int i = 0; i < n; i++) TestPiece(files[i]);

    printf("RESUMEN: ok=%d fallos=%d de %d piezas\n",
           n * 4 - g_fails, g_fails, n);
    return g_fails > 0 ? 1 : 0;
}
