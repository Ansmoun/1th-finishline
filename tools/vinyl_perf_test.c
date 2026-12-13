/* Hito 7 (c): frame time del editor de vinilos A/B.
 * Mide ms por VinylBake en la ruta del DRAG (mover capa): ese es el
 * coste por frame del editor cuando el vinilo "va entrecortado".
 * usage: vinyl_perf_test [nBakes] */
#include "raylib.h"
#include "model.h"
#include "vinyl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const char *ModelPathOf(int i);

static double NowMs(void)
{
    return (double)GetTime() * 1000.0;
}

int main(int argc, char **argv)
{
    int n = (argc > 1) ? atoi(argv[1]) : 60;
    InitWindow(320, 180, "vinyl_perf_test");
    const char *path = (argc > 2) ? argv[2] : "assets/cars/s15_toon.glb";
    Model model = LoadModel(path);
    if (model.meshCount == 0) { printf("FAIL: modelo no cargo\n"); return 1; }

    VinylState v;
    VinylInit(&v);
    if (!VinylEnsureBase(&v, &model)) {
        printf("FAIL: base del vinilo no disponible\n");
        return 1;
    }
    if (VinylAddLayer(&v, 0) && v.layCount > 0) {
        v.lay[0].scale = 0.35f;
        v.lay[0].x = 0.5f;
        v.lay[0].y = 0.5f;
    }

    /* calentamiento (texturas, shaders, dominantes) */
    VinylBake(&v, &model);

    /* A/B del drag: cada "frame" mueve la capa (como el arrastre del
     * raton) y hornea; medimos ms medio por frame horneado */
    double t0 = NowMs();
    for (int i = 0; i < n; i++) {
        v.lay[0].x = 0.3f + 0.4f * (float)(i % 16) / 15.0f;
        VinylBake(&v, &model);
    }
    double dragMs = (NowMs() - t0) / (double)n;

    /* Escenario GL real: la textura ya verificada (UpdateTexture llega
       al sampler) — el coste del drag en la build de escritorio. */
    v.uploadVerified = 1;
    t0 = NowMs();
    for (int i = 0; i < n; i++) {
        v.lay[0].x = 0.3f + 0.4f * (float)(i % 16) / 15.0f;
        VinylBake(&v, &model);
    }
    double glMs = (NowMs() - t0) / (double)n;

    printf("VINYL_PERF bake_drag_ms=%.3f gl_upload_ms=%.3f (n=%d, canvas %dx%d)\n",
           dragMs, glMs, n, v.canvas.width, v.canvas.height);
    printf("%s\n", glMs < 8.0 ? "VINYL_PERF OK (<8 ms por frame en GL)"
                              : "VINYL_PERF LENTO (>8 ms por frame en GL)");
    VinylUnload(&v);
    UnloadModel(model);
    CloseWindow();
    return 0;
}
