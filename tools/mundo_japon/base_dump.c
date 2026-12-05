#define _POSIX_C_SOURCE 200809L
#include "japon.h"
#include JPN_META_HEADER
#include <stdio.h>
#include <stdlib.h>

/* Vuelca la altura base final del mundo (la misma ruta de codigo que usa el
   juego: tiles precargados + JaponHeightAt) para una lista de puntos x/z
   float32: in.bin = u32 n + 2n floats, out.bin = n floats. La capa fina
   (build_fine.py) lo usa para calcular el delta z15 - base.

   El header de meta y el dir del mundo se fijan fuera del fuente:
     gcc -O2 -DJPN_META_HEADER='"/ruta/japon_meta.h"' \
         -Iinclude -Isrc tools/mundo_japon/base_dump.c src/japon.c \
         src/japon_debug.c libraylib.a -o base_dump -lm -lpthread -ldl -lrt
   El dir del mundo va en argv[3] (default "assets/mundo_japon").
*/
int main(int argc, char **argv)
{
    const char *world = (argc > 3) ? argv[3] : "assets/mundo_japon";
    if (argc < 3) {
        fprintf(stderr, "uso: %s in.bin out.bin [dir_mundo]\n", argv[0]);
        return 1;
    }
    if (!JaponLoadWorld(world)) {
        fprintf(stderr, "no se pudo cargar el mundo %s\n", world);
        return 1;
    }
    FILE *fi = fopen(argv[1], "rb");
    if (!fi) { perror("in"); return 1; }
    unsigned int n = 0;
    if (fread(&n, 4, 1, fi) != 1 || n == 0 || n > 8000000u) { fclose(fi); return 1; }
    float *pts = (float *)malloc(sizeof(float) * 2u * n);
    if (fread(pts, sizeof(float), 2u * n, fi) != 2u * n) { fclose(fi); free(pts); return 1; }
    fclose(fi);

    const float tsz = 6912.0f;
    int gn = (int)((JPN_WIN_SIZE + tsz - 1.0f) / tsz);
    float *out = (float *)malloc(sizeof(float) * n);
    for (int k = 0; k < gn * gn; k++) {
        int tz = k / gn, tx = k % gn;
        float cx = JPN_WIN_X0 + ((float)tx + 0.5f) * tsz;
        float cz = JPN_WIN_Z0 + ((float)tz + 0.5f) * tsz;
        JaponEnsureTiles(cx, cz, tsz * 1.5f);
        for (unsigned int i = 0; i < n; i++) {
            int qx = (int)(((pts[2u * i] - JPN_WIN_X0) / tsz));
            int qz = (int)(((pts[2u * i + 1] - JPN_WIN_Z0) / tsz));
            if (qx < 0) qx = 0;
            if (qz < 0) qz = 0;
            if (qx >= gn) qx = gn - 1;
            if (qz >= gn) qz = gn - 1;
            if (qz * gn + qx != k) continue;
            out[i] = JaponHeightAt(pts[2u * i], pts[2u * i + 1]);
        }
    }
    FILE *fo = fopen(argv[2], "wb");
    if (!fo) { perror("out"); return 1; }
    fwrite(out, sizeof(float), n, fo);
    fclose(fo);
    free(pts);
    free(out);
    JaponWorldUnload();
    return 0;
}
