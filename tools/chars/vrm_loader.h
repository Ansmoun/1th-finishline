/* vrm_loader.h — carga de modelos VRM (punto 0 de ALFA-PENDIENTES).
   Los .vrm de assets/characters/ llegan envueltos en gzip (VRoid Hub entrega
   el flujo comprimido tal cual): la firma correcta de un GLB es "glTF"
   (67 6c 54 46) y estos archivos empiezan con 1f 8b 08 00 (gzip). No es
   corrupcion: descomprimir restaura el GLB perfecto.
   Uso: VrmLoadModel(ruta) deteccion por magic bytes + inflado propio +
   LoadModel con hint ".glb". Header-only para que cualquier herramienta o
   el juego lo incluya.

   POR QUE NO DecompressData() DE RAYLIB (bisect 2026-12-05): sinfl (el
   inflador embebido de raylib) NO es seguro ante streams truncados o
   corruptos — el decodificador genera simbolos basura que desbordan buffers
   internos y escriben/leen fuera del buffer de 64MB de DecompressData
   (SEGV reproducido con un .vrm cortado a 2048 bytes). Por eso aqui hay un
   inflador propio acotado: TODO acceso a entrada y salida esta limitado, y
   ademas se verifica el CRC32 y el ISIZE del trailer gzip antes de aceptar
   el resultado. Un .vrm truncado o corrupto se rechaza LIMPIO, sin crash. */
#ifndef VRM_LOADER_H
#define VRM_LOADER_H

#include "raylib.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Cota de seguridad: un GLB de personaje razonable no pasa de 256MB. */
#define VRM_DECOMP_MAX (256 * 1024 * 1024)

static bool VrmIsGzip(const unsigned char *data, int size)
{
    return (size >= 2 && data[0] == 0x1f && data[1] == 0x8b);
}

/* Cabecera GLB sanamente legible: magic "glTF", version 2, longitud total
   declarada <= tamano real (un GLB truncado declara mas de lo que hay). */
static bool VrmGlbLooksValid(const unsigned char *d, int size)
{
    if (size < 12 || memcmp(d, "glTF", 4) != 0) return false;
    unsigned int ver = (unsigned int)d[4] | ((unsigned int)d[5] << 8) |
                       ((unsigned int)d[6] << 16) | ((unsigned int)d[7] << 24);
    unsigned int total = (unsigned int)d[8] | ((unsigned int)d[9] << 8) |
                         ((unsigned int)d[10] << 16) | ((unsigned int)d[11] << 24);
    return ver == 2 && total >= 12 && total <= (unsigned int)size;
}

/* Devuelve el offset del stream DEFLATE dentro de un bloque gzip.
   Formato RFC 1952: 10 bytes fijos + campos opcionales segun FLG. */
static bool VrmGzipPayload(const unsigned char *data, int size, int *outOff)
{
    if (size < 18 || !VrmIsGzip(data, size) || data[2] != 8) return false;
    int flg = data[3];
    int off = 10;
    if (flg & 0x04) { /* FEXTRA */
        if (off + 2 > size) return false;
        int xlen = data[off] | (data[off + 1] << 8);
        if (off + 2 + xlen > size) return false;
        off += 2 + xlen;
    }
    if (flg & 0x08) { /* FNAME */ while (off < size && data[off++] != 0) {} }
    if (flg & 0x10) { /* FCOMMENT */ while (off < size && data[off++] != 0) {} }
    if (flg & 0x02) off += 2; /* FHCRC */
    if (off >= size) return false;
    *outOff = off;
    return true;
}

/* --- CRC32 (RFC 1952) ---------------------------------------------------- */
static unsigned int VrmCrc32(const unsigned char *buf, int size)
{
    static unsigned int tab[256];
    static bool tabOk = false;
    if (!tabOk) {
        for (unsigned int i = 0; i < 256; i++) {
            unsigned int c = i;
            for (int k = 0; k < 8; k++)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            tab[i] = c;
        }
        tabOk = true;
    }
    unsigned int crc = 0xFFFFFFFFu;
    for (int i = 0; i < size; i++)
        crc = tab[(crc ^ buf[i]) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

/* --- Lector de bits LSB-first, acotado (devuelve -1 si falta stream) ----- */
struct VrmBits {
    const unsigned char *p, *end;
    unsigned long long acc;
    int cnt;
};

static void VrmBitsInit(struct VrmBits *b, const unsigned char *p, int size)
{
    b->p = p; b->end = p + size; b->acc = 0; b->cnt = 0;
}

static int VrmBitsGet(struct VrmBits *b, int need)
{
    while (b->cnt < need) {
        if (b->p >= b->end) return -1;
        b->acc |= (unsigned long long)(*b->p++) << b->cnt;
        b->cnt += 8;
    }
    int v = (int)(b->acc & ((1ull << need) - 1));
    b->acc >>= need;
    b->cnt -= need;
    return v;
}

/* --- Huffman canonico decodificado por longitudes (estilo puff.c):
       sin tablas grandes, con rechazo de codigos sobrescritos o huecos ---- */
struct VrmHuff { short count[16]; short symb[288]; };

static bool VrmHuffBuild(struct VrmHuff *h, const unsigned char *len, int n,
                         bool allowIncomplete)
{
    for (int i = 0; i < 16; i++) h->count[i] = 0;
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    int nCodes = 0;
    for (int l = 1; l < 16; l++) nCodes += h->count[l];
    if (nCodes == 0) return false;
    int left = 1;
    for (int l = 1; l < 16; l++) {
        left <<= 1;
        left -= h->count[l];
        if (left < 0) return false;
    }
    if (left > 0 && !(allowIncomplete && nCodes == 1)) return false;
    short offs[16];
    offs[1] = 0;
    for (int l = 1; l < 15; l++) offs[l + 1] = offs[l] + h->count[l];
    for (int i = 0; i < n; i++)
        if (len[i] > 0) h->symb[offs[len[i]]++] = (short)i;
    return true;
}

static int VrmHuffDecode(struct VrmBits *b, const struct VrmHuff *h)
{
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; l++) {
        int bit = VrmBitsGet(b, 1);
        if (bit < 0) return -1;
        code |= bit;
        int cnt = h->count[l];
        if (code - first < cnt) return h->symb[index + (code - first)];
        index += cnt;
        first = (first + cnt) << 1;
        code <<= 1;
    }
    return -1;
}

/* --- DEFLATE (RFC 1951) con todas las lecturas/escrituras acotadas -------
   Devuelve los bytes producidos, o -1 ante stream truncado/corrupto. */
static int VrmInflate(unsigned char *out, int cap,
                      const unsigned char *in, int inSize)
{
    static const unsigned char ord[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    static const short lbase[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,
        43,51,59,67,83,99,115,131,163,195,227,258};
    static const unsigned char lbits[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,
        3,3,4,4,4,4,5,5,5,5,0};
    static const short dbase[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,
        257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    static const unsigned char dbits[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,
        8,8,9,9,10,10,11,11,12,12,13,13};

    struct VrmBits b;
    VrmBitsInit(&b, in, inSize);
    int produced = 0;
    int last = 0;
    do {
        last = VrmBitsGet(&b, 1);
        int type = VrmBitsGet(&b, 2);
        if (last < 0 || type < 0) return -1;
        if (type == 0) {
            b.acc = 0; b.cnt = 0;
            if (b.end - b.p < 4) return -1;
            int len = b.p[0] | (b.p[1] << 8);
            int nlen = b.p[2] | (b.p[3] << 8);
            b.p += 4;
            if (len != ((~nlen) & 0xFFFF)) return -1;
            if (b.end - b.p < len || produced > cap - len) return -1;
            memcpy(out + produced, b.p, (size_t)len);
            b.p += len;
            produced += len;
        } else if (type == 1 || type == 2) {
            struct VrmHuff lit, dst;
            unsigned char lens[320];
            if (type == 1) {
                for (int i = 0; i < 144; i++) lens[i] = 8;
                for (int i = 144; i < 256; i++) lens[i] = 9;
                for (int i = 256; i < 280; i++) lens[i] = 7;
                for (int i = 280; i < 288; i++) lens[i] = 8;
                if (!VrmHuffBuild(&lit, lens, 288, false)) return -1;
                for (int i = 0; i < 30; i++) lens[i] = 5;
                lens[30] = lens[31] = 5;
                if (!VrmHuffBuild(&dst, lens, 32, false)) return -1;
            } else {
                int hlit = VrmBitsGet(&b, 5);
                int hdist = VrmBitsGet(&b, 5);
                int hclen = VrmBitsGet(&b, 4);
                if (hlit < 0 || hdist < 0 || hclen < 0) return -1;
                hlit += 257; hdist += 1; hclen += 4;
                if (hlit > 286 || hdist > 30) return -1;
                unsigned char clens[19] = {0};
                for (int i = 0; i < hclen; i++) {
                    int v = VrmBitsGet(&b, 3);
                    if (v < 0) return -1;
                    clens[ord[i]] = (unsigned char)v;
                }
                struct VrmHuff clh;
                if (!VrmHuffBuild(&clh, clens, 19, false)) return -1;
                int n = 0;
                while (n < hlit + hdist) {
                    int sym = VrmHuffDecode(&b, &clh);
                    if (sym < 0) return -1;
                    if (sym < 16) {
                        lens[n++] = (unsigned char)sym;
                    } else {
                        int rep = 0, prev = 0;
                        if (sym == 16) {
                            if (n == 0) return -1;
                            rep = VrmBitsGet(&b, 2);
                            prev = lens[n - 1];
                        } else if (sym == 17) {
                            rep = VrmBitsGet(&b, 3);
                        } else {
                            rep = VrmBitsGet(&b, 7);
                        }
                        if (rep < 0) return -1;
                        rep += (sym == 16) ? 3 : (sym == 17) ? 3 : 11;
                        if (n + rep > hlit + hdist) return -1;
                        while (rep--) lens[n++] = (unsigned char)prev;
                    }
                }
                if (lens[256] == 0) return -1;
                if (!VrmHuffBuild(&lit, lens, hlit, false)) return -1;
                if (!VrmHuffBuild(&dst, lens + hlit, hdist, true)) return -1;
            }
            while (1) {
                int sym = VrmHuffDecode(&b, &lit);
                if (sym < 0) return -1;
                if (sym < 256) {
                    if (produced >= cap) return -1;
                    out[produced++] = (unsigned char)sym;
                } else if (sym == 256) {
                    break;
                } else {
                    sym -= 257;
                    if (sym >= 29) return -1;
                    int lb = VrmBitsGet(&b, lbits[sym]);
                    if (lb < 0) return -1;
                    int len = lbase[sym] + lb;
                    int dsym = VrmHuffDecode(&b, &dst);
                    if (dsym < 0 || dsym >= 30) return -1;
                    int db = VrmBitsGet(&b, dbits[dsym]);
                    if (db < 0) return -1;
                    int distv = dbase[dsym] + db;
                    if (distv > produced || produced > cap - len) return -1;
                    for (int i = 0; i < len; i++) {
                        out[produced] = out[produced - distv];
                        produced++;
                    }
                }
            }
        } else {
            return -1;
        }
    } while (!last);
    return produced;
}

/* Descomprime un bloque gzip completo (wrapper + deflate + trailer).
   Devuelve true si el CRC32 y el ISIZE del trailer cuadran: en ese caso el
   resultado es byte a byte el archivo original comprimido. */
static bool VrmGzipDecompress(const unsigned char *data, int size,
                              unsigned char **outData, int *outSize)
{
    *outData = 0;
    *outSize = 0;
    if (size < 18) return false;
    int gzOff = 0;
    if (!VrmGzipPayload(data, size, &gzOff)) return false;
    unsigned int isize = (unsigned int)data[size - 4] |
                         ((unsigned int)data[size - 3] << 8) |
                         ((unsigned int)data[size - 2] << 16) |
                         ((unsigned int)data[size - 1] << 24);
    if (isize == 0 || isize > VRM_DECOMP_MAX) return false;
    unsigned char *out = (unsigned char *)RL_MALLOC(isize);
    if (out == 0) return false;
    int n = VrmInflate(out, (int)isize, data + gzOff, size - gzOff - 8);
    if (n < 0 || (unsigned int)n != isize) {
        RL_FREE(out);
        return false;
    }
    unsigned int want = (unsigned int)data[size - 8] |
                        ((unsigned int)data[size - 7] << 8) |
                        ((unsigned int)data[size - 6] << 16) |
                        ((unsigned int)data[size - 5] << 24);
    if (VrmCrc32(out, n) != want) {
        RL_FREE(out);
        return false;
    }
    *outData = out;
    *outSize = n;
    return true;
}

/* Lee el archivo y descomprime si hace falta. Devuelve true si hay datos
   listos para LoadModelFromMemory. El llamador libera con MemFree(). */
static bool VrmReadFileData(const char *path, unsigned char **outData,
                            int *outSize, bool *outWasGzip)
{
    *outWasGzip = false;
    int size = 0;
    unsigned char *data = (unsigned char *)LoadFileData(path, &size);
    if (data == 0 || size <= 0) {
        if (data != 0) MemFree(data);
        return false;
    }
    if (VrmIsGzip(data, size)) {
        unsigned char *dec = 0;
        int decSize = 0;
        if (!VrmGzipDecompress(data, size, &dec, &decSize)) {
            MemFree(data);
            TraceLog(LOG_ERROR, "VRM: bloque gzip invalido o truncado: %s", path);
            return false;
        }
        MemFree(data);
        TraceLog(LOG_INFO, "VRM: gzip detectado y descomprimido (%d -> %d bytes): %s",
                 size, decSize, path);
        data = dec;
        size = decSize;
        *outWasGzip = true;
    }
    *outData = data;
    *outSize = size;
    return true;
}

/* Carga un .vrm (gzip o GLB plano) como Model de raylib.
   Nota: LoadModelFromMemory ya no existe en raylib master, asi que si hubo
   gzip escribimos el GLB descomprimido (y verificado por CRC32) a un
   temporal /tmp y cargamos por ruta; si el archivo ya es GLB plano, carga
   directa. Un GLB con cabecera incoherente se rechaza sin llegar al
   parser (evita el OOB de cgltf ante archivos truncados). */
static Model VrmLoadModel(const char *path)
{
    Model m = { 0 };
    unsigned char *data = 0;
    int size = 0;
    bool gz = false;
    if (!VrmReadFileData(path, &data, &size, &gz) || data == 0) {
        TraceLog(LOG_ERROR, "VRM: fallo al leer/descomprimir: %s", path);
        return m;
    }
    /* VRM 1.x usa VRMC_vrm (esqueleto/expresiones distintas del 0.x);
       los 21 modelos actuales son 0.x. Si llega un 1.x, avisar: la carga
       como GLB funciona, pero el mapeo de expresiones/anim estandar
       puede no aplicar (deuda documentada 2026-12-05). */
    {
        int scan = size < 65536 ? size : 65536;
        const char needle[] = "\"VRMC_vrm\"";
        int nl = (int)sizeof(needle) - 1;
        for (int i = 0; i + nl <= scan; i++) {
            if (memcmp(data + i, needle, (size_t)nl) == 0) {
                TraceLog(LOG_WARNING,
                         "VRM: el archivo parece VRM 1.x (VRMC_vrm): "
                         "expresiones/anim estandar 0.x pueden no aplicar: %s",
                         path);
                break;
            }
        }
    }
    if (!VrmGlbLooksValid(data, size)) {
        TraceLog(LOG_ERROR, "VRM: el contenido no es un GLB coherente: %s", path);
        MemFree(data);
        return m;
    }
    char tmpl[1024];
    snprintf(tmpl, sizeof(tmpl), "/tmp/shakotan_vrm_%d_%s.glb", (int)getpid(),
             GetFileName(path));
    FILE *f = fopen(tmpl, "wb");
    if (f == 0) {
        TraceLog(LOG_ERROR, "VRM: no se pudo crear temporal: %s", tmpl);
        MemFree(data);
        return m;
    }
    size_t w = fwrite(data, 1, (size_t)size, f);
    fclose(f);
    MemFree(data);
    if (w != (size_t)size) {
        unlink(tmpl);
        TraceLog(LOG_ERROR, "VRM: escritura incompleta del temporal %s", tmpl);
        return m;
    }
    m = LoadModel(tmpl);
    unlink(tmpl);
    return m;
}

#endif /* VRM_LOADER_H */
