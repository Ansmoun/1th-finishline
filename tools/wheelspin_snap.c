/* QA giro de llantas: renderiza el coche desde vista 3/4 y de lado con
 * spin positivo, para verificar visualmente el sentido de rodadura
 * (queja admin: las llantas giran al reves de la marcha). */
#include "raylib.h"
#include "model.h"

#include <stdio.h>

static void Snap(const char *path, Camera3D cam, ModelSlot *sl, float spin)
{
    BeginDrawing();
    ClearBackground((Color){140, 160, 180, 255});
    BeginMode3D(cam);
    ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
    ModelDrawWheels(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, spin, 0.0f, 0.0f);
    EndMode3D();
    TakeScreenshot(path);
    EndDrawing();
}

int main(void)
{
    InitWindow(800, 500, "wheelspin_snap");
    ModelSlot slots[MODEL_ARRAY_CAP];
    int cur = -1;
    ModelInitSlots(slots);
    if (!ModelLoadPreferred(slots, &cur)) { printf("FALLO carga\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    printf("coche: %s\n", ModelPathOf(cur));

    Camera3D cam34 = { { 6.0f, 2.6f, 6.0f }, { 0.0f, 0.7f, 0.0f }, { 0, 1, 0 }, 45.0f, 0 };
    Camera3D camSide = { { 0.0f, 0.8f, 7.5f }, { 0.0f, 0.5f, 0.0f }, { 0, 1, 0 }, 40.0f, 0 };
    Snap("/tmp/spin_ref_34.png", cam34, sl, 0.0f);
    Snap("/tmp/spin_a_34.png", cam34, sl, 0.5f);
    Snap("/tmp/spin_b_34.png", cam34, sl, 1.0f);
    Snap("/tmp/spin_ref_side.png", camSide, sl, 0.0f);
    Snap("/tmp/spin_a_side.png", camSide, sl, 0.5f);
    Snap("/tmp/spin_b_side.png", camSide, sl, 1.0f);
    printf("OK\n");
    return 0;
}
