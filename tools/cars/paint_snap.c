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

static void DumpMeshes(const ModelSlot *sl, const char *tag)
{
    if (getenv("PAINT_SNAP_DEBUG") == NULL) return;
    for (int i = 0; i < sl->model.meshCount; i++) {
        int mi = sl->model.meshMaterial[i];
        Material *mm = &sl->model.materials[mi];
        int reg = (sl->meshRegion && i < sl->meshRegionCount)
                      ? sl->meshRegion[i] : -1;
        Color c = mm->maps ? mm->maps[MATERIAL_MAP_ALBEDO].color
                           : (Color){0,0,0,0};
        printf("%s mesh %d: reg=%d mat=%d tex=%u col=(%d,%d,%d,%d) tris=%d\n",
               tag, i, reg, mi,
               mm->maps ? mm->maps[MATERIAL_MAP_ALBEDO].texture.id : 0,
               c.r, c.g, c.b, c.a, sl->model.meshes[i].triangleCount);
    }
}

extern void SaveResetForTest(void);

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
    if (argc < 5) {
        printf("usage: %s <orig> <body> <interior> <reload> [carIdx]\n", argv[0]);
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "paint_snap");
    UI_SetScale(1.0f);
    /* save determinista: sin esto, el paintbody=1 persistido por una run
       anterior hace que 'original' ya salga pintado (diff 0 falso). */
    remove("build/save.ini");
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int cur = -1;
    /* Criterio B1: 2 coches de prueba; argv[5] fuerza el coche (loop de
       verificacion: correr una vez por coche). Carga en array fresco y
       por la ruta real: ModelUnloadAll+recarga en el mismo proceso deja
       IDs de textura estancos en RLSW (cristal magenta). */
    int want = (argc > 5) ? atoi(argv[5]) : -1;
    if (want >= 0 && want < MODEL_COUNT) {
        if (!ModelLoadSlot(slots, want)) {
            printf("FAIL carga %s\n", ModelPathOf(want));
            return 1;
        }
        cur = want;
    } else {
        ModelLoadPreferred(slots, &cur);
    }
    if (cur < 0 || !slots[cur].loaded) { printf("FAIL sin coche\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    const char *carId = ModelPathOf(cur);
    printf("cur=%d carId=%s\n", cur, carId);
    DumpMeshes(sl, "load1");
    if (sl->meshRegion != NULL) {
        int hist[MODEL_REGION_COUNT] = { 0 };
        for (int i = 0; i < sl->meshRegionCount; i++) hist[sl->meshRegion[i]]++;
        printf("regiones: body=%d interior=%d glass=%d wheels=%d (meshes=%d)\n",
               hist[MODEL_REGION_BODY], hist[MODEL_REGION_INTERIOR],
               hist[MODEL_REGION_GLASS], hist[MODEL_REGION_WHEELS],
               sl->meshRegionCount);
    }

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
    /* LoadSlotModel NO es idempotente (ApplyTint del 2o pase bakea el tint
       en los albedo de todas las mallas texturizadas): si forzamos coche,
       cargar SOLO ese slot, nunca preferente + forzado encima. */
    if (want >= 0 && want < MODEL_COUNT) {
        if (!ModelLoadSlot(slots2, want)) {
            printf("FAIL recarga %s\n", ModelPathOf(want));
            return 1;
        }
        cur2 = want;
    } else {
        ModelLoadPreferred(slots2, &cur2);
    }
    if (cur2 < 0 || !slots2[cur2].loaded) { printf("FAIL recarga\n"); return 1; }
    ModelSlot *sl2 = &slots2[cur2];
    DumpMeshes(sl2, "load2");
    Vector3 off2 = { sl2->ox, sl2->oy, sl2->oz };
    printf("reload: tintName=%s regionTouched0=%d paintBody=%d\n",
           sl2->tintName, sl2->regionTouched[0], SaveGetCarPaint(carId, 0));
    Render(cam, sl2, off2, argv[4]);
    CloseWindow();
    return 0;
}
