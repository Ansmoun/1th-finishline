/* vrm_loader.h — carga de modelos VRM (punto 0 de ALFA-PENDIENTES).
   Los .vrm de assets/characters/ llegan envueltos en gzip (VRoid Hub entrega
   el flujo comprimido tal cual): la firma correcta de un GLB es "glTF"
   (67 6c 54 46) y estos archivos empiezan con 1f 8b 08 00 (gzip). No es
   corrupcion: descomprimir restaura el GLB perfecto.
   Uso: VrmLoadModel(ruta) deteccion por magic bytes + DecompressData de
   raylib (soporta gzip nativamente) + LoadModelFromMemory con hint ".glb".
   Header-only para que cualquier herramienta o el juego lo incluya. */
#ifndef VRM_LOADER_H
#define VRM_LOADER_H

#include "raylib.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static bool VrmIsGzip(const unsigned char *data, int size)
{
    return (size >= 2 && data[0] == 0x1f && data[1] == 0x8b);
}

/* Devuelve el offset del stream DEFLATE dentro de un bloque gzip y resta 8
   del trailer en *outSize. DecompressData() de raylib es deflate crudo/zlib,
   no entiende el envoltorio gzip, asi que hay que pelarlo a mano.
   Formato RFC 1952: 10 bytes fijos + campos opcionales segun FLG. */
static bool VrmGzipPayload(const unsigned char *data, int size, int *outOff,
                           int *outSize)
{
    if (size < 18 || !VrmIsGzip(data, size) || data[2] != 8) return false;
    int flg = data[3];
    int off = 10;
    if (flg & 0x04) { /* FEXTRA */
        if (off + 2 > size) return false;
        int xlen = data[off] | (data[off + 1] << 8);
        off += 2 + xlen;
    }
    if (flg & 0x08) { /* FNAME */ while (off < size && data[off++] != 0) {} }
    if (flg & 0x10) { /* FCOMMENT */ while (off < size && data[off++] != 0) {} }
    if (flg & 0x02) off += 2; /* FHCRC */
    if (off >= size) return false;
    *outOff = off;
    *outSize = size - off - 8;
    return *outSize > 0;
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
        int gzOff = 0, gzSize = 0;
        if (!VrmGzipPayload(data, size, &gzOff, &gzSize)) {
            MemFree(data);
            TraceLog(LOG_ERROR, "VRM: bloque gzip ilegible: %s", path);
            return false;
        }
        int decSize = 0;
        unsigned char *dec = (unsigned char *)DecompressData(data + gzOff, gzSize, &decSize);
        MemFree(data);
        if (dec == 0 || decSize <= 0) {
            if (dec != 0) MemFree(dec);
            TraceLog(LOG_ERROR, "VRM: fallo al descomprimir gzip: %s", path);
            return false;
        }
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
   gzip escribimos el GLB descomprimido a un temporal /tmp y cargamos por
   ruta; si el archivo ya es GLB plano, carga directa. */
static Model VrmLoadModel(const char *path)
{
    Model m = { 0 };
    int hdrSize = 0;
    unsigned char *hdr = (unsigned char *)LoadFileData(path, &hdrSize);
    if (hdr == 0 || hdrSize < 2) {
        if (hdr != 0) MemFree(hdr);
        TraceLog(LOG_ERROR, "VRM: no se pudo leer: %s", path);
        return m;
    }
    bool gz = VrmIsGzip(hdr, hdrSize);
    MemFree(hdr);
    if (!gz) {
        if (hdrSize >= 4) {
            unsigned char sig[4] = { 0 };
            int s2 = 0;
            unsigned char *d = (unsigned char *)LoadFileData(path, &s2);
            if (d != 0) {
                memcpy(sig, d, (size_t)(s2 >= 4 ? 4 : s2));
                MemFree(d);
            }
            if (memcmp(sig, "glTF", 4) != 0)
                TraceLog(LOG_WARNING, "VRM: el archivo no parece GLB ni gzip: %s", path);
        }
        return LoadModel(path);
    }
    int size = 0;
    unsigned char *data = 0;
    if (!VrmReadFileData(path, &data, &size, &gz) || data == 0) {
        TraceLog(LOG_ERROR, "VRM: fallo al descomprimir: %s", path);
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
    char tmpl[1024];
    snprintf(tmpl, sizeof(tmpl), "/tmp/1th_vrm_%s.glb", GetFileName(path));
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
        TraceLog(LOG_ERROR, "VRM: escritura incompleta del temporal %s", tmpl);
        return m;
    }
    m = LoadModel(tmpl);
    unlink(tmpl);
    return m;
}

#endif /* VRM_LOADER_H */
