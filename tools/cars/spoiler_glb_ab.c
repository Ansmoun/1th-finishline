#define _POSIX_C_SOURCE 200809L
/* A/B de las variantes GLB nuevas del aleron (5..TUNING_SPOILER_COUNT),
 * patron de tools/cars/spoiler_ab.c. Uso:
 *   spoiler_glb_ab <coche_idx> <v1> <v2> ...   -> /tmp/spglb_<v>.png */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

static void Render(Camera3D cam, ModelSlot *sl, const char *path)
{
    Vector3 off = { sl->ox, sl->oy, sl->oz };
    BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
    rlScalef(sl->scale, sl->scale, sl->scale);
    ModelDrawBody(sl, off, WHITE);
    ModelDrawWheels(sl, off, 0.0f, 0.0f, 0.0f, 0.0f);
    TuningDraw(sl);
    EndMode3D(); EndDrawing();
    Image img = LoadImageFromScreen();
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);
}

int main(int argc, char **argv)
{
    if (argc < 3) { printf("usage: %s <coche_idx> <v1> <v2>...\n", argv[0]); return 1; }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "spoiler_glb_ab");
    UI_SetScale(1.0f);
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int car = atoi(argv[1]);
    if (!ModelLoadSlot(&slots[car], car)) { printf("FAIL coche %d\n", car); return 1; }
    ModelSlot *sl = &slots[car];

    Camera3D cam = { 0 };
    cam.position = (Vector3){ -3.8f, 2.0f, 4.8f };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 45.0f;

    for (int a = 2; a < argc; a++) {
        int v = atoi(argv[a]);
        while (sl->tuning.spoiler != v) TuningCycleSpoiler(sl);
        char path[128];
        snprintf(path, sizeof(path), "/tmp/spglb_%d.png", v);
        printf("variante=%d (%s) -> %s\n", v, TuningSpoilerName(v), path);
        Render(cam, sl, path);
    }
    printf("OK capturas\n");
    CloseWindow();
    return 0;
}
