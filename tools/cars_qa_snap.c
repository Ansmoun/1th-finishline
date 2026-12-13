/* QA visual de coches (reporte admin 2026-12-11): render 3/4 + lateral de
 * los coches reportados con bugs de texturas/luces/cristales. Uso:
 *   tools/build_harnesses.sh cars_qa_snap (o gcc directo) y
 *   ./build/cars_qa_snap [indice|-1=todos] -> /tmp/carsqa_<id>.png
 */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void Snap(const char *path, Camera3D cam, ModelSlot *sl)
{
    BeginDrawing();
    ClearBackground((Color){140, 160, 180, 255});
    BeginMode3D(cam);
    rlPushMatrix();
    rlRotatef(35.0f, 0.0f, 1.0f, 0.0f);
    ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
    ModelDrawWheels(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f, 0.0f, 0.0f);
    TuningDraw(sl);
    rlPopMatrix();
    EndMode3D();
    TakeScreenshot(path);
    EndDrawing();
}

int main(int argc, char **argv)
{
    int only = (argc > 1) ? atoi(argv[1]) : -1;
    InitWindow(960, 600, "cars_qa_snap");
    ModelSlot slots[MODEL_ARRAY_CAP];
    int cur = -1;
    ModelInitSlots(slots);
    for (int i = 0; i < MODEL_COUNT; i++) {
        if (only >= 0 && i != only) continue;
        if (!ModelLoadSlot(slots, i)) {
            printf("FALLO carga %d %s\n", i, ModelPathOf(i));
            continue;
        }
        /* sin unload entre coches: ModelFreeSlot es interno y los 16
           modelos caben en memoria del renderer software */
        Camera3D cam = { { 6.0f, 2.6f, 6.0f }, { 0.0f, 0.7f, 0.0f },
                         { 0, 1, 0 }, 45.0f, 0 };
        char path[256];
        const char *p = ModelPathOf(i);
        const char *base = p ? strrchr(p, '/') : NULL;
        base = base ? base + 1 : p;
        char id[64] = { 0 };
        snprintf(id, sizeof(id), "%s", base ? base : "?");
        char *dot = strrchr(id, '.');
        if (dot) *dot = '\0';
        snprintf(path, sizeof(path), "/tmp/carsqa_%s.png", id);
        Snap(path, cam, &slots[i]);
        printf("snap %d %s -> %s\n", i, id, path);
        fflush(stdout);
    }
    CloseWindow();
    printf("OK\n");
    return 0;
}
