/* vinyl_snap - verificacion del sistema de vinilos (M3).
   Genera un PNG de prueba con alpha, lo hornea sobre el albedo del body del
   ae86 y captura 4 estados: base, decal centrado, decal transformado, y
   restauracion (decal = ninguno). Uso:
     ./vinyl_snap assets/cars/evo9h_toon.glb /tmp/vinyls /tmp/vinylsnap
*/
#define _GNU_SOURCE
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include "model.h"
#include "vinyl.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static ModelSlot g_slot;
static Camera3D g_cam;

static void Frame(const char *snapName)
{
    BeginDrawing();
    ClearBackground((Color){ 24, 24, 30, 255 });
    BeginMode3D(g_cam);
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 24, 24 }, (Color){ 26, 26, 32, 255 });
    DrawGrid(24, 1.0f);
    rlPushMatrix();
    rlTranslatef(0.0f, 0.55f, 0.0f);
    rlRotatef(35.0f, 0.0f, 1.0f, 0.0f);
    rlScalef(g_slot.scale, g_slot.scale, g_slot.scale);
    ModelDrawBody(&g_slot, (Vector3){ g_slot.ox, g_slot.oy, g_slot.oz }, WHITE);
    ModelDrawWheels(&g_slot, (Vector3){ g_slot.ox, g_slot.oy, g_slot.oz }, 0.0f, 0.0f, 0.0f, 0.0f);
    TuningDraw(&g_slot);
    rlPopMatrix();
    EndMode3D();
    TakeScreenshot(snapName);
    EndDrawing();
}

int main(int argc, char **argv)
{
    const char *modelPath = (argc > 1) ? argv[1] : "assets/cars/evo9h_toon.glb";
    const char *decalDir  = (argc > 2) ? argv[2] : "/tmp/vinyls";

    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 620, "vinyl_snap");
    SetTargetFPS(30);

    /* decal de prueba: rombo bicolor con alpha en las esquinas */
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "mkdir -p '%s'", decalDir);
    if (system(cmd) != 0) {
        TraceLog(LOG_ERROR, "vinyl_snap: no se pudo crear %s", decalDir);
        CloseWindow();
        return 1;
    }
    Image dec = GenImageColor(256, 256, BLANK);
    for (int y = 0; y < 256; y++)
        for (int x = 0; x < 256; x++) {
            int d = abs(x - 128) + abs(y - 128);
            if (d < 110) {
                Color c = (x + y < 256) ? (Color){ 230, 40, 40, 255 }
                                        : (Color){ 40, 90, 230, 255 };
                if (d > 90) c = (Color){ 250, 240, 60, 255 };
                ImageDrawPixel(&dec, x, y, c);
            }
        }
    snprintf(cmd, sizeof(cmd), "%s/test_decal.png", decalDir);
    ExportImage(dec, cmd);
    UnloadImage(dec);

    setenv("VINYL_DIR", decalDir, 1);
    if (!VinylScan()) {
        TraceLog(LOG_ERROR, "vinyl_snap: no se encontro el decal de prueba");
        CloseWindow();
        return 1;
    }
    printf("decales: %d en %s\n", VinylCount(), VinylDir());

    memset(&g_slot, 0, sizeof(g_slot));
    VinylInit(&g_slot.vinyl);
    if (!ModelTryLoadRel(modelPath, &g_slot.model) || g_slot.model.meshCount == 0) {
        TraceLog(LOG_ERROR, "vinyl_snap: no cargo %s", modelPath);
        CloseWindow();
        return 1;
    }
    g_slot.loaded = true;
    ModelSplitWheels(&g_slot);
    BoundingBox bb = GetModelBoundingBox(g_slot.model);
    float dx = bb.max.x - bb.min.x, dy = bb.max.y - bb.min.y,
          dz = bb.max.z - bb.min.z;
    float dim = fmaxf(dx, fmaxf(dy, dz));
    g_slot.scale = (dim > 0.001f) ? 4.4f / dim : 1.5f;
    g_slot.ox = -0.5f * (bb.min.x + bb.max.x);
    g_slot.oz = -0.5f * (bb.min.z + bb.max.z);
    g_slot.oy = -bb.min.y - 0.5f / g_slot.scale;
    printf("bbox dim %.2f esc %.3f\n", dim, g_slot.scale);
    for (int i = 0; i < g_slot.model.meshCount; i++) {
        int mi = g_slot.model.meshMaterial[i];
        Texture2D t = g_slot.model.materials[mi].maps[MATERIAL_MAP_ALBEDO].texture;
        printf("mesh %2d: verts=%5d mat=%2d texid=%u %dx%d fmt=%d\n", i,
               g_slot.model.meshes[i].vertexCount, mi, t.id, t.width, t.height,
               t.format);
    }
    printf("materials: %d\n", g_slot.model.materialCount);

    g_cam = (Camera3D){ { 4.6f, 2.1f, 4.6f }, { 0.0f, 0.55f, 0.0f }, { 0, 1, 0 },
                        45.0f, 0 };

    /* 1. base sin decal */
    Frame("v0_base.png");

    /* 2. decal centrado en la region UV mas densa del mesh mayor (body) */
    int bestMesh = -1, bestVerts = 0;
    for (int i = 0; i < g_slot.model.meshCount; i++)
        if (g_slot.model.meshes[i].vertexCount > bestVerts) {
            bestVerts = g_slot.model.meshes[i].vertexCount;
            bestMesh = i;
        }
    float ux = 0.5f, uy = 0.5f;
    if (bestMesh >= 0 && g_slot.model.meshes[bestMesh].texcoords) {
        Mesh *bm = &g_slot.model.meshes[bestMesh];
        int bins[16][16];
        memset(bins, 0, sizeof(bins));
        for (int i = 0; i < bm->vertexCount; i++) {
            float u = bm->texcoords[2 * i], v = bm->texcoords[2 * i + 1];
            int bu = (int)(u * 16.0f), bv = (int)(v * 16.0f);
            if (bu >= 0 && bu < 16 && bv >= 0 && bv < 16) bins[bv][bu]++;
        }
        int bb = 0, bx = 8, by = 8;
        for (int by2 = 0; by2 < 16; by2++)
            for (int bx2 = 0; bx2 < 16; bx2++)
                if (bins[by2][bx2] > bb) { bb = bins[by2][bx2]; bx = bx2; by = by2; }
        ux = (bx + 0.5f) / 16.0f;
        uy = (by + 0.5f) / 16.0f;
        printf("mesh mayor: %d (%d verts), celda UV densa: (%.3f, %.3f)\n",
               bestMesh, bestVerts, ux, uy);
    }
    g_slot.vinyl.editMode = true;
    VinylAddLayer(&g_slot.vinyl, 0);
    g_slot.vinyl.lay[0].x = ux; g_slot.vinyl.lay[0].y = uy;
    g_slot.vinyl.lay[0].scale = 0.35f;
    g_slot.vinyl.lay[0].rotSteps = 0; g_slot.vinyl.lay[0].flipH = false;
    VinylBake(&g_slot.vinyl, &g_slot.model);
    {
        Texture2D t = g_slot.model.materials[g_slot.vinyl.bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
        Image rb = LoadImageFromTexture(t);
        int n2 = GetPixelDataSize(rb.width, rb.height, rb.format);
        unsigned char *rbd = (unsigned char *)rb.data;
        unsigned char *cd = (unsigned char *)g_slot.vinyl.canvas.data;
        int dif2 = 0;
        for (int i = 0; i < n2; i++) if (rbd[i] != cd[i]) dif2++;
        printf("readback GPU: %d/%d bytes difieren vs canvas (fmt rb=%d texid=%u)\n",
               dif2, n2, rb.format, t.id);
        UnloadImage(rb);
    }
    if (g_slot.vinyl.hasCanvas && g_slot.vinyl.hasBase) {
        int n = GetPixelDataSize(g_slot.vinyl.canvas.width,
                                 g_slot.vinyl.canvas.height,
                                 g_slot.vinyl.canvas.format);
        int dif = 0;
        unsigned char *a = (unsigned char *)g_slot.vinyl.base.data;
        unsigned char *b = (unsigned char *)g_slot.vinyl.canvas.data;
        for (int i = 0; i < n; i++) if (a[i] != b[i]) dif++;
        printf("canvas vs base: %d bytes diferentes de %d (%.2f%%)\n",
               dif, n, 100.0 * dif / n);
    } else printf("SIN canvas/base!\n");
    Frame("v1_centro.png");

    /* 3. decal desplazado al costado, rotado 90, reflejado, escala menor */
    /* v2: centro del decal en la celda densa MAS LEJANA de la primera
       (el offset a ciegas caia fuera del atlas en r32 y en zonas vacias
       en ae86; aqui garantizamos UV activa y rango del canvas). */
    float ux2 = 0.5f, uy2 = 0.5f;
    if (bestMesh >= 0 && g_slot.model.meshes[bestMesh].texcoords) {
        Mesh *bm = &g_slot.model.meshes[bestMesh];
        int bins[16][16];
        memset(bins, 0, sizeof(bins));
        for (int i = 0; i < bm->vertexCount; i++) {
            float u = bm->texcoords[2 * i], v = bm->texcoords[2 * i + 1];
            int bu = (int)(u * 16.0f), bv = (int)(v * 16.0f);
            if (bu >= 0 && bu < 16 && bv >= 0 && bv < 16) bins[bv][bu]++;
        }
        int bu = (int)(ux * 16.0f), bv = (int)(uy * 16.0f);
        if (bu >= 16) bu = 15;
        if (bv >= 16) bv = 15;
        long bestd = -1;
        for (int by2 = 0; by2 < 16; by2++)
            for (int bx2 = 0; bx2 < 16; bx2++)
                if (bins[by2][bx2] > 0) {
                    long dd = (long)(bx2 - bu) * (bx2 - bu)
                            + (long)(by2 - bv) * (by2 - bv);
                    if (dd > bestd) { bestd = dd; ux2 = (bx2 + 0.5f) / 16.0f;
                                      uy2 = (by2 + 0.5f) / 16.0f; }
                }
        printf("celda UV densa 2: (%.3f, %.3f) dist=%ld\n", ux2, uy2, bestd);
    }
    if (ux2 < 0.06f) ux2 = 0.06f;
    if (ux2 > 0.94f) ux2 = 0.94f;
    if (uy2 < 0.06f) uy2 = 0.06f;
    if (uy2 > 0.94f) uy2 = 0.94f;
    g_slot.vinyl.lay[0].x = ux2; g_slot.vinyl.lay[0].y = uy2;
    g_slot.vinyl.lay[0].scale = 0.18f;
    g_slot.vinyl.lay[0].rotSteps = 1; g_slot.vinyl.lay[0].flipH = true;
    VinylBake(&g_slot.vinyl, &g_slot.model);
    if (g_slot.vinyl.hasCanvas && g_slot.vinyl.hasBase) {
        int n = GetPixelDataSize(g_slot.vinyl.canvas.width,
                                 g_slot.vinyl.canvas.height,
                                 g_slot.vinyl.canvas.format);
        int dif = 0;
        unsigned char *a = (unsigned char *)g_slot.vinyl.base.data;
        unsigned char *b = (unsigned char *)g_slot.vinyl.canvas.data;
        for (int i = 0; i < n; i++) if (a[i] != b[i]) dif++;
        printf("v2 canvas vs base: %d bytes diferentes de %d (%.2f%%)\n",
               dif, n, 100.0 * dif / n);
    }
    Frame("v2_transform.png");

    /* 3b. TEST: canvas completo magenta -> el render debe cambiar entero */
    ImageDrawRectangle(&g_slot.vinyl.canvas, 0, 0,
                       g_slot.vinyl.canvas.width, g_slot.vinyl.canvas.height,
                       (Color){ 255, 0, 255, 255 });
    {
        Texture2D *tex = &g_slot.model.materials[g_slot.vinyl.bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
        if (tex->format == g_slot.vinyl.canvas.format
            && tex->width == g_slot.vinyl.canvas.width
            && tex->height == g_slot.vinyl.canvas.height)
            UpdateTexture(*tex, g_slot.vinyl.canvas.data);
        else {
            UnloadTexture(*tex);
            *tex = LoadTextureFromImage(g_slot.vinyl.canvas);
        }
    }
    Frame("v2b_magenta.png");

    /* 3c. alerones: cada ciclo avanza oem->ducktail->GT->biplano->oem */
    TuningCycleSpoiler(&g_slot);
    Frame("t1_ducktail.png");
    TuningCycleSpoiler(&g_slot);
    Frame("t2_gt.png");
    TuningCycleSpoiler(&g_slot);
    Frame("t3_biplano.png");
    g_slot.tuning.colorIdx = 2;
    Frame("t3_rojo.png");
    TuningCycleSpoiler(&g_slot);
    Frame("t0_oem.png");

    /* 4. restaurar (sin capas): debe volver al albedo original */
    VinylClearLayers(&g_slot.vinyl);
    VinylBake(&g_slot.vinyl, &g_slot.model);
    Frame("v3_restaurado.png");

    printf("vinyl_snap OK: 4 capturas\n");
    VinylUnload(&g_slot.vinyl);
    CloseWindow();
    return 0;
}
