/* portrait_debug: diagnostico de texturas de un VRM.
   usage: portrait_debug <nombre-vrm-sin-extension> */
#include "raylib.h"
#include "rlgl.h"
#include "model.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *name = (argc > 1) ? argv[1] : "1017081504982463872";
    InitWindow(320, 320, "portrait_debug");
    char path[256];
    snprintf(path, sizeof(path), "assets/characters/%s.vrm", name);
    Model m;
    if (!ModelTryLoadRel(path, &m)) {
        printf("no carga\n");
        CloseWindow();
        return 1;
    }
    printf("meshes=%d materials=%d\n", m.meshCount, m.materialCount);
    for (int i = 0; i < m.materialCount && i < 24; i++) {
        Material *mat = &m.materials[i];
        Texture2D t = mat->maps[MATERIAL_MAP_ALBEDO].texture;
        printf("mat[%2d] albedo id=%d %dx%d mip=%d color=(%d,%d,%d,%d)\n", i,
               t.id, t.width, t.height, t.mipmaps,
               mat->maps[MATERIAL_MAP_ALBEDO].color.r,
               mat->maps[MATERIAL_MAP_ALBEDO].color.g,
               mat->maps[MATERIAL_MAP_ALBEDO].color.b,
               mat->maps[MATERIAL_MAP_ALBEDO].color.a);
    }
    for (int i = 0; i < m.meshCount && i < 24; i++)
        printf("mesh[%2d] mat=%d verts=%d\n", i,
               m.meshMaterial[i], m.meshes[i].vertexCount);
    UnloadModel(m);
    CloseWindow();
    return 0;
}
