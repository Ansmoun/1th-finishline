/* portrait_lo_probe: verificacion P1/#14 — compara el coste de carga y el
   render del retrato entre el VRM original y las variantes optimizadas
   __lo16000/__lo6000 (hoy assets muertos: ningun codigo las usa).
   usage: portrait_lo_probe <id> [<id>...] */
#include "raylib.h"
#include "model.h"
#include "portrait.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double LoadOne(const char *rel)
{
    clock_t t0 = clock();
    Model m = { 0 };
    bool ok = ModelTryLoadRel(rel, &m);
    double ms = 1000.0 * (clock() - t0) / CLOCKS_PER_SEC;
    if (ok && m.meshCount > 0) {
        int tris = 0;
        for (int i = 0; i < m.meshCount; i++) tris += m.meshes[i].triangleCount;
        printf("  %-52s %6.0f ms  tris=%d\n", rel, ms, tris);
        UnloadModel(m);
    } else {
        printf("  %-52s CARGA FALLO\n", rel);
    }
    return ms;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("usage: portrait_lo_probe <id> [<id>...]\n");
        return 1;
    }
    InitWindow(320, 240, "portrait_lo_probe");

    for (int a = 1; a < argc; a++) {
        const char *id = argv[a];
        char full[192], lo16[192], lo6[192];
        snprintf(full, sizeof(full), "assets/characters/%s.vrm", id);
        snprintf(lo16, sizeof(lo16), "assets/characters_opt/%s__lo16000.vrm", id);
        snprintf(lo6,  sizeof(lo6),  "assets/characters_opt/%s__lo6000.vrm",  id);
        printf("%s:\n", id);
        if (FileExists(full)) LoadOne(full); else printf("  (sin original)\n");
        if (FileExists(lo16)) LoadOne(lo16); else printf("  (sin lo16000)\n");
        if (FileExists(lo6))  LoadOne(lo6);  else printf("  (sin lo6000)\n");
    }

    /* retratos para comparar calidad visual (render directo, mismo encuadre
       que PortraitRender: primer plano cabeza/torso a 256x256) */
    for (int a = 1; a < argc; a++) {
        const char *id = argv[a];
        const char *suf[3] = { "", "__lo16000", "__lo6000" };
        const char *dir[3] = { "characters", "characters_opt", "characters_opt" };
        for (int v = 0; v < 3; v++) {
            char rel[192];
            snprintf(rel, sizeof(rel), "assets/%s/%s%s.vrm", dir[v], id, suf[v]);
            if (!FileExists(rel)) continue;
            Model m = { 0 };
            if (!ModelTryLoadRel(rel, &m) || m.meshCount == 0) continue;
            BoundingBox bb = GetModelBoundingBox(m);
            float h = bb.max.y - bb.min.y;
            if (h <= 0.001f) h = 1.0f;
            float headY = bb.max.y - 0.18f * h;
            Camera3D cam = { { 0.0f, headY, 1.15f * h },
                             { 0.0f, headY - 0.04f * h, 0.0f },
                             { 0, 1, 0 }, 30.0f, 0 };
            BeginDrawing();
            ClearBackground((Color){ 22, 22, 28, 255 });
            BeginMode3D(cam);
            DrawPlane((Vector3){ 0, bb.min.y, 0 }, (Vector2){ 8, 8 },
                      (Color){ 30, 30, 38, 255 });
            DrawModel(m, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
            EndMode3D();
            EndDrawing();
            char out[256];
            snprintf(out, sizeof(out), "/tmp/retrato_%s%s.png", id, suf[v]);
            TakeScreenshot(out);
            Image shot = LoadImage(out);
            ImageFlipVertical(&shot);
            ExportImage(shot, out);
            UnloadImage(shot);
            UnloadModel(m);
            printf("retrato: %s\n", out);
        }
    }

    PortraitsUnloadAll();
    CloseWindow();
    return 0;
}
