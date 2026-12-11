#define _POSIX_C_SOURCE 200809L
/* B2 A/B: vinilo visible en garage (vista lateral) Y carrera (vista
 * persecucion, replica la pila de DrawCarSlot de main.c). El vinilo se
 * aplica por la ruta real de persistencia: SaveSetCarVinyl + VinylRestore
 * (la misma que usa LoadSlotModel al arrancar). Patron de captura
 * copiado de tools/cars/wheeltest.c. */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"
#include "vinyl.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <string.h>

/* Celda UV mas densa del mesh de carroceria por nombre de material
 * (ModelBodyMeshNamed): el atlas del GLB tiene zonas vacias y un decal
 * a ciegas (o sobre el interior, que era el mesh mayor en evo9) cae
 * fuera de la textura visible. Patron de tools/cars/vinyl_snap.c. */
static void DensaUV(ModelSlot *sl, const char *carId, float *ux, float *uy)
{
    int best = ModelBodyMeshNamed(carId, &sl->model);
    int bestVerts = (best >= 0) ? sl->model.meshes[best].vertexCount : 0;
    printf("mesh carroceria (por nombre): %d (%d verts)\n", best, bestVerts);
    *ux = 0.5f; *uy = 0.5f;
    if (best < 0 || !sl->model.meshes[best].texcoords) return;
    Mesh *bm = &sl->model.meshes[best];
    int bins[16][16];
    memset(bins, 0, sizeof(bins));
    for (int i = 0; i < bm->vertexCount; i++) {
        int bu = (int)(bm->texcoords[2 * i] * 16.0f);
        int bv = (int)(bm->texcoords[2 * i + 1] * 16.0f);
        if (bu >= 0 && bu < 16 && bv >= 0 && bv < 16) bins[bv][bu]++;
    }
    int mx = 0, bx = 8, by = 8;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            if (bins[y][x] > mx) { mx = bins[y][x]; bx = x; by = y; }
    *ux = (bx + 0.5f) / 16.0f;
    *uy = (by + 0.5f) / 16.0f;
    printf("celda UV densa: (%.3f, %.3f) verts=%d\n", *ux, *uy, bestVerts);
}

static void Render(Camera3D cam, ModelSlot *sl, const char *path)
{
    Vector3 off = { sl->ox, sl->oy, sl->oz };
    BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
    rlScalef(sl->scale, sl->scale, sl->scale);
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
        printf("usage: %s <garageA> <garageB> <carreraA> <carreraB>\n", argv[0]);
        return 1;
    }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(640, 480, "vinyl_ab");
    UI_SetScale(1.0f);
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int cur = -1;
    ModelLoadPreferred(slots, &cur);
    if (cur < 0 || !slots[cur].loaded) { printf("FAIL sin coche\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    const char *carId = ModelPathOf(cur);
    printf("cur=%d carId=%s\n", cur, carId);

    Camera3D camGarage = { 0 };
    camGarage.position = (Vector3){ 3.5f, 1.4f, 4.5f };
    camGarage.target = (Vector3){ 0.0f, 0.55f, 0.0f };
    camGarage.up = (Vector3){ 0, 1, 0 };
    camGarage.fovy = 45.0f;
    Camera3D camCarrera = { 0 };
    camCarrera.position = (Vector3){ 0.0f, 2.2f, -7.5f };
    camCarrera.target = (Vector3){ 0.0f, 0.7f, 0.0f };
    camCarrera.up = (Vector3){ 0, 1, 0 };
    camCarrera.fovy = 55.0f;

    Render(camGarage, sl, argv[1]);
    Render(camCarrera, sl, argv[3]);

    if (VinylCount() <= 0 && !VinylScan()) { printf("FAIL sin vinilos\n"); return 1; }
    float ux, uy;
    DensaUV(sl, carId, &ux, &uy);
    VinylAddLayer(&sl->vinyl, 0);
    sl->vinyl.lay[0].x = ux;
    sl->vinyl.lay[0].y = uy;
    sl->vinyl.lay[0].scale = 0.30f;
    char packed[640];
    VinylPackLayers(&sl->vinyl, packed, (int)sizeof(packed));
    SaveSetCarVinylLayers(carId, packed);
    VinylRestore(&sl->vinyl, &sl->model, carId);
    printf("vinilo: capas=%d decal0=%d bodyMat=%d hint=%d\n", sl->vinyl.layCount,
           sl->vinyl.layCount > 0 ? sl->vinyl.lay[0].decal : -1,
           sl->vinyl.bodyMat, sl->vinyl.bodyMeshHint);
    if (sl->vinyl.layCount <= 0 || sl->vinyl.lay[0].decal < 0)
        { printf("FAIL vinilo no restaurado\n"); return 1; }
    if (sl->vinyl.hasBase && sl->vinyl.hasCanvas) {
        int n = GetPixelDataSize(sl->vinyl.canvas.width, sl->vinyl.canvas.height,
                                 sl->vinyl.canvas.format);
        int dif = 0;
        unsigned char *a = (unsigned char *)sl->vinyl.base.data;
        unsigned char *b = (unsigned char *)sl->vinyl.canvas.data;
        for (int i = 0; i < n; i++) if (a[i] != b[i]) dif++;
        printf("canvas vs base: %d/%d bytes difieren\n", dif, n);
        Texture2D *tex = &sl->model.materials[sl->vinyl.bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
        Image rb = LoadImageFromTexture(*tex);
        if (rb.data != NULL) {
            int nr = GetPixelDataSize(rb.width, rb.height, rb.format);
            int difr = (nr == n) ? 0 : -1;
            unsigned char *r = (unsigned char *)rb.data;
            unsigned char *c = (unsigned char *)sl->vinyl.canvas.data;
            for (int i = 0; difr >= 0 && i < n; i++) if (r[i] != c[i]) difr++;
            printf("readback textura vs canvas: %d difieren (bytes=%d)\n", difr, nr);
            UnloadImage(rb);
        } else printf("readback: sin datos\n");
    } else printf("sin base/canvas\n");

    Render(camGarage, sl, argv[2]);
    Render(camCarrera, sl, argv[4]);
    printf("OK capturas\n");
    CloseWindow();
    return 0;
}
