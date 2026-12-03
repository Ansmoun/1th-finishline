#define _POSIX_C_SOURCE 200809L

#include "track_model.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define TM_COUNT 2

typedef struct {
    const char *rel;
    const char *roadRel;
    Vector3 spawnXZ;
    float spawnYaw;
} TrackModelDef;

static const TrackModelDef kDefs[TM_COUNT] = {
    { "assets/tracks/alpine-1.glb", "assets/tracks/alpine-1.road", {  493.4f, 0.0f, -654.3f },  90.0f },
    { "assets/tracks/alpine-2.glb", "assets/tracks/alpine-2.road", {  451.6f, 0.0f,  -15.0f },  90.0f },
};

static Model s_model;
static bool s_loaded = false;
static int s_idx = -1;
static float s_topY = 0.0f;
static Vector3 s_start = { 0.0f, 0.5f, 0.0f };
static bool *s_isRoad = NULL;

typedef struct {
    BoundingBox bb3;
    float minX, maxX, minZ, maxZ;
} MeshScope;

static MeshScope *s_scope = NULL;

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
            return out->meshCount > 0;
        }
        snprintf(full, sizeof(full), "%s/../%s", exeDir, rel);
        if (FileExists(full)) {
            *out = LoadModel(full);
            return out->meshCount > 0;
        }
    }
    if (FileExists(rel)) {
        *out = LoadModel(rel);
        return out->meshCount > 0;
    }
    return false;
}

static float RaycastAll(float x, float z, bool roadOnly)
{
    Ray ray = { { x, s_topY, z }, { 0.0f, -1.0f, 0.0f } };
    float best = -1000.0f;
    Matrix ident = MatrixIdentity();
    for (int i = 0; i < s_model.meshCount; i++) {
        if (roadOnly && !s_isRoad[i]) continue;
        if (x < s_scope[i].minX || x > s_scope[i].maxX ||
            z < s_scope[i].minZ || z > s_scope[i].maxZ) continue;
        RayCollision col = GetRayCollisionMesh(ray, s_model.meshes[i], ident);
        if (col.hit && col.point.y > best) best = col.point.y;
    }
    return best;
}

float TrackModelHeightAt(float x, float z)
{
    if (!s_loaded) return 0.0f;
    float road = RaycastAll(x, z, true);
    if (road > -999.0f) return road;
    return RaycastAll(x, z, false);
}

bool TrackModelBuild(int idx)
{
    if (idx < 0 || idx >= TM_COUNT) return false;
    if (s_loaded && s_idx == idx) return true;
    TrackModelUnload();
    if (!TryOneRel(kDefs[idx].rel, &s_model)) return false;
    s_isRoad = (bool *)RL_CALLOC(sizeof(bool), (size_t)s_model.meshCount);
    char roadPath[PATH_MAX + 64];
    bool haveRoad = false;
    FILE *rf = NULL;
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(roadPath, sizeof(roadPath), "%s/../%s", exeDir, kDefs[idx].roadRel);
        rf = fopen(roadPath, "r");
        if (!rf) {
            snprintf(roadPath, sizeof(roadPath), "%s/%s", exeDir, kDefs[idx].roadRel);
            rf = fopen(roadPath, "r");
        }
    }
    if (!rf) rf = fopen(kDefs[idx].roadRel, "r");
    if (rf) {
        int a, b;
        while (fscanf(rf, "%d %d", &a, &b) == 2) {
            if (a < 0) a = 0;
            if (b >= s_model.meshCount) b = s_model.meshCount - 1;
            for (int i = a; i <= b; i++) s_isRoad[i] = true;
        }
        fclose(rf);
        haveRoad = true;
    }
    if (!haveRoad) {
        for (int i = 0; i < s_model.meshCount; i++) s_isRoad[i] = true;
        TRACELOG(LOG_WARNING, "TRACK: mascara de via no encontrada para %s (todo cuenta como via)", kDefs[idx].rel);
    }
    BoundingBox bb = GetModelBoundingBox(s_model);
    s_topY = bb.max.y + 5.0f;
    s_scope = (MeshScope *)RL_MALLOC(sizeof(MeshScope) * (size_t)s_model.meshCount);
    for (int i = 0; i < s_model.meshCount; i++) {
        Mesh *m = &s_model.meshes[i];
        float minX = 1e30f, maxX = -1e30f, minZ = 1e30f, maxZ = -1e30f;
        for (int v = 0; v < m->vertexCount; v++) {
            float vx = m->vertices[v * 3 + 0];
            float vz = m->vertices[v * 3 + 2];
            if (vx < minX) minX = vx;
            if (vx > maxX) maxX = vx;
            if (vz < minZ) minZ = vz;
            if (vz > maxZ) maxZ = vz;
        }
        s_scope[i].minX = minX; s_scope[i].maxX = maxX;
        s_scope[i].minZ = minZ; s_scope[i].maxZ = maxZ;
    }
    float y0 = TrackModelHeightAt(kDefs[idx].spawnXZ.x, kDefs[idx].spawnXZ.z);
    if (y0 < -999.0f) y0 = 0.5f;
    s_start = (Vector3){ kDefs[idx].spawnXZ.x, y0 + 0.5f, kDefs[idx].spawnXZ.z };
    s_loaded = true;
    s_idx = idx;
    return true;
}

void TrackModelDraw(void)
{
    if (!s_loaded) return;
    DrawModel(s_model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
}

void TrackModelUnload(void)
{
    if (s_loaded) UnloadModel(s_model);
    if (s_scope) RL_FREE(s_scope);
    if (s_isRoad) RL_FREE(s_isRoad);
    s_scope = NULL;
    s_isRoad = NULL;
    s_loaded = false;
    s_idx = -1;
}

bool TrackModelActive(void)
{
    return s_loaded;
}

void TrackModelSlopeAt(float x, float z, float *sX, float *sZ)
{
    *sX = 0.0f;
    *sZ = 0.0f;
    if (!s_loaded) return;
    float e = 0.6f;
    float hx1 = TrackModelHeightAt(x + e, z);
    float hx0 = TrackModelHeightAt(x - e, z);
    float hz1 = TrackModelHeightAt(x, z + e);
    float hz0 = TrackModelHeightAt(x, z - e);
    if (hx0 < -999.0f || hx1 < -999.0f || hz0 < -999.0f || hz1 < -999.0f) return;
    *sX = (hx1 - hx0) / (2.0f * e);
    *sZ = (hz1 - hz0) / (2.0f * e);
}

bool TrackModelOnRoad(float x, float z)
{
    if (!s_loaded) return true;
    return RaycastAll(x, z, true) > -999.0f;
}

Vector3 TrackModelStartPos(void)
{
    return s_start;
}

float TrackModelStartYaw(void)
{
    if (s_idx < 0) return 0.0f;
    return kDefs[s_idx].spawnYaw * DEG2RAD;
}
