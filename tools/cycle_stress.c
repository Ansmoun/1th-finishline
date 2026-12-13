/* Stress del selector de coches: cicla todos los slots con draw + unload
 * + reentrada, reproducion del double free del menu de seleccion. */
#include "raylib.h"
#include "model.h"

#include <stdio.h>

int main(void) {
    InitWindow(640, 360, "cycle_stress");
    ModelSlot slots[MODEL_ARRAY_CAP];
    int cur = -1;
    ModelInitSlots(slots);
    if (!ModelLoadPreferred(slots, &cur)) { printf("FALLO: carga preferente\n"); return 1; }
    printf("inicial: %d %s\n", cur, ModelPathOf(cur));
    for (int round = 0; round < 2; round++) {
        for (int step = 0; step < MODEL_COUNT * 2; step++) {
            ModelCycle(slots, &cur);
            if (cur < 0) break;
            if (slots[cur].loaded) {
                Camera3D cam = { { 4.6f, 2.1f, 4.6f }, { 0.0f, 0.55f, 0.0f }, { 0, 1, 0 }, 45.0f, 0 };
                BeginDrawing();
                ClearBackground((Color){26,26,32,255});
                BeginMode3D(cam);
                ModelSlot *sl = &slots[cur];
                ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
                ModelDrawWheels(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f, 0.0f, 0.0f);
                TuningDraw(sl);
                EndMode3D();
                EndDrawing();
            }
            printf("r%d paso%d: cur=%d %s\n", round, step, cur, ModelPathOf(cur));
        }
        for (int i = 0; i < MODEL_COUNT; i++) {
            if (!slots[i].loaded) continue;
            printf("DUMP slot %d %s meshes=%p m0.vboId=%p m0.vertices=%p\n",
                   i, (const char*)ModelPathOf(i),
                   (void*)slots[i].model.meshes,
                   (void*)slots[i].model.meshes[0].vboId,
                   (void*)slots[i].model.meshes[0].vertices);
        }
        fflush(stdout);
        ModelUnloadAll(slots);
        cur = -1;
        for (int i = 0; i < MODEL_COUNT; i++) slots[i].attempted = false;
        ModelLoadPreferred(slots, &cur);
        printf("r%d reentrada: cur=%d\n", round, cur);
    }
    ModelUnloadAll(slots);
    CloseWindow();
    printf("TODO OK sin crash\n");
    return 0;
}
