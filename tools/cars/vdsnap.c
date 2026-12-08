/* vdsnap: verificacion visual del loader nativo VDrift (plan A, backlog B3).
   Por coche: carga via ModelVdTryLoad (manifest .joe), imprime stats y
   exporta vistas 3/4, lateral y trasera con la transform estandar del juego.
   Variante "lit": rellena mesh.colors = blanco (diagnostico del atributo
   vertexColor del shader del coche).
   Uso: ./vdsnap <out_dir> [coche.glb ...] */
#define _GNU_SOURCE
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include "model_vd.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static Model model;
static Camera3D cam;
static float steer, spin;

static void FillWhiteColors(Model *m)
{
    for (int i = 0; i < m->meshCount; i++) {
        Mesh *mesh = &m->meshes[i];
        if (mesh->colors != NULL) continue;
        mesh->colors = (unsigned char *)MemAlloc(
            (size_t)mesh->vertexCount * 4);
        memset(mesh->colors, 255, (size_t)mesh->vertexCount * 4);
        UploadMesh(mesh, false);
    }
}

static void Frame(const char *name)
{
    BeginDrawing();
    ClearBackground((Color){ 60, 60, 70, 255 });
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 24, 24 },
              (Color){ 70, 70, 80, 255 });
    DrawGrid(24, 1.0f);
    BoundingBox bb = GetModelBoundingBox(model);
    float dim = fmaxf(bb.max.x - bb.min.x,
                      fmaxf(bb.max.y - bb.min.y, bb.max.z - bb.min.z));
    float sc = (dim > 0.001f) ? 4.4f / dim : 1.5f;
    float ox = -0.5f * (bb.min.x + bb.max.x);
    float oz = -0.5f * (bb.min.z + bb.max.z);
    float oy = -bb.min.y - 0.5f / sc;
    rlPushMatrix();
    rlTranslatef(0.0f, 0.55f, 0.0f);
    rlScalef(sc, sc, sc);
    rlTranslatef(ox, oy, oz);
    for (int i = 0; i < model.meshCount; i++)
        DrawMesh(model.meshes[i], model.materials[model.meshMaterial[i]],
                 MatrixRotateY(spin));
    EndMode3D();
    EndDrawing();
    TakeScreenshot(name);
}

int main(int argc, char **argv)
{
    if (argc < 2) { printf("uso: vdsnap <out_dir> [coche.glb ...]\n"); return 1; }
    const char *outdir = argv[1];
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 620, "vdsnap");

    int fails = 0;
    for (int a = 2; a < argc; a++) {
        const char *p = argv[a];
        if (!ModelVdTryLoad(p, &model) || model.meshCount == 0) {
            printf("%s: NO CARGO via loader nativo\n", p);
            fails++;
            continue;
        }
        const char *slash = strrchr(p, '/');
        const char *base = slash ? slash + 1 : p;
        char bname[128], n1[256];
        snprintf(bname, sizeof(bname), "%.*s", (int)strcspn(base, "."), base);

        int total = 0;
        for (int i = 0; i < model.meshCount; i++) total += model.meshes[i].vertexCount;
        printf("%s: meshes=%d verts=%d mats=%d\n", bname, model.meshCount,
               total, model.materialCount);

        cam = (Camera3D){ { 4.6f, 2.1f, 4.6f }, { 0, 0.55f, 0 }, { 0, 1, 0 }, 45, 0 };
        steer = 0.0f; spin = 0.0f;
        snprintf(n1, sizeof(n1), "%s/vd_%s_34.png", outdir, bname);
        Frame(n1);
        FillWhiteColors(&model);
        snprintf(n1, sizeof(n1), "%s/vd_%s_34_lit.png", outdir, bname);
        Frame(n1);
        cam = (Camera3D){ { 0.0f, 1.6f, 6.4f }, { 0, 0.55f, 0 }, { 0, 1, 0 }, 45, 0 };
        spin = 0.0f;
        snprintf(n1, sizeof(n1), "%s/vd_%s_lat.png", outdir, bname);
        Frame(n1);
        cam = (Camera3D){ { 0.0f, 1.8f, -6.4f }, { 0, 0.55f, 0 }, { 0, 1, 0 }, 45, 0 };
        snprintf(n1, sizeof(n1), "%s/vd_%s_rear.png", outdir, bname);
        Frame(n1);
        for (int i = 0; i < model.meshCount; i++) {
            if (model.meshes[i].colors) {
                MemFree(model.meshes[i].colors);
                model.meshes[i].colors = NULL;
            }
            UnloadMesh(model.meshes[i]);
        }
        for (int i = 0; i < model.materialCount; i++) {
            UnloadMaterial(model.materials[i]);
        }
        MemFree(model.meshes);
        MemFree(model.materials);
        MemFree(model.meshMaterial);
        memset(&model, 0, sizeof(model));
    }
    CloseWindow();
    return fails > 0 ? 1 : 0;
}
