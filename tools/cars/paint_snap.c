#define _POSIX_C_SOURCE 200809L
/* B1 A/B: pintura solo carroceria. Patron de captura copiado de
 * tools/cars/wheeltest.c (ModelDrawBody + ModelDrawWheels +
 * LoadImageFromScreen). Salidas: original, cuerpo pintado, interior
 * pintado y recarga (persistencia via PaintRestoreSlot). */
#include "raylib.h"
#include "garage.h"
#include "model.h"
#include "paint.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

extern void SaveResetForTest(void);

static void Render(Camera3D cam, ModelSlot *sl, Vector3 off, const char *path)
{
    BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
    ModelDrawBody(sl, off, WHITE);
    ModelDrawWheels(sl, off, 0.0f, 0.0f);
    EndMode3D(); EndDrawing();
    Image img = LoadImageFromScreen();
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);
}

int main(int argc, char **argv)
{
    if (argc < 5) {
        printf("usage: %s <orig> <body> <interior> <reload> [carIdx]\n", argv[0]);
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "paint_snap");
    UI_SetScale(1.0f);
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int cur = -1;
    ModelLoadPreferred(slots, &cur);
    /* Criterio B1: 2 coches de prueba; argv[5] fuerza el coche (loop de
       verificacion: correr una vez por coche). */
    int want = (argc > 5) ? atoi(argv[5]) : -1;
    if (want >= 0 && want < MODEL_COUNT) {
        ModelUnloadAll(slots);
        ModelInitSlots(slots);
        if (!ModelTryLoadRel(ModelPathOf(want), &slots[want].model)) {
            printf("FAIL carga %s\n", ModelPathOf(want));
            return 1;
        }
        slots[want].loaded = true;
        cur = want;
    }
    if (cur < 0 || !slots[cur].loaded) { printf("FAIL sin coche\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    const char *carId = ModelPathOf(cur);
    printf("cur=%d carId=%s\n", cur, carId);

    Camera3D cam = { 0 };
    cam.position = (Vector3){ 3.5f, 2.2f, 4.5f };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    Vector3 off = { sl->ox, sl->oy, sl->oz };

    Render(cam, sl, off, argv[1]);

    PaintApply(cur, 0, 1);
    Render(cam, sl, off, argv[2]);

    PaintApply(cur, 0, 0);
    PaintApply(cur, 1, 2);
    Render(cam, sl, off, argv[3]);

    /* persistencia: guardar, resetear save en memoria, recargar por la
       ruta real y volver a renderizar */
    SaveSetCarPaint(carId, 0, 1);
    SavePersist();
    SaveResetForTest();
    SaveInit();
    ModelSlot slots2[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots2);
    int cur2 = -1;
    ModelLoadPreferred(slots2, &cur2);
    if (cur2 < 0 || !slots2[cur2].loaded) { printf("FAIL recarga\n"); return 1; }
    ModelSlot *sl2 = &slots2[cur2];
    Vector3 off2 = { sl2->ox, sl2->oy, sl2->oz };
    printf("reload: tintName=%s regionTouched0=%d paintBody=%d\n",
           sl2->tintName, sl2->regionTouched[0], SaveGetCarPaint(carId, 0));
    Render(cam, sl2, off2, argv[4]);
    CloseWindow();
    return 0;
}
