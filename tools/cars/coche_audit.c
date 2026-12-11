#define _POSIX_C_SOURCE 200809L
/* E1 (FEEDBACK): auditoria visual por coche. Patron de captura copiado de
 * tools/cars/paint_snap.c (ModelDrawBody + ModelDrawWheels +
 * LoadImageFromScreen). Por coche: carga por la ruta real del juego,
 * render de descarte (quirk RLSW primera carga, docs/TECNICAS.md 15.1),
 * recarga en array fresco y dos vistas (cuarto-delantero y trasera).
 * Imprime una linea AUD con el histograma de regiones, albedos de
 * cristal/interior y triangulos por region: el veredicto lo calcula
 * tools/cars/verifica_coches.py sobre esa linea + los PNG.
 *
 * usage: coche_audit <carIdx> <front.png> <rear.png> */
#include "raylib.h"
#include "garage.h"
#include "interior.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    if (argc < 4) {
        printf("usage: %s <carIdx> <front.png> <rear.png> [bottom.png]\n", argv[0]);
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "coche_audit");
    UI_SetScale(1.0f);
    remove("build/save.ini");
    SaveInit();
    AudioSysInit();

    int want = atoi(argv[1]);
    if (want < 0 || want >= MODEL_COUNT) { printf("FAIL idx\n"); return 1; }

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    if (!ModelLoadSlot(slots, want)) {
        printf("AUD %d %s FAIL carga\n", want, ModelPathOf(want));
        return 1;
    }

    /* recarga en array fresco: nuevos handles de textura, quirk RLSW 15.1 */
    ModelSlot slots2[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots2);
    if (!ModelLoadSlot(slots2, want)) {
        printf("AUD %d %s FAIL recarga\n", want, ModelPathOf(want));
        return 1;
    }
    ModelSlot *sl = &slots2[want];

    int hist[MODEL_REGION_COUNT] = { 0 };
    int tris[MODEL_REGION_COUNT] = { 0 };
    for (int i = 0; i < sl->meshRegionCount; i++) {
        int r = sl->meshRegion[i];
        hist[r]++;
        tris[r] += sl->model.meshes[i].triangleCount;
    }
    Color glassCol = { 0, 0, 0, 0 };
    Color intCol = { 0, 0, 0, 0 };
    int glassTex = 0, intTex = 0;
    for (int i = 0; i < sl->model.meshCount; i++) {
        int r = sl->meshRegion[i];
        int mi = sl->model.meshMaterial[i];
        Material *mm = &sl->model.materials[mi];
        Color c = mm->maps ? mm->maps[MATERIAL_MAP_ALBEDO].color
                           : (Color){ 0, 0, 0, 0 };
        if (r == MODEL_REGION_GLASS) {
            if (glassCol.a == 0) glassCol = c;
            if (mm->maps) glassTex |= (mm->maps[MATERIAL_MAP_ALBEDO].texture.id != 0);
        } else if (r == MODEL_REGION_INTERIOR) {
            if (intCol.a == 0) intCol = c;
            if (mm->maps) intTex |= (mm->maps[MATERIAL_MAP_ALBEDO].texture.id != 0);
        }
    }

    Camera3D cam = { 0 };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    Vector3 off = { sl->ox, sl->oy, sl->oz };

    cam.position = (Vector3){ 3.5f, 2.2f, 4.5f };
    Render(cam, sl, off, argv[2]);
    cam.position = (Vector3){ -4.5f, 2.0f, -4.0f };
    Render(cam, sl, off, argv[3]);
    if (argc > 4) {
        /* E1 "bajo": vista desde abajo; agujeros del bajo = fondo visible */
        cam.position = (Vector3){ 0.0f, -2.6f, 0.0f };
        cam.target = (Vector3){ 0.0f, 0.4f, 0.0f };
        cam.up = (Vector3){ 0.0f, 0.0f, -1.0f };
        Render(cam, sl, off, argv[4]);
    }

    printf("AUD %d %s body=%d int=%d glass=%d wheels=%d lights=%d meshes=%d "
           "trisInt=%d trisGlass=%d trisBody=%d intParam=%d "
           "glassCol=(%d,%d,%d,%d) glassTex=%d intCol=(%d,%d,%d,%d) intTex=%d\n",
           want, ModelPathOf(want),
           hist[MODEL_REGION_BODY], hist[MODEL_REGION_INTERIOR],
           hist[MODEL_REGION_GLASS], hist[MODEL_REGION_WHEELS],
           hist[MODEL_REGION_LIGHTS],
           sl->meshRegionCount,
           tris[MODEL_REGION_INTERIOR], tris[MODEL_REGION_GLASS],
           tris[MODEL_REGION_BODY], InteriorFalta(sl) ? 1 : 0,
           glassCol.r, glassCol.g, glassCol.b, glassCol.a, glassTex,
           intCol.r, intCol.g, intCol.b, intCol.a, intTex);
    CloseWindow();
    return 0;
}
