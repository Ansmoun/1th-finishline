#define _POSIX_C_SOURCE 200809L
/* A/B de las piezas GLB universales (bumpers/escapes/capos) montadas en
 * un coche, patron de tools/cars/spoiler_glb_ab.c. Uso:
 *   parts_ab <coche_idx> <kind:v> ...   con kind 0..3 (bumperF/bumperR/
 *   escape/capo) y v >= 1. Salida: /tmp/parts_ab_<kind>_<v>.png */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>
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

static void SetParts(ModelSlot *sl, int kind, int v)
{
    while (sl->tuning.bumperF != ((kind == 0) ? v : 0)) TuningCycleBumperF(sl);
    while (sl->tuning.bumperR != ((kind == 1) ? v : 0)) TuningCycleBumperR(sl);
    while (sl->tuning.escape   != ((kind == 2) ? v : 0)) TuningCycleEscape(sl);
    while (sl->tuning.capo     != ((kind == 3) ? v : 0)) TuningCycleCapo(sl);
}

int main(int argc, char **argv)
{
    if (argc < 3) { printf("usage: %s <coche_idx> <kind:v>...\n", argv[0]); return 1; }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "parts_ab");
    UI_SetScale(1.0f);
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int car = atoi(argv[1]);
    if (!ModelTryLoadRel(ModelPathOf(car), &slots[car].model)) {
        printf("FAIL coche %d\n", car);
        return 1;
    }
    ModelSlot *sl = &slots[car];
    sl->loaded = true;

    Camera3D cam = { 0 };
    cam.position = (Vector3){ -3.8f, 2.0f, 4.8f };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 45.0f;

    for (int a = 2; a < argc; a++) {
        int kind = 0, v = 0;
        if (sscanf(argv[a], "%d:%d", &kind, &v) != 2 || kind < 0 || kind > 4 || v < 0
            || (kind < 4 && v < 1)) {
            printf("arg invalido: %s\n", argv[a]);
            return 1;
        }
        if (kind == 4) {
            while (sl->tuning.bumperF) TuningCycleBumperF(sl);
            while (sl->tuning.bumperR) TuningCycleBumperR(sl);
            while (sl->tuning.escape) TuningCycleEscape(sl);
            while (sl->tuning.capo) TuningCycleCapo(sl);
        } else
            SetParts(sl, kind, v);
        char path[128];
        snprintf(path, sizeof(path), "/tmp/parts_ab_%d_%d.png", kind, v);
        printf("kind=%d (%s) v=%d -> %s\n", kind,
               (kind == 0) ? "bumperF" : (kind == 1) ? "bumperR"
               : (kind == 2) ? "escape" : (kind == 3) ? "capo" : "base",
               v, path);
        Render(cam, sl, path);
    }
    printf("OK capturas\n");
    CloseWindow();
    return 0;
}
