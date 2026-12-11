/* car_audit - salud visual de los 14 coches (M5).
   Por coche: carga, separa ruedas, imprime stats (meshes, materiales,
   texturas, ruedas) y captura 2 vistas (3/4 frontal y lateral) con la
   transform estandar del juego. Uso: ./car_audit [coche.glb ...]
   Sin args imprime el uso. */
#define _GNU_SOURCE
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include "model.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static ModelSlot slot;
static Camera3D cam;
static float steer, spin;

static void Frame(const char *name)
{
    BeginDrawing();
    ClearBackground((Color){ 24, 24, 30, 255 });
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 24, 24 }, (Color){ 26, 26, 32, 255 });
    DrawGrid(24, 1.0f);
    rlPushMatrix();
    rlTranslatef(0.0f, 0.55f, 0.0f);
    rlScalef(slot.scale, slot.scale, slot.scale);
    ModelDrawBody(&slot, (Vector3){ slot.ox, slot.oy, slot.oz }, WHITE);
    ModelDrawWheels(&slot, (Vector3){ slot.ox, slot.oy, slot.oz }, steer, spin, 0.0f, 0.0f);
    TuningDraw(&slot);
    rlPopMatrix();
    EndDrawing();
    /* el batch se descarga en EndDrawing: capturar fuera del par */
    TakeScreenshot(name);
}

static bool LoadCar(const char *path)
{
    memset(&slot, 0, sizeof(slot));
    VinylInit(&slot.vinyl);
    TuningInit(&slot.tuning);
    if (!ModelTryLoadRel(path, &slot.model) || slot.model.meshCount == 0)
        return false;
    ModelApplyCarShader(&slot.model);
    slot.loaded = true;
    ModelSplitWheels(&slot);
    BoundingBox bb = GetModelBoundingBox(slot.model);
    float dx = bb.max.x - bb.min.x, dy = bb.max.y - bb.min.y,
          dz = bb.max.z - bb.min.z;
    float dim = fmaxf(dx, fmaxf(dy, dz));
    slot.scale = (dim > 0.001f) ? 4.4f / dim : 1.5f;
    slot.ox = -0.5f * (bb.min.x + bb.max.x);
    slot.oz = -0.5f * (bb.min.z + bb.max.z);
    slot.oy = -bb.min.y - 0.5f / slot.scale;
    return true;
}

static void Stats(const char *path)
{
    int sinTex = 0, meshTotal = 0;
    for (int i = 0; i < slot.model.meshCount; i++) {
        meshTotal += slot.model.meshes[i].vertexCount;
        int mi = slot.model.meshMaterial[i];
        Texture2D t = slot.model.materials[mi].maps[MATERIAL_MAP_ALBEDO].texture;
        if (t.id == 0) sinTex++;
        printf("  mesh %d: mat=%d shader=%u tex=%u %dx%d\n", i, mi,
               (unsigned)slot.model.materials[mi].shader.id, t.id, t.width, t.height);
    }
    printf("%s: meshes=%d verts=%d mats=%d sinTex=%d ruedas=%d dim=%.2f\n",
           path, slot.model.meshCount, meshTotal, slot.model.materialCount,
           sinTex, slot.wheelCount,
           slot.scale > 0.0f ? 4.4f / slot.scale : 0.0f);
}

int main(int argc, char **argv)
{
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 620, "car_audit");

    int fails = 0;
    if (argc > 1) {
        for (int a = 1; a < argc; a++) {
            const char *p = argv[a];
            if (!LoadCar(p)) { printf("%s: NO CARGO\n", p); fails++; continue; }
            if (slot.model.meshCount == 0) { printf("%s: SIN MESHES\n", p); fails++; continue; }
            Stats(p);
            const char *slash = strrchr(p, '/');
            const char *base = slash ? slash + 1 : p;
            char bname[128], n1[160], n2[160];
            snprintf(bname, sizeof(bname), "%.*s", (int)strcspn(base, "."), base);
            cam = (Camera3D){ { 4.6f, 2.1f, 4.6f }, { 0, 0.55f, 0 }, { 0, 1, 0 }, 45, 0 };
            steer = 0.0f; spin = 0.0f;
            snprintf(n1, sizeof(n1), "a_%s_34.png", bname);
            Frame(n1);
            if (ModelUvFlipActive()) ModelToggleUvFlipV();
            snprintf(n2, sizeof(n2), "a_%s_flip.png", bname);
            Frame(n2);
            if (!ModelUvFlipActive()) ModelToggleUvFlipV();
            cam = (Camera3D){ { 0.0f, 1.6f, 6.4f }, { 0, 0.55f, 0 }, { 0, 1, 0 }, 45, 0 };
            steer = 0.35f; spin = 1.2f;
            snprintf(n2, sizeof(n2), "a_%s_lat.png", bname);
            Frame(n2);
            ModelUnloadAll(&slot);
        }
    } else {
        printf("uso: car_audit assets/cars/<coche>.glb ...\n");
    }
    CloseWindow();
    if (fails > 0) printf("car_audit: %d coche(s) con fallo\n", fails);
    return fails > 0 ? 1 : 0;
}
