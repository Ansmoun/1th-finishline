/* Miniaturas de coches para las tarjetas del carrusel del selector.
 * Uso: tools/build_harnesses.sh carsthumbs y
 *   ./build/carsthumbs [indice|-1=todos] -> assets/cars/thumbs/<id>.png
 * Correr desde la raiz del repo (rutas relativas assets/).
 */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    int only = (argc > 1) ? atoi(argv[1]) : -1;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(288, 168, "carsthumbs");
    ModelSlot slots[MODEL_ARRAY_CAP];
    ModelInitSlots(slots);
    for (int i = 0; i < MODEL_COUNT; i++) {
        if (only >= 0 && i != only) continue;
        if (!ModelLoadSlot(slots, i)) {
            printf("FALLO carga %d %s\n", i, ModelPathOf(i));
            continue;
        }
        const char *p = ModelPathOf(i);
        const char *base = p ? strrchr(p, '/') : NULL;
        base = base ? base + 1 : p;
        char id[64] = { 0 };
        snprintf(id, sizeof(id), "%s", base ? base : "?");
        char *dot = strrchr(id, '.');
        if (dot) *dot = '\0';

        ModelSlot *sl = &slots[i];
        BeginDrawing();
        ClearBackground((Color){ 26, 26, 32, 255 });
        Camera3D cam = { { 3.5f, 1.5f, 3.5f }, { 0.0f, 0.42f, 0.0f },
                         { 0, 1, 0 }, 45.0f, 0 };
        BeginMode3D(cam);
        rlPushMatrix();
        rlTranslatef(0.0f, 0.55f, 0.0f);
        rlRotatef(32.0f, 0.0f, 1.0f, 0.0f);
        rlScalef(sl->scale, sl->scale, sl->scale);
        ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
        ModelDrawWheels(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f, 0.0f, 0.0f);
        TuningDraw(sl);
        rlPopMatrix();
        EndMode3D();
        EndDrawing();

        char path[256];
        snprintf(path, sizeof(path), "assets/cars/thumbs/%s.png", id);
        TakeScreenshot(path);
        printf("thumb %d %s -> %s\n", i, id, path);
        fflush(stdout);
    }
    CloseWindow();
    printf("OK\n");
    return 0;
}
