#define _POSIX_C_SOURCE 200809L
/* Sonda: ruta nueva de pintura inteligente (PaintBodySet 2 tonos).
 * 1) carga evo9, render original
 * 2) PaintBodySet(cur,0,1) -> render tono 1
 * 3) PaintBodySet(cur,1,2) -> render tono 1+2
 * 4) stats del canvas vs base (bytes distintos) y readback de la textura GPU
 */
#include "raylib.h"
#include "model.h"
#include "paint.h"
#include "vinyl.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

extern void SaveResetForTest(void);

static Image Render(Camera3D cam, ModelSlot *sl, Vector3 off, const char *path)
{
    BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
    ModelDrawBody(sl, off, WHITE);
    ModelDrawWheels(sl, off, 0.0f, 0.0f, 0.0f, 0.0f);
    EndMode3D(); EndDrawing();
    Image img = LoadImageFromScreen();
    ImageFlipVertical(&img);
    ExportImage(img, path);
    return img;
}

static int DiffBytes(const unsigned char *a, const unsigned char *b, int n)
{
    int d = 0;
    for (int i = 0; i < n; i++) if (a[i] != b[i]) d++;
    return d;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "paint_probe");
    UI_SetScale(1.0f);
    remove("build/save.ini");
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    if (!ModelLoadSlot(slots, 0)) { printf("FAIL carga\n"); return 1; }
    ModelSlot *sl = &slots[0];
    Vector3 off = { sl->ox, sl->oy, sl->oz };
    Camera3D cam = { (Vector3){ 3.5f, 2.2f, 4.5f }, (Vector3){ 0.0f, 0.6f, 0.0f },
                     (Vector3){ 0, 1, 0 }, 45.0f, 0 };

    VinylState *v = &sl->vinyl;
    printf("vinyl: hasBase=%d bodyMat=%d paint=(%d,%d)\n",
           v->hasBase, v->bodyMat, v->paintIdx[0], v->paintIdx[1]);

    Image o = Render(cam, sl, off, "/tmp/psnap/p0.png");

    PaintBodySet(0, 0, 1);   /* rojo carrera como tono 1 */
    printf("tras PaintBodySet1: paint=(%d,%d) tintName=%s hasCanvas=%d\n",
           v->paintIdx[0], v->paintIdx[1], sl->tintName, v->hasCanvas);
    Image b = Render(cam, sl, off, "/tmp/psnap/p1.png");

    if (v->hasCanvas && v->hasBase) {
        int n = GetPixelDataSize(v->canvas.width, v->canvas.height, v->canvas.format);
        int dif = DiffBytes((const unsigned char *)v->base.data,
                            (const unsigned char *)v->canvas.data, n);
        printf("canvas vs base: %d/%d bytes difieren\n", dif, n);
        Color d1 = {0}, d2 = {0};
        PaintDominant(&v->base, &d1, &d2);
        printf("dominantes: d1=(%d,%d,%d) d2=(%d,%d,%d)\n",
               d1.r, d1.g, d1.b, d2.r, d2.g, d2.b);
    }

    PaintBodySet(0, 1, 2);   /* azul medianoche como tono 2 */
    Image c = Render(cam, sl, off, "/tmp/psnap/p2.png");

    /* readback de la textura GPU tras la composicion */
    Texture2D *tex = &sl->model.materials[v->bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
    Image rb = LoadImageFromTexture(*tex);
    int n2 = GetPixelDataSize(rb.width, rb.height, rb.format);
    int dif2 = DiffBytes((const unsigned char *)v->canvas.data,
                         (const unsigned char *)rb.data, n2);
    printf("gpu readback vs canvas: %d/%d bytes difieren\n", dif2, n2);
    UnloadImage(rb);

    /* diff entre renders */
    int w = o.width, h = o.height;
    ImageFormat(&o, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageFormat(&b, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageFormat(&c, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int d1 = DiffBytes((const unsigned char *)o.data, (const unsigned char *)b.data, w*h*4);
    int d2 = DiffBytes((const unsigned char *)b.data, (const unsigned char *)c.data, w*h*4);
    printf("render: orig vs tono1 %d/%d px-bytes difieren; tono1 vs tono1+2 %d\n",
           d1, w*h*4, d2);
    return 0;
}
