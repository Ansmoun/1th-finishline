/* portrait.c - retratos VRM a RenderTexture (M4). Render one-shot con
   camara de primer plano y fondo plano; el modelo queda en cache para
   re-render si se necesita otra pose. Ver include/portrait.h. */
#include "portrait.h"
#include "model.h"
#include "rlgl.h"
#include "raymath.h"
#include <stdio.h>
#include <string.h>

#define PORTRAIT_CACHE_MAX 8

typedef struct {
    char vrmName[96];
    RenderTexture tex;
    bool valid;
} PortraitEntry;

static PortraitEntry s_cache[PORTRAIT_CACHE_MAX];
static int s_count = 0;

static PortraitEntry *PortraitFind(const char *vrmName)
{
    for (int i = 0; i < s_count; i++)
        if (strcmp(s_cache[i].vrmName, vrmName) == 0) return &s_cache[i];
    return NULL;
}

bool LoadPortraitVrm(const char *vrmName, RenderTexture *out)
{
    PortraitEntry *e = PortraitFind(vrmName);
    if (e != NULL) {
        *out = e->tex;
        return e->valid;
    }
    if (s_count >= PORTRAIT_CACHE_MAX) return false;
    e = &s_cache[s_count++];
    snprintf(e->vrmName, sizeof(e->vrmName), "%s", vrmName);
    e->valid = false;
    e->tex = LoadRenderTexture(256, 256);

    char rel[160];
    if (strchr(vrmName, '.') != NULL)
        snprintf(rel, sizeof(rel), "assets/characters/%s", vrmName);
    else
        snprintf(rel, sizeof(rel), "assets/characters/%s.vrm", vrmName);
    Model m;
    memset(&m, 0, sizeof(m));
    if (!ModelTryLoadRel(rel, &m) || m.meshCount == 0) {
        *out = e->tex;
        return false;
    }
    BoundingBox bb = GetModelBoundingBox(m);
    float h = bb.max.y - bb.min.y;
    if (h <= 0.001f) h = 1.0f;
    /* primer plano: cabeza y torso (mitad superior) */
    float headY = bb.max.y - 0.18f * h;
    float dist = 1.15f * h;
    Camera3D cam = { { 0.0f, headY, dist }, { 0.0f, headY - 0.04f * h, 0.0f },
                     { 0, 1, 0 }, 30.0f, 0 };

    BeginTextureMode(e->tex);
    ClearBackground((Color){ 22, 22, 28, 255 });
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, bb.min.y, 0 }, (Vector2){ 8, 8 },
              (Color){ 30, 30, 38, 255 });
    DrawModel(m, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    EndMode3D();
    EndTextureMode();
    UnloadModel(m);
    e->valid = true;
    *out = e->tex;
    return true;
}

void PortraitsUnloadAll(void)
{
    for (int i = 0; i < s_count; i++)
        if (s_cache[i].valid) UnloadRenderTexture(s_cache[i].tex);
    s_count = 0;
}
