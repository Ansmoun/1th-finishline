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
#include <string.h>

static bool VrmIsGzip(const unsigned char *data, int size)
{
    return (size >= 2 && data[0] == 0x1f && data[1] == 0x8b);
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
        int decSize = 0;
        unsigned char *dec = (unsigned char *)DecompressData(data, size, &decSize);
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

/* Carga un .vrm (gzip o GLB plano) como Model de raylib. */
static Model VrmLoadModel(const char *path)
{
    Model m = { 0 };
    unsigned char *data = 0;
    int size = 0;
    bool wasGzip = false;
    if (!VrmReadFileData(path, &data, &size, &wasGzip)) {
        TraceLog(LOG_ERROR, "VRM: no se pudo leer: %s", path);
        return m;
    }
    if (!VrmIsGzip((const unsigned char *)data, size) &&
        !(size >= 4 && memcmp(data, "glTF", 4) == 0)) {
        TraceLog(LOG_WARNING, "VRM: el archivo no parece GLB ni gzip: %s", path);
    }
    m = LoadModelFromMemory(".glb", data, size);
    MemFree(data);
    return m;
}

#endif /* VRM_LOADER_H */
