/* vrm_truncate_test: el descompresor gzip del punto 0 debe fallar LIMPIO
   ante .vrm truncados o corruptos (sin crash, exit 1 solo si un caso
   inesperado pasa). Uso: vrm_truncate_test <modelo.vrm> */
#include "raylib.h"
#include "vrm_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

static void Say(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    fflush(stdout);
}

static int WritePart(const char *src, const char *dst, int bytes)
{
    FILE *f = fopen(src, "rb");
    if (!f) return -1;
    unsigned char *buf = (unsigned char *)malloc(bytes);
    size_t n = fread(buf, 1, bytes, f);
    fclose(f);
    FILE *o = fopen(dst, "wb");
    fwrite(buf, 1, n, o);
    fclose(o);
    free(buf);
    return (int)n;
}

static int RealSize(const char *src)
{
    FILE *f = fopen(src, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    int n = (int)ftell(f);
    fclose(f);
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 2) { Say("uso: vrm_truncate_test <vrm>\n"); return 1; }
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "vrmtrunc");

    const char *src = argv[1];
    int fails = 0;
    /* porcentajes via tamano real */
    int realSize = RealSize(src);
    if (realSize <= 0) { Say("no se pudo leer: %s\n", src); return 1; }
    int cuts[3];
    cuts[0] = realSize * 9 / 10;
    cuts[1] = realSize / 2;
    cuts[2] = 2048;

    for (int i = 0; i < 3; i++) {
        WritePart(src, "/tmp/vrm_cut.vrm", cuts[i]);
        unsigned char *data = NULL;
        int size = 0;
        bool wasGzip = false;
        bool ok = VrmReadFileData("/tmp/vrm_cut.vrm", &data, &size, &wasGzip);
        if (ok && data) {
            MemFree(data);
            Model m = VrmLoadModel("/tmp/vrm_cut.vrm");
            bool valid = m.meshCount > 0;
            Say("corte %d bytes (%d%%): parseo %s (meshes=%d)\n",
                   cuts[i], cuts[i] * 100 / realSize, valid ? "OK" : "rechazado", m.meshCount);
            if (valid) UnloadModel(m);
        } else {
            Say("corte %d bytes (%d%%): rechazado limpio por el loader\n",
                   cuts[i], cuts[i] * 100 / realSize);
            if (data) MemFree(data);
        }
    }
    /* gzip con cabecera valida y basura despues */
    {
        FILE *f = fopen("/tmp/vrm_garbage.vrm", "wb");
        unsigned char hdr[10] = { 0x1f, 0x8b, 0x08, 0, 0, 0, 0, 0, 0, 0xff };
        fwrite(hdr, 1, 10, f);
        for (int i = 0; i < 512; i++) fputc('x', f);
        fclose(f);
        unsigned char *data = NULL;
        int size = 0;
        bool wasGzip = false;
        bool ok = VrmReadFileData("/tmp/vrm_garbage.vrm", &data, &size, &wasGzip);
        Say("gzip falso: %s\n", ok ? "ACEPTADO (inesperado)" : "rechazado limpio");
        if (!ok) { /* esperado */ }
        else { fails++; if (data) MemFree(data); }
    }
    /* archivo inexistente */
    {
        unsigned char *data = NULL;
        int size = 0;
        bool wasGzip = false;
        bool ok = VrmReadFileData("/tmp/no_existe_XXXX.vrm", &data, &size, &wasGzip);
        Say("inexistente: %s\n", ok ? "ACEPTADO (inesperado)" : "rechazado limpio");
        if (ok) { fails++; if (data) MemFree(data); }
    }
    /* el modelo completo sigue cargando (control) */
    {
        Model m = VrmLoadModel(src);
        Say("control (completo): meshes=%d %s\n", m.meshCount,
               m.meshCount > 0 ? "OK" : "FALLO");
        if (m.meshCount <= 0) fails++;
        else UnloadModel(m);
    }
    remove("/tmp/vrm_cut.vrm");
    remove("/tmp/vrm_garbage.vrm");
    CloseWindow();
    Say("%s\n", fails == 0 ? "TODO OK" : "FALLOS");
    return fails == 0 ? 0 : 1;
}
