/* vrm_bench - A6 (#14): medida de coste de render por frame con 0..N
   personajes VRM simultaneos (presupuesto de carrera). Renderiza cada
   configuracion 120 frames y reporta ms/frame medio y pico.
   Uso: vrm_bench <a.vrm> [b.vrm ...]
   Coste por modelo conocido via vrm_metrics; aqui se mide el EFECTO
   agregado en el frame (draw calls por personaje). */
#include "raylib.h"
#include "vrm_loader.h"
#include <stdio.h>

#define FRAMES 120
#define MAXM 4

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "uso: vrm_bench <a.vrm> [b.vrm ...]\n");
        return 1;
    }
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "vrm_bench");

    Model models[MAXM] = { 0 };
    int loaded = 0;
    Camera3D cam = { { 0.0f, 1.4f, 2.6f }, { 0.0f, 1.0f, 0.0f },
                     { 0.0f, 1.0f, 0.0f }, 45.0f, 0 };
    for (int i = 1; i < argc && loaded < MAXM; i++) {
        Model m = VrmLoadModel(argv[i]);
        if (m.meshCount > 0) models[loaded++] = m;
        else printf("no cargo: %s\n", argv[i]);
    }
    printf("modelos cargados: %d\n", loaded);
    if (loaded == 0) { CloseWindow(); return 1; }

    for (int n = 0; n <= loaded; n++) {
        float sum = 0.0f, peak = 0.0f;
        for (int f = 0; f < FRAMES; f++) {
            double t0 = GetTime();
            BeginDrawing();
            ClearBackground(GRAY);
            BeginMode3D(cam);
            for (int i = 0; i < n; i++)
                DrawModel(models[i], (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
            EndMode3D();
            EndDrawing();
            double dt = (GetTime() - t0) * 1000.0;
            sum += (float)dt;
            if (dt > peak) peak = dt;
        }
        printf("n=%d  medio %.2f ms/frame  pico %.2f ms/frame\n",
               n, sum / FRAMES, peak);
    }

    for (int i = 0; i < loaded; i++) UnloadModel(models[i]);
    CloseWindow();
    return 0;
}
