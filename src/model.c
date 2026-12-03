#define _POSIX_C_SOURCE 200809L

#include "model.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static char g_status[160] = "sin modelo";

const char *ModelStatus(void) { return g_status; }

static const char *g_modelPaths[MODEL_COUNT] = {
    "assets/cars/ae86.glb",
    "assets/cars/evo9.glb",
    "assets/cars/brz.glb",
    "assets/cars/s2000.glb",
    "assets/cars/e30m3.glb",
    "assets/cars/r32.glb",
    "assets/cars/rx7fd.glb",
    "assets/cars/sr_xz.glb",
    "assets/cars/sr_v3.glb",
    "assets/cars/sr_sz.glb",
    "assets/cars/sr_v1.glb",
    "assets/cars/sr_s8.glb",
    "assets/cars/sr_fn.glb",
    "assets/cars/sr_lk4.glb",
};

static const char *g_modelNames[MODEL_COUNT] = {
    "Toyota Levin AE86",
    "Mitsubishi Lancer Evo 9",
    "Subaru BRZ Varis",
    "Honda S2000",
    "BMW E30 M3",
    "Nissan Skyline R32",
    "Mazda RX-7 FD",
    "SR XZ",
    "SR V3",
    "SR SZ",
    "SR V1",
    "SR S8",
    "SR FN",
    "SR LK4",
};

#define PREF_COUNT 2
static const int g_prefs[PREF_COUNT] = { 0, 1 };

static const Color kTints[] = {
    { 255, 255, 255, 255 }, { 200, 30, 30, 255 },  { 230, 120, 20, 255 },
    { 235, 200, 40, 255 },  { 40, 160, 60, 255 },  { 60, 140, 220, 255 },
    { 90, 60, 200, 255 },   { 200, 60, 160, 255 }, { 40, 40, 48, 255 },
};
static const char *kTintNames[] = {
    "original", "rojo", "naranja", "amarillo", "verde",
    "azul", "violeta", "magenta", "negro",
};
#define TINT_COUNT ((int)(sizeof(kTints) / sizeof(kTints[0])))

static void ApplyTint(ModelSlot *slot, Color tint, const char *name) {
    for (int i = 0; i < slot->model.materialCount; i++) {
        Material *mat = &slot->model.materials[i];
        if (mat->maps != NULL && mat->maps[MATERIAL_MAP_ALBEDO].texture.id != 0)
            mat->maps[MATERIAL_MAP_ALBEDO].color = tint;
    }
    slot->tint = tint;
    snprintf(slot->tintName, sizeof(slot->tintName), "%s", name);
    snprintf(g_status, sizeof(g_status), "Tinte de carroceria: %s", name);
}

static int ModelTotalVerts(const Model *m) {
    int n = 0;
    const Mesh *ms = (const Mesh *)m->meshes;
    for (int i = 0; i < m->meshCount; i++) n += ms[i].vertexCount;
    return n;
}

static float ModelMaxDim(const Model *m) {
    BoundingBox bb = GetModelBoundingBox(*m);
    float dx = bb.max.x - bb.min.x;
    float dy = bb.max.y - bb.min.y;
    float dz = bb.max.z - bb.min.z;
    return fmaxf(dx, fmaxf(dy, dz));
}

static bool TryOneRel(const char *rel, Model *out)
{
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        char full[PATH_MAX + 64];
        snprintf(full, sizeof(full), "%s/%s", exeDir, rel);
        if (FileExists(full)) {
            *out = LoadModel(full);
            if (out->meshCount > 0) {
                TraceLog(LOG_WARNING, "Modelo cargado: %s", full);
                return true;
            }
            TraceLog(LOG_WARNING, "Modelo ilegible (meshCount=0): %s", full);
        } else {
            TraceLog(LOG_WARNING, "Modelo no esta en: %s", full);
        }
        snprintf(full, sizeof(full), "%s/../%s", exeDir, rel);
        if (FileExists(full)) {
            *out = LoadModel(full);
            if (out->meshCount > 0) {
                TraceLog(LOG_WARNING, "Modelo cargado: %s", full);
                return true;
            }
            TraceLog(LOG_WARNING, "Modelo ilegible (meshCount=0): %s", full);
        } else {
            TraceLog(LOG_WARNING, "Modelo no esta en: %s", full);
        }
    }
    if (FileExists(rel)) {
        *out = LoadModel(rel);
        if (out->meshCount > 0) {
            TraceLog(LOG_WARNING, "Modelo cargado: %s", rel);
            return true;
        }
        TraceLog(LOG_WARNING, "Modelo ilegible (meshCount=0): %s", rel);
    } else {
        TraceLog(LOG_WARNING, "Modelo no esta en: %s (cwd)", rel);
    }
    return false;
}

static bool TryLoadModel(const char *rel, Model *out);

bool ModelTryLoadRel(const char *rel, Model *out)
{
    return TryLoadModel(rel, out);
}

static bool TryLoadModel(const char *rel, Model *out)
{
    return TryOneRel(rel, out);
}

static bool LoadSlotModel(int i, ModelSlot *slot) {
    slot->attempted = true;
    slot->loaded = false;
    if (TryLoadModel(g_modelPaths[i], &slot->model)) {
        float dim = ModelMaxDim(&slot->model);
        slot->scale = (dim > 0.001f) ? 4.3f / dim : 1.5f;
        BoundingBox bb = GetModelBoundingBox(slot->model);
        slot->ox = -0.5f * (bb.min.x + bb.max.x);
        slot->oz = -0.5f * (bb.min.z + bb.max.z);
        slot->oy = -bb.min.y - 0.5f / slot->scale;
        snprintf(g_status, sizeof(g_status), "Modelo %d OK (%d mallas, %d verts, tam %.1fm, esc %.3f)",
                 i, slot->model.meshCount, ModelTotalVerts(&slot->model), dim, slot->scale);
        slot->loaded = true;
        if (slot->tint.r != 255 || slot->tint.g != 255 || slot->tint.b != 255)
            ApplyTint(slot, slot->tint, slot->tintName);
        return true;
    }
    snprintf(g_status, sizeof(g_status), "no encontrado: %s", g_modelPaths[i]);
    TraceLog(LOG_WARNING, "NINGUNA ruta funciono para: %s", g_modelPaths[i]);
    const char *alt = "assets/white_mesh.glb_";
    if (strstr(g_modelPaths[i], "white_mesh") && TryLoadModel(alt, &slot->model)) return true;
    return false;
}

void ModelInitSlots(ModelSlot *slots) {
    for (int i = 0; i < MODEL_COUNT; i++) {
        slots[i].scale     = 1.5f;
        slots[i].yOffset   = 0.0f;
        slots[i].yawOffset = 0.0f;
        slots[i].tint      = WHITE;
        snprintf(slots[i].tintName, sizeof(slots[i].tintName), "original");
    }
}

bool ModelLoadPreferred(ModelSlot *slots, int *curSlot) {
    for (int k = 0; k < PREF_COUNT; k++) {
        int i = g_prefs[k];
        if (LoadSlotModel(i, &slots[i])) {
            *curSlot = i;
            return true;
        }
    }
    return false;
}

void ModelCycle(ModelSlot *slots, int *curSlot) {
    int next = *curSlot;
    for (int k = 0; k <= MODEL_COUNT; k++) {
        next = next + 1;
        if (next >= MODEL_COUNT) next = -1;
        if (next < 0) { *curSlot = -1; return; }
        if (!slots[next].attempted)
            slots[next].loaded = LoadSlotModel(next, &slots[next]);
        if (slots[next].loaded) { *curSlot = next; return; }
    }
    *curSlot = -1;
}

void ModelCycleBack(ModelSlot *slots, int *curSlot) {
    int next = *curSlot;
    for (int k = 0; k <= MODEL_COUNT; k++) {
        next = next - 1;
        if (next < -1) next = MODEL_COUNT - 1;
        if (next < 0) { *curSlot = -1; return; }
        if (!slots[next].attempted)
            slots[next].loaded = LoadSlotModel(next, &slots[next]);
        if (slots[next].loaded) { *curSlot = next; return; }
    }
    *curSlot = -1;
}

const char *ModelPathOf(int i) {
    if (i < 0 || i >= MODEL_COUNT) return NULL;
    return g_modelPaths[i];
}

const char *ModelDisplayName(int i) {
    if (i < 0 || i >= MODEL_COUNT) return NULL;
    return g_modelNames[i];
}

void ModelCycleTint(ModelSlot *slots, int curSlot) {
    if (curSlot < 0 || !slots[curSlot].loaded) return;
    ModelSlot *s = &slots[curSlot];
    int idx = 0;
    for (int i = 0; i < TINT_COUNT; i++) {
        if (s->tint.r == kTints[i].r && s->tint.g == kTints[i].g
            && s->tint.b == kTints[i].b && s->tint.a == kTints[i].a) {
            idx = (i + 1) % TINT_COUNT;
            break;
        }
    }
    ApplyTint(s, kTints[idx], kTintNames[idx]);
}

void ModelHandleAdjust(ModelSlot *slots, int curSlot, float dt) {
    if (curSlot < 0 || !slots[curSlot].loaded) return;
    ModelSlot *s = &slots[curSlot];
    float mul = 1.0f + 1.5f * dt;
    if (IsKeyDown(KEY_PAGE_UP))   s->scale *= mul;
    if (IsKeyDown(KEY_PAGE_DOWN)) s->scale /= mul;
    if (IsKeyDown(KEY_HOME))      s->yOffset   -= 1.0f * dt;
    if (IsKeyDown(KEY_END))       s->yOffset   += 1.0f * dt;
    if (IsKeyDown(KEY_INSERT))    s->yawOffset -= 1.0f * dt;
    if (IsKeyDown(KEY_DELETE))    s->yawOffset += 1.0f * dt;
}

void ModelUnloadAll(ModelSlot *slots) {
    for (int i = 0; i < MODEL_COUNT; i++) {
        if (slots[i].loaded) UnloadModel(slots[i].model);
    }
}
