/* pt_calib: diagnostico del encuadre del retrato. Replica la camara de
   PortraitRender pero dibuja losas de colores a alturas conocidas para leer
   el mapeo y->fila real del renderer. usage: pt_calib <vrm-id> [k] [d] */
#include "raylib.h"
#include "model.h"
#include <stdio.h>
#include <stdlib.h>

static const Color slabCols[10] = {
    {255, 0, 0, 255},     {0, 255, 0, 255},   {0, 0, 255, 255},
    {255, 255, 0, 255},   {0, 255, 255, 255}, {255, 0, 255, 255},
    {255, 128, 0, 255},   {128, 255, 0, 255}, {0, 128, 255, 255},
    {255, 255, 255, 255},
};

int main(int argc, char **argv)
{
    if (argc < 2) { printf("usage: %s <vrm-id> [k] [d]\n", argv[0]); return 1; }
    float k = argc > 2 ? (float)atof(argv[2]) : 0.155f;
    float dst = argc > 3 ? (float)atof(argv[3]) : 1.30f;
    SetTraceLogLevel(LOG_NONE);
    InitWindow(64, 64, "pt_calib");
    Model model;
    char rel[192];
    const char *id = argv[1];
    snprintf(rel, sizeof(rel), "assets/characters_opt/%s__lo16000.vrm", id);
    if (!FileExists(rel))
        snprintf(rel, sizeof(rel), "assets/characters_opt/%s__lo6000.vrm", id);
    if (!ModelTryLoadRel(rel, &model) || model.meshCount == 0) {
        printf("fallo carga %s\n", rel);
        return 1;
    }
    BoundingBox bb = GetModelBoundingBox(model);
    float h = bb.max.y - bb.min.y;
    float headY = bb.max.y - 0.10f * h;
    float dist = dst * h;
    Camera3D cam = { { 0.0f, headY, dist }, { 0.0f, headY - k * h, 0.0f },
                     { 0, 1, 0 }, 32.0f, 0 };
    printf("bb.min.y=%.4f bb.max.y=%.4f h=%.4f headY=%.4f target=%.4f dist=%.4f\n",
           bb.min.y, bb.max.y, h, headY, headY - k * h, dist);

    RenderTexture rt = LoadRenderTexture(512, 640);
    BeginTextureMode(rt);
    ClearBackground((Color){ 255, 0, 255, 255 });
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, bb.min.y, 0 }, (Vector2){ 8, 8 },
              (Color){ 120, 0, 0, 255 });
    /* losas de calibracion a alturas conocidas, desplazadas a x=-0.55 */
    for (int i = 0; i < 10; i++) {
        float y = bb.min.y + h * (float)i / 9.0f;
        DrawCube((Vector3){ -0.55f, y, 0 }, 0.10f, 0.02f, 0.10f, slabCols[i]);
    }
    DrawModel(model, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    EndMode3D();
    EndTextureMode();

    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    ExportImage(img, "build/vrm/pt_calib.png");
    /* lectura de filas por color (muejeo cada 4 px) */
    Color *px = (Color *)img.data;
    int W = img.width, H = img.height;
    for (int c = 0; c < 10; c++) {
        int rmin = -1, rmax = -1;
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x += 2) {
                Color p = px[y * W + x];
                if (abs(p.r - slabCols[c].r) < 12 && abs(p.g - slabCols[c].g) < 12
                    && abs(p.b - slabCols[c].b) < 12) {
                    if (rmin < 0) rmin = y;
                    rmax = y;
                    break;
                }
            }
        }
        float yWorld = bb.min.y + h * (float)c / 9.0f;
        printf("losa %d (y=%.3f): filas %d..%d\n", c, yWorld, rmin, rmax);
    }
    /* horizonte del plano rojo: primera y ultima fila con rojo puro ancho */
    int rmin = -1, rmax = -1;
    for (int y = 0; y < H; y++) {
        int cnt = 0;
        for (int x = 0; x < W; x += 2) {
            Color p = px[y * W + x];
            if (p.r > 100 && p.g < 60 && p.b < 60) cnt++;
        }
        if (cnt > 5) { if (rmin < 0) rmin = y; rmax = y; }
    }
    printf("plano rojo: filas %d..%d\n", rmin, rmax);
    UnloadImage(img);
    UnloadRenderTexture(rt);
    UnloadModel(model);
    CloseWindow();
    return 0;
}
