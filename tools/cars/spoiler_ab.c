#define _POSIX_C_SOURCE 200809L
/* B4 A/B: estados del aleron (oem/ducktail/GT/biplano) por la ruta real
 * (TuningCycleSpoiler + TuningDraw, patron de captura de wheeltest).
 * Uso: spoiler_ab <out0> <out1> <out2> <out3> */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>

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
    if (argc < 6) { printf("usage: %s <oem> <ducktail> <gt> <biplano> <lip>\n", argv[0]); return 1; }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "spoiler_ab");
    UI_SetScale(1.0f);
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int cur = -1;
    if (!ModelLoadPreferred(slots, &cur)) { printf("FAIL sin coche\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    printf("cur=%d spoiler0=%d\n", cur, sl->tuning.spoiler);

    Camera3D cam = { 0 };
    cam.position = (Vector3){ -3.8f, 2.0f, 4.8f };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 45.0f;

    for (int s = 0; s <= 4; s++) {
        while (sl->tuning.spoiler != s) TuningCycleSpoiler(sl);
        printf("estado=%d (%s)\n", sl->tuning.spoiler, TuningSpoilerName(sl->tuning.spoiler));
        Render(cam, sl, argv[s + 1]);
    }
    printf("OK capturas\n");
    CloseWindow();
    return 0;
}
