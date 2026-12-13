#define _POSIX_C_SOURCE 200809L

#include "track_model.h"
#include "route.h"
#include "save.h"
#include "japon.h"
#include "model.h"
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

static void TmAmbienceDraw(void);
static void TmCrackRibbonDraw(void);
static bool TmTrafficHit(float x, float z, float radius, Vector2 *normal,
                         float *pen);

#define TM_COUNT 6

typedef struct {
    const char *rel;
    const char *roadRel;
    const char *railRel;
    Vector3 spawnXZ;
    float spawnYaw;
} TrackModelDef;

static const TrackModelDef kDefs[TM_COUNT] = {
    { "assets/tracks/alpine-1.glb", "assets/tracks/alpine-1.road", "assets/tracks/alpine-1.rail", {  493.4f, 0.0f, -654.3f },  90.0f },
    { "assets/tracks/alpine-2.glb", "assets/tracks/alpine-2.road", "assets/tracks/alpine-2.rail", {  451.6f, 0.0f,  -15.0f },  90.0f },
    { "assets/tracks/aalborg.glb", "assets/tracks/aalborg.road", "assets/tracks/aalborg.rail", {  385.7f, 0.0f, -484.5f },  90.0f },
    { "assets/tracks/ole-road-1.glb", "assets/tracks/ole-road-1.road", "assets/tracks/ole-road-1.rail", {  785.7f, 0.0f,  -10.0f },  90.0f },
    { "assets/tracks/ruudskogen.glb", "assets/tracks/ruudskogen.road", "assets/tracks/ruudskogen.rail", {  334.9f, 0.0f, -412.3f },  90.2f },
    { "assets/tracks/etrack4.glb", "assets/tracks/etrack4.road", "assets/tracks/etrack4.rail", { 1083.1f, 0.0f, -1007.4f },  90.0f },
};

static Model s_model;
static bool s_loaded = false;
static int s_idx = -1;
static float s_topY = 0.0f;
static Vector3 s_start = { 0.0f, 0.5f, 0.0f };
static bool *s_isRoad = NULL;
static bool *s_isRail = NULL;
static bool *s_meshAlpha = NULL;

#define TM_CELL 12.0f

typedef struct {
    float minX, minZ;
    int   cols, rows;
    int  *cellStart;
    unsigned int *entries;
    int   entryCount;
} SpaceGrid;

static SpaceGrid s_grid = { 0 };

static bool LoadMaskRel(const char *rel, int meshCount, bool **out)
{
    *out = (bool *)RL_CALLOC(sizeof(bool), (size_t)meshCount);
    char path[PATH_MAX + 64];
    FILE *f = NULL;
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(path, sizeof(path), "%s/../%s", exeDir, rel);
        f = fopen(path, "r");
        if (!f) {
            snprintf(path, sizeof(path), "%s/%s", exeDir, rel);
            f = fopen(path, "r");
        }
    }
    if (!f) f = fopen(rel, "r");
    if (!f) return false;
    int a, b;
    while (fscanf(f, "%d %d", &a, &b) == 2) {
        if (a < 0) a = 0;
        if (b >= meshCount) b = meshCount - 1;
        for (int i = a; i <= b; i++) (*out)[i] = true;
    }
    fclose(f);
    return true;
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

static void GridBuild(void)
{
    BoundingBox bb = GetModelBoundingBox(s_model);
    s_grid.minX = bb.min.x - 1.0f;
    s_grid.minZ = bb.min.z - 1.0f;
    s_grid.cols = (int)((bb.max.x - s_grid.minX + 2.0f) / TM_CELL) + 1;
    s_grid.rows = (int)((bb.max.z - s_grid.minZ + 2.0f) / TM_CELL) + 1;
    if (s_grid.cols < 1) s_grid.cols = 1;
    if (s_grid.rows < 1) s_grid.rows = 1;
    int cells = s_grid.cols * s_grid.rows;

    int *counts = (int *)RL_CALLOC((size_t)cells, sizeof(int));

    int totalTris = 0;
    for (int i = 0; i < s_model.meshCount; i++)
        totalTris += s_model.meshes[i].triangleCount;
    if (totalTris <= 0) {
        RL_FREE(counts);
        return;
    }

    // pass 1: exact per-cell counts (triangles may span any number of cells)
    int *cx0s = (int *)RL_MALLOC(sizeof(int) * (size_t)totalTris);
    int *cx1s = (int *)RL_MALLOC(sizeof(int) * (size_t)totalTris);
    int *cz0s = (int *)RL_MALLOC(sizeof(int) * (size_t)totalTris);
    int *cz1s = (int *)RL_MALLOC(sizeof(int) * (size_t)totalTris);
    int ti = 0;
    for (int i = 0; i < s_model.meshCount; i++) {
        Mesh *m = &s_model.meshes[i];
        for (int t = 0; t < m->triangleCount; t++) {
            int i0 = m->indices ? m->indices[t * 3 + 0] : t * 3 + 0;
            int i1 = m->indices ? m->indices[t * 3 + 1] : t * 3 + 1;
            int i2 = m->indices ? m->indices[t * 3 + 2] : t * 3 + 2;
            float x0 = m->vertices[i0 * 3 + 0], z0 = m->vertices[i0 * 3 + 2];
            float x1 = m->vertices[i1 * 3 + 0], z1 = m->vertices[i1 * 3 + 2];
            float x2 = m->vertices[i2 * 3 + 0], z2 = m->vertices[i2 * 3 + 2];
            float tminX = fminf(x0, fminf(x1, x2)) - 0.5f;
            float tmaxX = fmaxf(x0, fmaxf(x1, x2)) + 0.5f;
            float tminZ = fminf(z0, fminf(z1, z2)) - 0.5f;
            float tmaxZ = fmaxf(z0, fmaxf(z1, z2)) + 0.5f;
            int cx0 = (int)((tminX - s_grid.minX) / TM_CELL);
            int cx1 = (int)((tmaxX - s_grid.minX) / TM_CELL);
            int cz0 = (int)((tminZ - s_grid.minZ) / TM_CELL);
            int cz1 = (int)((tmaxZ - s_grid.minZ) / TM_CELL);
            if (cx0 < 0) cx0 = 0;
            if (cz0 < 0) cz0 = 0;
            if (cx1 >= s_grid.cols) cx1 = s_grid.cols - 1;
            if (cz1 >= s_grid.rows) cz1 = s_grid.rows - 1;
            cx0s[ti] = cx0; cx1s[ti] = cx1; cz0s[ti] = cz0; cz1s[ti] = cz1;
            ti++;
            for (int cz = cz0; cz <= cz1; cz++)
                for (int cx = cx0; cx <= cx1; cx++)
                    counts[cz * s_grid.cols + cx]++;
        }
    }

    int totalEntries = 0;
    for (int c = 0; c < cells; c++) totalEntries += counts[c];

    unsigned int *tmp = (unsigned int *)RL_MALLOC(sizeof(unsigned int) * (size_t)(totalEntries > 0 ? totalEntries : 1));
    int *tmpCell = (int *)RL_MALLOC(sizeof(int) * (size_t)(totalEntries > 0 ? totalEntries : 1));
    int n = 0;
    ti = 0;
    for (int i = 0; i < s_model.meshCount; i++) {
        Mesh *m = &s_model.meshes[i];
        for (int t = 0; t < m->triangleCount; t++) {
            unsigned int packed = ((unsigned int)i << 20) | ((unsigned int)t & 0xFFFFFu);
            for (int cz = cz0s[ti]; cz <= cz1s[ti]; cz++)
                for (int cx = cx0s[ti]; cx <= cx1s[ti]; cx++) {
                    tmp[n] = packed;
                    tmpCell[n] = cz * s_grid.cols + cx;
                    n++;
                }
            ti++;
        }
    }
    RL_FREE(cx0s); RL_FREE(cx1s); RL_FREE(cz0s); RL_FREE(cz1s);

    s_grid.cellStart = (int *)RL_MALLOC(sizeof(int) * (size_t)(cells + 1));
    int acc = 0;
    for (int c = 0; c < cells; c++) {
        s_grid.cellStart[c] = acc;
        acc += counts[c];
    }
    s_grid.cellStart[cells] = acc;
    s_grid.entryCount = acc;
    s_grid.entries = (unsigned int *)RL_MALLOC(sizeof(unsigned int) * (size_t)(acc > 0 ? acc : 1));

    int *cursor = (int *)RL_MALLOC(sizeof(int) * (size_t)cells);
    for (int c = 0; c < cells; c++) cursor[c] = s_grid.cellStart[c];
    for (int e = 0; e < n; e++)
        s_grid.entries[cursor[tmpCell[e]]++] = tmp[e];
    RL_FREE(cursor);
    RL_FREE(tmpCell);
    RL_FREE(tmp);
    RL_FREE(counts);
}

static inline void GridGetTri(unsigned int packed, Vector3 *a, Vector3 *b, Vector3 *c)
{
    int i = (int)(packed >> 20);
    int t = (int)(packed & 0xFFFFFu);
    Mesh *m = &s_model.meshes[i];
    int i0 = m->indices ? m->indices[t * 3 + 0] : t * 3 + 0;
    int i1 = m->indices ? m->indices[t * 3 + 1] : t * 3 + 1;
    int i2 = m->indices ? m->indices[t * 3 + 2] : t * 3 + 2;
    a->x = m->vertices[i0 * 3 + 0]; a->y = m->vertices[i0 * 3 + 1]; a->z = m->vertices[i0 * 3 + 2];
    b->x = m->vertices[i1 * 3 + 0]; b->y = m->vertices[i1 * 3 + 1]; b->z = m->vertices[i1 * 3 + 2];
    c->x = m->vertices[i2 * 3 + 0]; c->y = m->vertices[i2 * 3 + 1]; c->z = m->vertices[i2 * 3 + 2];
}

static inline bool GridCellOf(float x, float z, int *cx, int *cz)
{
    int ix = (int)((x - s_grid.minX) / TM_CELL);
    int iz = (int)((z - s_grid.minZ) / TM_CELL);
    if (ix < 0 || iz < 0 || ix >= s_grid.cols || iz >= s_grid.rows) return false;
    *cx = ix;
    *cz = iz;
    return true;
}

static float HeightFromGridRef(float x, float z, bool roadOnly,
                               float yRef, bool useRef)
{
    int cx, cz;
    if (!GridCellOf(x, z, &cx, &cz)) return -1000.0f;
    int c = cz * s_grid.cols + cx;
    float best = -1000.0f;
    for (int e = s_grid.cellStart[c]; e < s_grid.cellStart[c + 1]; e++) {
        unsigned int packed = s_grid.entries[e];
        int i = (int)(packed >> 20);
        if (roadOnly && !s_isRoad[i]) continue;
        Vector3 a, b, cc;
        GridGetTri(packed, &a, &b, &cc);
        float d = (b.z - cc.z) * (a.x - cc.x) + (cc.x - b.x) * (a.z - cc.z);
        if (fabsf(d) < 1e-9f) continue;
        float w0 = ((b.z - cc.z) * (x - cc.x) + (cc.x - b.x) * (z - cc.z)) / d;
        float w1 = ((cc.z - a.z) * (x - cc.x) + (a.x - cc.x) * (z - cc.z)) / d;
        float w2 = 1.0f - w0 - w1;
        const float EPS = -1e-4f;
        if (w0 < EPS || w1 < EPS || w2 < EPS) continue;
        float y = w0 * a.y + w1 * b.y + w2 * cc.y;
        if (useRef) {
            /* H1-3: capa mas cercana a la altura de referencia (coche) */
            if (best < -999.0f || fabsf(y - yRef) < fabsf(best - yRef))
                best = y;
        } else if (y > best) {
            best = y;
        }
    }
    return best;
}

static float HeightFromGridProbeRef(float x, float z, bool roadOnly,
                                    float yRef, bool useRef)
{
    float h = HeightFromGridRef(x, z, roadOnly, yRef, useRef);
    if (h > -999.0f) return h;
    static const float off[8][2] = {
        { 0.30f, 0.0f }, { -0.30f, 0.0f }, { 0.0f, 0.30f }, { 0.0f, -0.30f },
        { 0.21f, 0.21f }, { -0.21f, 0.21f }, { 0.21f, -0.21f }, { -0.21f, -0.21f },
    };
    for (int i = 0; i < 8; i++) {
        h = HeightFromGridRef(x + off[i][0], z + off[i][1], roadOnly,
                              yRef, useRef);
        if (h > -999.0f) return h;
    }
    return h;
}

static float HeightFromGridProbe(float x, float z, bool roadOnly)
{
    return HeightFromGridProbeRef(x, z, roadOnly, 0.0f, false);
}

static float HeightFromGridNearest(float x, float z, bool roadOnly)
{
    int cx, cz;
    if (!GridCellOf(x, z, &cx, &cz)) return -1000.0f;
    float bestD2 = 1e12f;
    float bestY = -1000.0f;
    for (int r = 1; r <= 4; r++) {
        bool foundInRing = false;
        for (int dz = -r; dz <= r; dz++) {
            for (int dx = -r; dx <= r; dx++) {
                if (dx > -r && dx < r && dz > -r && dz < r) continue;
                int ix = cx + dx, iz = cz + dz;
                if (ix < 0 || iz < 0 || ix >= s_grid.cols || iz >= s_grid.rows) continue;
                int c = iz * s_grid.cols + ix;
                for (int e = s_grid.cellStart[c]; e < s_grid.cellStart[c + 1]; e++) {
                    unsigned int packed = s_grid.entries[e];
                    int mi = (int)(packed >> 20);
                    if (roadOnly && !s_isRoad[mi]) continue;
                    Vector3 a, b, cc;
                    GridGetTri(packed, &a, &b, &cc);
                    const Vector3 *edge[3][2] = {
                        { &a, &b }, { &b, &cc }, { &cc, &a }
                    };
                    for (int k = 0; k < 3; k++) {
                        float ex = edge[k][1]->x - edge[k][0]->x;
                        float ez = edge[k][1]->z - edge[k][0]->z;
                        float len2 = ex * ex + ez * ez;
                        if (len2 < 1e-9f) continue;
                        float t = ((x - edge[k][0]->x) * ex
                                 + (z - edge[k][0]->z) * ez) / len2;
                        if (t < 0.0f) t = 0.0f;
                        if (t > 1.0f) t = 1.0f;
                        float qx = edge[k][0]->x + t * ex;
                        float qz = edge[k][0]->z + t * ez;
                        float d2 = (x - qx) * (x - qx) + (z - qz) * (z - qz);
                        if (d2 < bestD2) {
                            bestD2 = d2;
                            bestY = edge[k][0]->y + t * (edge[k][1]->y - edge[k][0]->y);
                            foundInRing = true;
                        }
                    }
                }
            }
        }
        if (foundInRing) break;
    }
    return bestY;
}

float TrackModelHeightAt(float x, float z)
{
    if (!s_loaded) return 0.0f;
    float road = HeightFromGridProbe(x, z, true);
    if (road > -999.0f) return road;
    road = HeightFromGridProbe(x, z, false);
    if (road > -999.0f) return road;
    road = HeightFromGridNearest(x, z, true);
    if (road > -999.0f) return road;
    return HeightFromGridNearest(x, z, false);
}

float TrackModelHeightAtRef(float x, float z, float yRef)
{
    if (!s_loaded) return 0.0f;
    float road = HeightFromGridProbeRef(x, z, true, yRef, true);
    if (road > -999.0f) return road;
    road = HeightFromGridProbeRef(x, z, false, yRef, true);
    if (road > -999.0f) return road;
    road = HeightFromGridNearest(x, z, true);
    if (road > -999.0f) return road;
    return HeightFromGridNearest(x, z, false);
}

bool TrackModelBuild(int idx)
{
    if (idx < 0 || idx >= TM_COUNT) return false;
    if (s_loaded && s_idx == idx) return true;
    TrackModelUnload();
    if (!TryOneRel(kDefs[idx].rel, &s_model)) return false;
    bool haveRoad = LoadMaskRel(kDefs[idx].roadRel, s_model.meshCount, &s_isRoad);
    if (!haveRoad) {
        for (int i = 0; i < s_model.meshCount; i++) s_isRoad[i] = true;
        TRACELOG(LOG_WARNING, "TRACK: mascara de via no encontrada para %s (todo cuenta como via)", kDefs[idx].rel);
    }
    s_isRail = NULL;
    LoadMaskRel(kDefs[idx].railRel, s_model.meshCount, &s_isRail);
    /* Hito 6 (fix aura arboles torcs): deteccion de mallas con textura
     * RGBA (copas de arbol). En el raster software (rlsw) una textura con
     * canal alfa activa blending; si esas mallas van ANTES que el terreno
     * (orden other -> road del GLB), la aura se mezcla contra el cielo y
     * ademas escribe depth, asi que el terreno posterior queda rechazado
     * y se ve el vacio a traves del arbol. TrackModelDraw separa en dos
     * pasadas usando esta marca. */
    RL_FREE(s_meshAlpha);
    s_meshAlpha = (bool *)RL_CALLOC(sizeof(bool), (size_t)s_model.meshCount);
    for (int i = 0; i < s_model.meshCount; i++) {
        Texture2D tex = s_model.materials[s_model.meshMaterial[i]]
                            .maps[MATERIAL_MAP_ALBEDO].texture;
        s_meshAlpha[i] = tex.id != 0
            && tex.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    }
    BoundingBox bb = GetModelBoundingBox(s_model);
    s_topY = bb.max.y + 5.0f;
    GridBuild();
    float y0 = TrackModelHeightAt(kDefs[idx].spawnXZ.x, kDefs[idx].spawnXZ.z);
    if (y0 < -999.0f) y0 = 0.5f;
    s_start = (Vector3){ kDefs[idx].spawnXZ.x, y0 + 0.5f, kDefs[idx].spawnXZ.z };
    char routeRel[PATH_MAX + 32];
    snprintf(routeRel, sizeof(routeRel), "%s", kDefs[idx].rel);
    char *dot = strrchr(routeRel, '.');
    if (dot && strlen(dot) >= strlen(".glb")) {
        snprintf(dot, sizeof(routeRel) - (size_t)(dot - routeRel), ".route");
        if (!RouteLoad(routeRel))
            TRACELOG(LOG_WARNING, "TRACK: ruta no encontrada para %s", routeRel);
    }
    s_loaded = true;
    s_idx = idx;
    return true;
}

void TrackModelDraw(void)
{
    if (!s_loaded) return;
    /* TM_AURA_TWOPASS=0 reproduce el camino viejo (sonda A/B del fix de
     * arboles torcs); por defecto la separacion en dos pasadas esta ON. */
    const char *envTwoPass = getenv("TM_AURA_TWOPASS");
    if (envTwoPass != NULL && envTwoPass[0] == '0') {
        DrawModel(s_model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
        TmAmbienceDraw();
        return;
    }
    /* Pasada 1: opacas (road/rail/edificios) escriben depth con normalidad.
     * Pasada 2: texturas con alfa (copas), depth-test activo y depth-write
     * desactivado: la aura se mezcla contra el terreno ya pintado en vez
     * de contra el cielo, y no bloquea el terreno que tiene detras. */
    Matrix ident = MatrixIdentity();
    for (int i = 0; i < s_model.meshCount; i++)
        if (!s_meshAlpha[i])
            DrawMesh(s_model.meshes[i],
                     s_model.materials[s_model.meshMaterial[i]], ident);
    rlDisableDepthMask();
    for (int i = 0; i < s_model.meshCount; i++)
        if (s_meshAlpha[i])
            DrawMesh(s_model.meshes[i],
                     s_model.materials[s_model.meshMaterial[i]], ident);
    rlEnableDepthMask();
    TmCrackRibbonDraw();
    TmAmbienceDraw();
}

void TrackModelUnload(void)
{
    RouteUnload();
    if (s_loaded) UnloadModel(s_model);
    if (s_grid.cellStart) RL_FREE(s_grid.cellStart);
    if (s_grid.entries) RL_FREE(s_grid.entries);
    s_grid.cellStart = NULL;
    s_grid.entries = NULL;
    s_grid.entryCount = 0;
    if (s_isRoad) RL_FREE(s_isRoad);
    if (s_isRail) RL_FREE(s_isRail);
    s_isRoad = NULL;
    s_isRail = NULL;
    if (s_meshAlpha) RL_FREE(s_meshAlpha);
    s_meshAlpha = NULL;
    s_loaded = false;
    s_idx = -1;
}

bool TrackModelActive(void)
{
    return s_loaded;
}

Model *TrackModelGet(void)
{
    return s_loaded ? &s_model : NULL;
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

void TrackModelSlopeAtRef(float x, float z, float yRef, float *sX, float *sZ)
{
    *sX = 0.0f;
    *sZ = 0.0f;
    if (!s_loaded) return;
    float e = 0.6f;
    float hx1 = TrackModelHeightAtRef(x + e, z, yRef);
    float hx0 = TrackModelHeightAtRef(x - e, z, yRef);
    float hz1 = TrackModelHeightAtRef(x, z + e, yRef);
    float hz0 = TrackModelHeightAtRef(x, z - e, yRef);
    if (hx0 < -999.0f || hx1 < -999.0f || hz0 < -999.0f || hz1 < -999.0f) return;
    *sX = (hx1 - hx0) / (2.0f * e);
    *sZ = (hz1 - hz0) / (2.0f * e);
}

bool TrackModelOnRoad(float x, float z)
{
    if (!s_loaded) return true;
    return HeightFromGridProbe(x, z, true) > -999.0f;
}

static inline void ClosestPointSeg2D(float px, float pz,
                                     float ax, float az, float bx, float bz,
                                     float *ox, float *oz)
{
    float abx = bx - ax, abz = bz - az;
    float len2 = abx * abx + abz * abz;
    float t = 0.0f;
    if (len2 > 1e-9f)
        t = ((px - ax) * abx + (pz - az) * abz) / len2;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    *ox = ax + abx * t;
    *oz = az + abz * t;
}

bool TrackModelWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (!s_loaded || !s_isRail || radius <= 0.05f) return false;
    float roadY = HeightFromGridProbe(pos.x, pos.z, true);
    float wallBase = (roadY > -999.0f) ? roadY + 0.9f : pos.y - 0.9f;
    int cx, cz;
    if (!GridCellOf(pos.x, pos.z, &cx, &cz)) return false;
    bool hit = false;
    float bestPen = -1.0f;
    Vector2 bestN = { 0.0f, 0.0f };
    for (int dz = -1; dz <= 1; dz++) {
        for (int dx = -1; dx <= 1; dx++) {
            int ix = cx + dx, iz = cz + dz;
            if (ix < 0 || iz < 0 || ix >= s_grid.cols || iz >= s_grid.rows) continue;
            int c = iz * s_grid.cols + ix;
            for (int e = s_grid.cellStart[c]; e < s_grid.cellStart[c + 1]; e++) {
                unsigned int packed = s_grid.entries[e];
                int i = (int)(packed >> 20);
                if (!s_isRail[i]) continue;
                Vector3 a, b, cc;
                GridGetTri(packed, &a, &b, &cc);
                if (fmaxf(a.y, fmaxf(b.y, cc.y)) < wallBase) continue;
                if (fminf(a.y, fminf(b.y, cc.y)) > pos.y + 1.2f) continue;
                float qx = pos.x, qz = pos.z;
                float tx, tz, d2;
                float bestD2 = 1e30f, ox = 0.0f, oz = 0.0f;
                ClosestPointSeg2D(qx, qz, a.x, a.z, b.x, b.z, &tx, &tz);
                d2 = (qx - tx) * (qx - tx) + (qz - tz) * (qz - tz);
                if (d2 < bestD2) { bestD2 = d2; ox = tx; oz = tz; }
                ClosestPointSeg2D(qx, qz, b.x, b.z, cc.x, cc.z, &tx, &tz);
                d2 = (qx - tx) * (qx - tx) + (qz - tz) * (qz - tz);
                if (d2 < bestD2) { bestD2 = d2; ox = tx; oz = tz; }
                ClosestPointSeg2D(qx, qz, cc.x, cc.z, a.x, a.z, &tx, &tz);
                d2 = (qx - tx) * (qx - tx) + (qz - tz) * (qz - tz);
                if (d2 < bestD2) { bestD2 = d2; ox = tx; oz = tz; }
                float dist = sqrtf(bestD2);
                if (dist < radius) {
                    float nx = qx - ox, nz = qz - oz;
                    float len = sqrtf(nx * nx + nz * nz);
                    if (len < 1e-5f) {
                        Vector3 e1 = { b.x - a.x, b.y - a.y, b.z - a.z };
                        Vector3 e2 = { cc.x - a.x, cc.y - a.y, cc.z - a.z };
                        Vector3 n = { e1.y * e2.z - e1.z * e2.y,
                                      e1.z * e2.x - e1.x * e2.z,
                                      e1.x * e2.y - e1.y * e2.x };
                        nx = n.x;
                        nz = n.z;
                        len = sqrtf(nx * nx + nz * nz);
                        if (len < 1e-5f) continue;
                    }
                    nx /= len;
                    nz /= len;
                    float pen = radius - dist;
                    if (pen > bestPen) {
                        bestPen = pen;
                        bestN = (Vector2){ nx, nz };
                        hit = true;
                    }
                }
            }
        }
    }
    if (!hit && radius > 0.05f
        && TmTrafficHit(pos.x, pos.z, radius, &bestN, &bestPen))
        hit = true;
    if (hit) {
        *normal = bestN;
        *pen = bestPen;
    }
    return hit;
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

float TrackModelProgressAt(float x, float z, float *distOut)
{
    return RouteProgressAt(x, z, distOut);
}

void TrackModelProgressReset(void)
{
    RouteResetHint();
}

float TrackModelLapLength(void)
{
    return RouteLength();
}


/* ---- F2 (peticion admin): clima y trafico en pistas TORCS ----
 * Las condiciones del selector (hora/clima/trafico) solo afectaban al
 * mundo japon (API JaponSet*). Aqui las pistas modelo reciben:
 *  - hora: cielo/tinte via JaponSkyPalette (main.c colorea el fondo);
 *  - clima: lluvia 3D propia (JaponRainLevel ya refleja clima_sel por
 *    SelectApplyRaceAmbience) con suelo TrackModelHeightAt;
 *  - trafico: coches low-poly (ModelDrawPlaceholder) siguiendo la ruta
 *    (.route) con colision circular en TrackModelWallHit.
 */
typedef struct { float idx; float spd; } TmTrafficCar;
#define TM_TRAFFIC_MAX 10
static TmTrafficCar s_tmc[TM_TRAFFIC_MAX];
static int s_tmcN = 0;
static float s_tmSegLen = 1.0f;

typedef struct { Vector3 p; float spd; } TmRainDrop;
#define TM_RAIN_N 150
static TmRainDrop s_tmrain[TM_RAIN_N];
static bool s_tmrainSeeded = false;
static Vector3 s_tmListener = { 0, 0, 0 };

void TrackModelSetListener(Vector3 p) { s_tmListener = p; }

static int TmTrafficTargetCount(void)
{
    int t = SaveGetOptionInt("trafico_sel", 0);
    if (t == 1) return 0;                       /* OFF */
    if (t == 2) return 4;                       /* LIGERO */
    if (t >= 3) return TM_TRAFFIC_MAX;          /* DENSO */
    /* AUTO: densidad ligera por defecto */
    return 4;
}

static void TmTrafficSetup(void)
{
    s_tmcN = 0;
    if (!RouteActive() || RouteCount() < 8) return;
    int want = TmTrafficTargetCount();
    if (want > TM_TRAFFIC_MAX) want = TM_TRAFFIC_MAX;
    unsigned int seed = 12345u + (unsigned int)s_idx * 977u;
    for (int k = 0; k < want; k++) {
        seed = seed * 1664525u + 1013904223u;
        float fr = (float)(seed >> 8 & 0xFFFF) / 65535.0f;
        s_tmc[s_tmcN].idx = fr * (float)RouteCount();
        seed = seed * 1664525u + 1013904223u;
        float v = (float)(seed >> 8 & 0xFFFF) / 65535.0f;
        s_tmc[s_tmcN].spd = (11.0f + 9.0f * v);   /* 11..20 m/s */
        s_tmcN++;
    }
}

static Vector3 TmRoutePos(float idxF, float *yawOut)
{
    int n = RouteCount();
    int i0 = (int)idxF % n;
    int i1 = (i0 + 1) % n;
    float f = idxF - floorf(idxF);
    Vector3 a = RoutePointAt(i0), b = RoutePointAt(i1);
    if (yawOut != NULL)
        *yawOut = atan2f(b.x - a.x, b.z - a.z);
    return (Vector3){ a.x + (b.x - a.x) * f,
                      a.y + (b.y - a.y) * f,
                      a.z + (b.z - a.z) * f };
}

/* --- Cinta anti-grietas (fallas graficas Torcs, queja 2026-12-12) ---
 * Tira de asfalto a lo largo de la .route, 15 cm por debajo de la via:
 * rellena los huecos geometricos de los GLB de Torcs (medidos: hasta 10%
 * del corredor en aalborg, 2.8% en ole-road-1). Modo inmediato rlgl: los
 * meshes construidos en runtime no pintan en el raster software (RLSW);
 * el camino inmediato (el de rshapes) si. Doble winding: rlglInit activa
 * backface culling y se desactiva solo durante la cinta. */
#define TM_RIBBON_W_MIN  2.5f
#define TM_RIBBON_DROP   0.15f

/* Anchura adaptativa: la cinta nunca debe asomar fuera de la via (en las
 * pistas Torcs la calzada es estrecha); se mide con TrackModelOnRoad una
 * vez por pista y queda cacheada en s_ribbonW. */
static float *s_ribbonW = NULL;
static float *s_ribbonD = NULL;
static int s_ribbonWIdx = -1;

static float TmRibbonWidth(int i)
{
    const float steps[] = { 7.5f, 6.5f, 5.5f, 4.5f, 3.5f, 2.5f };
    Vector3 p = RoutePointAt(i);
    Vector3 a = RoutePointAt((i - 1 + RouteCount()) % RouteCount());
    Vector3 b = RoutePointAt((i + 1) % RouteCount());
    float dx = b.x - a.x, dz = b.z - a.z;
    float len = sqrtf(dx * dx + dz * dz);
    if (len < 1e-4f) len = 1.0f;
    float nx = -dz / len, nz = dx / len;
    for (int k = 0; k < 6; k++) {
        float w = steps[k];
        if (TrackModelOnRoad(p.x + nx * w, p.z + nz * w) &&
            TrackModelOnRoad(p.x - nx * w, p.z - nz * w))
            return w;
    }
    return TM_RIBBON_W_MIN;
}

static void TmCrackRibbonDraw(void)
{
    int n = RouteCount();
    if (!s_loaded || n < 8) return;
    if (s_ribbonWIdx != s_idx || s_ribbonW == NULL) {
        RL_FREE(s_ribbonW);
        RL_FREE(s_ribbonD);
        s_ribbonW = (float *)RL_MALLOC(sizeof(float) * (size_t)n);
        s_ribbonD = (float *)RL_MALLOC(sizeof(float) * (size_t)n);
        for (int i = 0; i < n; i++) {
            s_ribbonW[i] = TmRibbonWidth(i);
            /* Profundidad adaptativa: donde la via queda por debajo de la
             * ruta (ole-road-1: hasta -0.57 m) la cinta a -0.15 fijo se
             * pintaria ENCIMA de la calzada; se hunde bajo el minimo local. */
            float dy[3];
            for (int k = 0; k < 3; k++) {
                Vector3 r = RoutePointAt((i - 1 + k + n) % n);
                dy[k] = TrackModelHeightAt(r.x, r.z) - r.y;
            }
            float dmin = dy[0];
            if (dy[1] < dmin) dmin = dy[1];
            if (dy[2] < dmin) dmin = dy[2];
            s_ribbonD[i] = TM_RIBBON_DROP + (dmin < 0.0f ? -dmin : 0.0f) + 0.02f;
        }
        s_ribbonWIdx = s_idx;
    }
    rlDisableBackfaceCulling();
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_TRIANGLES);
    rlColor4ub(52, 52, 56, 255);
    for (int i = 0; i < n; i++) {
        Vector3 p = RoutePointAt(i);
        Vector3 a = RoutePointAt((i - 1 + n) % n);
        Vector3 b = RoutePointAt((i + 1) % n);
        float dx = b.x - a.x, dz = b.z - a.z;
        float len = sqrtf(dx * dx + dz * dz);
        if (len < 1e-4f) len = 1.0f;
        float nx = -dz / len, nz = dx / len;
        float y = p.y - s_ribbonD[i];
        Vector3 q = RoutePointAt((i + 1) % n);
        float y2 = q.y - s_ribbonD[(i + 1) % n];
        float w0 = s_ribbonW[i];
        float l0x = p.x + nx * w0, l0z = p.z + nz * w0;
        float r0x = p.x - nx * w0, r0z = p.z - nz * w0;
        Vector3 b2 = RoutePointAt((i + 2) % n);
        float dx2 = b2.x - p.x, dz2 = b2.z - p.z;
        float len2 = sqrtf(dx2 * dx2 + dz2 * dz2);
        if (len2 < 1e-4f) len2 = 1.0f;
        float nx2 = -dz2 / len2, nz2 = dx2 / len2;
        float w1 = s_ribbonW[(i + 1) % n];
        float l1x = q.x + nx2 * w1, l1z = q.z + nz2 * w1;
        float r1x = q.x - nx2 * w1, r1z = q.z - nz2 * w1;
        rlVertex3f(l0x, y, l0z); rlVertex3f(r0x, y, r0z); rlVertex3f(l1x, y2, l1z);
        rlVertex3f(r0x, y, r0z); rlVertex3f(r1x, y2, r1z); rlVertex3f(l1x, y2, l1z);
        rlVertex3f(l1x, y2, l1z); rlVertex3f(r0x, y, r0z); rlVertex3f(l0x, y, l0z);
        rlVertex3f(r1x, y2, r1z); rlVertex3f(l1x, y2, l1z); rlVertex3f(r0x, y, r0z);
    }
    rlEnd();
    rlSetTexture(0);
    rlEnableBackfaceCulling();
}

void TrackModelRibbonTestReset(void)
{
    RL_FREE(s_ribbonW);
    RL_FREE(s_ribbonD);
    s_ribbonW = NULL;
    s_ribbonD = NULL;
    s_ribbonWIdx = -1;
}


static void TmAmbienceDraw(void)
{
    float dt = GetFrameTime();
    float rain = JaponRainLevel();

    /* lluvia 3D alrededor del listener */
    if (rain > 0.01f) {
        if (!s_tmrainSeeded) {
            for (int i = 0; i < TM_RAIN_N; i++) {
                float a = (float)(i * 47) * 0.61f;
                float r = 4.0f + (float)(i % 24);
                float x = s_tmListener.x + cosf(a) * r;
                float z = s_tmListener.z + sinf(a) * r;
                float gy = TrackModelHeightAt(x, z);
                if (gy < -999.0f) gy = 0.0f;
                s_tmrain[i].p = (Vector3){ x, gy + 3.0f + (float)(i % 19), z };
                s_tmrain[i].spd = 9.0f + (float)(i % 5);
            }
            s_tmrainSeeded = true;
        }
        unsigned char al = (unsigned char)(rain * 110.0f);
        Color rc = { 188, 205, 230, al };
        for (int i = 0; i < TM_RAIN_N; i++) {
            TmRainDrop *d = &s_tmrain[i];
            d->p.y -= d->spd * dt;
            d->p.x += 2.2f * dt;
            float g = TrackModelHeightAt(d->p.x, d->p.z);
            if (d->p.y < g) {
                float a = (float)((i * 131 + (int)d->p.x) & 0x7F) / 127.0f
                          * 2.0f * PI;
                float r = 4.0f + (float)((i * 29 + (int)d->p.z) & 0x17);
                d->p.x = s_tmListener.x + cosf(a) * r;
                d->p.z = s_tmListener.z + sinf(a) * r;
                if (g < -999.0f) g = 0.0f;
                d->p.y = g + 14.0f + 8.0f * (float)((i * 17) & 0xF) / 15.0f;
            }
            float dx = d->p.x - s_tmListener.x;
            float dz = d->p.z - s_tmListener.z;
            if (dx * dx + dz * dz > 32.0f * 32.0f) continue;
            DrawCube(d->p, 0.045f, 1.3f, 0.045f, rc);
        }
    } else {
        s_tmrainSeeded = false;
    }

    /* trafico sobre la ruta */
    int want = TmTrafficTargetCount();
    if (s_tmcN != want) TmTrafficSetup();
    if (s_tmcN > 0) {
        /* longitud media de segmento para pasar de m/s a puntos/s */
        if (RouteCount() >= 2) {
            Vector3 p0 = RoutePointAt(0), p1 = RoutePointAt(1);
            float dx = p1.x - p0.x, dz = p1.z - p0.z;
            float l = sqrtf(dx * dx + dz * dz);
            if (l > 0.01f) s_tmSegLen = l;
        }
        for (int k = 0; k < s_tmcN; k++) {
            TmTrafficCar *c = &s_tmc[k];
            c->idx += c->spd / s_tmSegLen * dt;
            if (c->idx >= (float)RouteCount()) c->idx -= (float)RouteCount();
            float yaw = 0.0f;
            Vector3 p = TmRoutePos(c->idx, &yaw);
            rlPushMatrix();
            rlTranslatef(p.x, p.y + 0.02f, p.z);
            rlRotatef(yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
            rlScalef(0.85f, 0.85f, 0.85f);
            ModelDrawPlaceholder((Color){ 138, 140, 150, 255 });
            rlPopMatrix();
        }
    }
}

/* colision circular del jugador con el trafico (patron TrafficCollide) */
static bool TmTrafficHit(float x, float z, float radius, Vector2 *normal,
                         float *pen)
{
    if (s_tmcN <= 0 || !RouteActive()) return false;
    bool hit = false;
    for (int k = 0; k < s_tmcN; k++) {
        Vector3 p = TmRoutePos(s_tmc[k].idx, NULL);
        float dx = x - p.x, dz = z - p.z;
        float rr = radius + 1.15f;
        float d2 = dx * dx + dz * dz;
        if (d2 >= rr * rr || d2 < 1e-8f) continue;
        float d = sqrtf(d2);
        *normal = (Vector2){ dx / d, dz / d };
        *pen = rr - d;
        hit = true;
    }
    return hit;
}
