/* vrm_metrics — metricas de coste de los personajes VRM (A6, backlog #14 P0).
   Mide por archivo: tiempo de carga (gzip+parse), meshes, materiales,
   vertices, triangulos, huesos, texturas y memoria de texturas, draw calls
   estimados (un DrawModel emite 1 draw por mesh; el budget de draw calls es
   lo que el admin debe triar con GL real) y coste de animacion (clip idle:
   carga, bind, horneado de ModelAnimation y su memoria).
   Uso: vrm_metrics <a.vrm> [b.vrm ...]
   En sandbox RLSW los tiempos son CPU-only (sin subida a GPU); en la maquina
   del admin con GL real hay que re-correlo para el veredicto de #14. */
#define _POSIX_C_SOURCE 200809L

#include "raylib.h"
#include "anim_vrm.h"
#include "vrm_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double NowMs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static long TexBytesOf(const Model *m)
{
    long bytes = 0;
    for (int i = 0; i < m->materialCount; i++) {
        MaterialMap *maps = m->materials[i].maps;
        for (int k = 0; k < MATERIAL_MAP_DIFFUSE; k++) {
            if (maps[k].texture.id != 0 && maps[k].texture.width > 0)
                bytes += (long)maps[k].texture.width * maps[k].texture.height * 4;
        }
        if (maps[MATERIAL_MAP_DIFFUSE].texture.id != 0
            && maps[MATERIAL_MAP_DIFFUSE].texture.width > 0)
            bytes += (long)maps[MATERIAL_MAP_DIFFUSE].texture.width
                     * maps[MATERIAL_MAP_DIFFUSE].texture.height * 4;
    }
    return bytes;
}

static void MetricsOf(const char *path)
{
    double t0 = NowMs();
    Model m = VrmLoadModel(path);
    double loadMs = NowMs() - t0;
    if (m.meshCount == 0) {
        printf("RESULTADO %s FALLO_CARGA (%.1f ms)\n", path, loadMs);
        return;
    }
    int verts = 0, tris = 0;
    for (int i = 0; i < m.meshCount; i++) {
        verts += m.meshes[i].vertexCount;
        tris += m.meshes[i].triangleCount;
    }
    long texBytes = TexBytesOf(&m);
    int texCount = 0;
    for (int i = 0; i < m.materialCount; i++)
        if (m.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture.id != 0) texCount++;

    printf("RESULTADO %s\n", path);
    printf("  carga: %.1f ms | tam: %.2f MB | meshes: %d | materiales: %d\n",
           loadMs, (double)GetFileLength(path) / (1024.0 * 1024.0), m.meshCount,
           m.materialCount);
    printf("  verts: %d | tris: %d | huesos: %u | draw calls DrawModel: %d\n",
           verts, tris, m.skeleton.boneCount, m.meshCount);
    printf("  texturas: %d | memoria texturas aprox: %.1f MB\n", texCount,
           (double)texBytes / (1024.0 * 1024.0));

    if (FileExists("assets/animations/idle.anim")) {
        VrmClip clip;
        t0 = NowMs();
        bool ok = VrmClipLoad("assets/animations/idle.anim", &clip);
        double clipMs = NowMs() - t0;
        if (ok) {
            VrmPlayer player;
            t0 = NowMs();
            int mapped = VrmPlayerBind(&player, &clip, &m, NULL);
            double bindMs = NowMs() - t0;
            ModelAnimation anim;
            t0 = NowMs();
            bool baked = VrmPlayerBuildAnim(&player, &m, &anim);
            double bakeMs = NowMs() - t0;
            if (baked) {
                double animMB = (double)anim.keyframeCount
                                * (double)anim.boneCount
                                * (double)sizeof(Transform) / (1024.0 * 1024.0);
                printf("  anim idle: clip %.1f ms | bind %d huesos %.1f ms | "
                       "horneado %d frames %.1f ms | mem anim %.1f MB | "
                       "update/frame: %d transforms\n",
                       clipMs, mapped, bindMs, anim.keyframeCount, bakeMs,
                       animMB, anim.boneCount);
                VrmModelAnimUnload(&anim);
            } else {
                printf("  anim idle: horneado FALLO\n");
            }
            VrmClipUnload(&clip);
        } else {
            printf("  anim idle: clip ilegible\n");
        }
    }
    UnloadModel(m);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "uso: vrm_metrics <a.vrm> [b.vrm ...]\n");
        return 1;
    }
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(64, 64, "vrm_metrics");
    for (int i = 1; i < argc; i++) MetricsOf(argv[i]);
    CloseWindow();
    return 0;
}
