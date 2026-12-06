/* tuning_rim_probe: verificacion C8 — TuningCycleWheels llega a los rines
   procedurales (sets 9..11) y se dibujan con el tinte y el shader del coche.
   usage: tuning_rim_probe <out.png> [setObjetivo] [wheel] */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "tuning_rim_probe.png";
    int target = (argc > 2) ? atoi(argv[2]) : 9;
    bool soloRueda = (argc > 3 && strcmp(argv[3], "wheel") == 0);
    InitWindow(960, 540, "tuning_rim_probe");

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);
    if (curSlot < 0) {
        printf("FALLO: sin coche cargado\n");
        return 1;
    }
    ModelSlot *s = &slots[curSlot];
    printf("coche %d ruedas=%d nombre set 9: %s | 10: %s | 11: %s\n",
           curSlot, s->wheelCount,
           TuningWheelName(9), TuningWheelName(10), TuningWheelName(11));

    for (int i = 0; i < target; i++)
        TuningCycleWheels(s);
    printf("wheelSet actual: %d (%s)\n", s->tuning.wheelSet,
           TuningWheelName(s->tuning.wheelSet));

    Camera3D cam = { 0 };
    if (soloRueda) {
        cam.position = (Vector3) { 1.1f, 0.8f, 1.4f };
        cam.target = (Vector3) { 0.0f, 0.0f, 0.0f };
    } else {
        cam.position = (Vector3) { 2.6f, 1.6f, 4.2f };
        cam.target = (Vector3) { 0.0f, 0.55f, 0.0f };
    }
    cam.up = (Vector3) { 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    BeginDrawing();
    ClearBackground((Color) { 40, 44, 52, 255 });
    BeginMode3D(cam);
    if (soloRueda) {
        rlScalef(2.0f, 2.0f, 2.0f);
        DrawModel(s->wheelM[0], (Vector3) { 0, 0, 0 }, 1.0f, WHITE);
    } else {
      rlPushMatrix();
      rlScalef(s->scale, s->scale, s->scale);
      ModelDrawBody(s, (Vector3) { s->ox, s->oy, s->oz }, WHITE);
      ModelDrawWheels(s, (Vector3) { s->ox, s->oy, s->oz }, 0.35f, 0.0f);
      TuningDraw(s);
      rlPopMatrix();
    }
    EndMode3D();
    DrawText(TextFormat("set %d: %s", s->tuning.wheelSet,
                        TuningWheelName(s->tuning.wheelSet)), 20, 20, 22, RAYWHITE);
    EndDrawing();

    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
    ModelUnloadAll(slots);
    CloseWindow();
    printf("ok %s\n", out);
    return 0;
}
