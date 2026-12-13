#define _POSIX_C_SOURCE 200809L
/* B3 A/B: rin original (wheelSet 0) vs rin aplicado con TuningApplyWheelSet
   (la API que usa el garage). Patron de captura copiado de tools/cars/wheeltest.c
   (ModelDrawBody + ModelDrawWheels + LoadImageFromScreen). */
#include "raylib.h"
#include "garage.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

static void Render(Camera3D cam, ModelSlot *sl, Vector3 off, const char *path)
{
    BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
    ModelDrawBody(sl, off, WHITE);
    ModelDrawWheels(sl, off, 0.0f, 0.0f, 0.0f, 0.0f);
    EndMode3D(); EndDrawing();
    Image img = LoadImageFromScreen();
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);
}

int main(int argc, char **argv)
{
    /* 4 salidas: garage A/B + carrera A/B (camara de persecucion trasera,
       criterio B3: "cambiar de rin se ve en el coche en garage y en
carrera"). */
    if (argc < 5) { printf("usage: %s <garA> <garB> <carA> <carB>\n", argv[0]); return 1; }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "rin_ab");
    UI_SetScale(1.0f);
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_ARRAY_CAP] = { 0 };
    ModelInitSlots(slots);
    int cur = -1;
    ModelLoadPreferred(slots, &cur);
    if (cur < 0 || !slots[cur].loaded) { printf("FAIL sin coche\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    printf("cur=%d loaded=%d hasWheels=%d wheelCount=%d origSaved=%d\n",
           cur, sl->loaded, sl->hasWheels, sl->wheelCount, sl->wheelOrigSaved);

    Camera3D cam = { 0 };
    cam.position = (Vector3){ 3.5f, 2.2f, 4.5f };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    Vector3 off = { sl->ox, sl->oy, sl->oz };

    int okA = TuningApplyWheelSet(sl, 0);
    Render(cam, sl, off, argv[1]);
    int okB = TuningApplyWheelSet(sl, 2);
    Render(cam, sl, off, argv[2]);

    Camera3D chase = { 0 };
    chase.position = (Vector3){ off.x + 5.5f, off.y + 2.6f, off.z - 7.5f };
    chase.target = (Vector3){ off.x, off.y + 0.5f, off.z + 1.0f };
    chase.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    chase.fovy = 50.0f;
    TuningApplyWheelSet(sl, 0);
    Render(chase, sl, off, argv[3]);
    TuningApplyWheelSet(sl, 2);
    Render(chase, sl, off, argv[4]);
    printf("okA=%d okB=%d setFinal=%d\n", okA, okB, sl->tuning.wheelSet);
    CloseWindow();
    return (okA && okB) ? 0 : 1;
}
