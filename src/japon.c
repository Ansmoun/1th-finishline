#define _POSIX_C_SOURCE 200809L
#include "japon.h"
#include "rlgl.h"
#include "raymath.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JPN_CHUNK_SIZE 256.0f
#define JPN_CHUNK_N 27
#define JPN_STEP JPN_HM_PX
#define JPN_DIM 33
#define JPN_WALL_LIMIT (JPN_ROAD_HALF + JPN_WALL_MARGIN)
#define JPN_FOG_DIST 900.0f
#define JPN_CULL_DIST (JPN_FOG_DIST + 200.0f)
#define JPN_HASH_CELL 32.0f
#define JPN_HASH_DIM 217

#define JPN_ASSET_DIR "assets/mundo_japon/"

typedef struct {
    float *verts;
    float *uvs;
    unsigned char *colors;
    unsigned short *indices;
    int vCount, iCount, vCap, iCap;
} MeshBuilder;

typedef struct {
    float base;
    float h;
    int n;
    float *poly;
} BldDef;

static unsigned short *s_hm = NULL;
static bool s_dataLoaded = false;

static Vector2 *s_routeP = NULL;
static float *s_routeY = NULL;
static float *s_routeS = NULL;
static unsigned char *s_routeWall = NULL;
static int s_routeN = 0;
static float s_routeLen = 0.0f;

static int s_hashStart[JPN_HASH_DIM * JPN_HASH_DIM + 1];
static int *s_hashItems = NULL;
static int s_hashItemCount = 0;

static BldDef *s_blds = NULL;
static int s_bldN = 0;

static Model s_chunks[JPN_CHUNK_N * JPN_CHUNK_N];
static Model s_decor[JPN_CHUNK_N * JPN_CHUNK_N];
static bool s_chunkBuilt[JPN_CHUNK_N * JPN_CHUNK_N];
static Model s_ribbon;
static bool s_ribbonLoaded = false;
static Model s_rails;
static bool s_railsLoaded = false;
static Model s_buildings;
static bool s_buildingsLoaded = false;
static Texture2D s_groundTex;
static bool s_groundTexLoaded = false;
static Texture2D s_roadTex;
static bool s_roadTexLoaded = false;

static Vector3 s_start;
static float s_startYaw;
static float s_progressHint;
static Vector3 s_listener;

static float HmDecode(unsigned short v)
{
    return JPN_HMIN + ((float)v / 65535.0f) * (JPN_HMAX - JPN_HMIN);
}

static float HmNode(int ix, int iz)
{
    if (ix < 0) ix = 0;
    if (iz < 0) iz = 0;
    if (ix > JPN_HM_DIM - 1) ix = JPN_HM_DIM - 1;
    if (iz > JPN_HM_DIM - 1) iz = JPN_HM_DIM - 1;
    return HmDecode(s_hm[iz * JPN_HM_DIM + ix]);
}

static float JapHeightRaw(float x, float z)
{
    if (!s_dataLoaded) return 0.0f;
    float fx = (x - JPN_WIN_X0) / JPN_HM_PX - 0.5f;
    float fz = (z - JPN_WIN_Z0) / JPN_HM_PX - 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fz < 0.0f) fz = 0.0f;
    if (fx > JPN_HM_DIM - 1.001f) fx = JPN_HM_DIM - 1.001f;
    if (fz > JPN_HM_DIM - 1.001f) fz = JPN_HM_DIM - 1.001f;
    int ix = (int)fx;
    int iz = (int)fz;
    float tx = fx - ix;
    float tz = fz - iz;
    float h00 = HmNode(ix, iz);
    float h10 = HmNode(ix + 1, iz);
    float h01 = HmNode(ix, iz + 1);
    float h11 = HmNode(ix + 1, iz + 1);
    if (tx + tz <= 1.0f) {
        return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
    }
    return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
}

static int HashIdx(float x, float z)
{
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    if (cx < 0) cx = 0;
    if (cz < 0) cz = 0;
    if (cx >= JPN_HASH_DIM) cx = JPN_HASH_DIM - 1;
    if (cz >= JPN_HASH_DIM) cz = JPN_HASH_DIM - 1;
    return cz * JPN_HASH_DIM + cx;
}

static void BuildHash(void)
{
    for (int i = 0; i <= JPN_HASH_DIM * JPN_HASH_DIM; i++) s_hashStart[i] = 0;
    for (int i = 0; i < s_routeN; i++) {
        s_hashStart[HashIdx(s_routeP[i].x, s_routeP[i].y) + 1]++;
    }
    for (int i = 0; i < JPN_HASH_DIM * JPN_HASH_DIM; i++) {
        s_hashStart[i + 1] += s_hashStart[i];
    }
    if (s_hashItems) free(s_hashItems);
    s_hashItems = (int *)malloc(sizeof(int) * (size_t)(s_routeN > 0 ? s_routeN : 1));
    s_hashItemCount = s_routeN;
    int *cursor = (int *)malloc(sizeof(int) * (size_t)(JPN_HASH_DIM * JPN_HASH_DIM));
    for (int i = 0; i < JPN_HASH_DIM * JPN_HASH_DIM; i++) cursor[i] = s_hashStart[i];
    for (int i = 0; i < s_routeN; i++) {
        int c = HashIdx(s_routeP[i].x, s_routeP[i].y);
        s_hashItems[cursor[c]++] = i;
    }
    free(cursor);
}

typedef struct {
    int idx;
    float dist;
    float lateral;
    float along;
} RoadHit;

static void RoadQuery(float x, float z, RoadHit *out)
{
    out->idx = -1;
    out->dist = 1e9f;
    out->lateral = 0.0f;
    out->along = 0.0f;
    if (!s_dataLoaded || s_routeN < 2) return;
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    int best = -1;
    float bestD2 = 1e18f;
    for (int nz = cz - 1; nz <= cz + 1; nz++) {
        for (int nx = cx - 1; nx <= cx + 1; nx++) {
            if (nx < 0 || nz < 0 || nx >= JPN_HASH_DIM || nz >= JPN_HASH_DIM) continue;
            int cell = nz * JPN_HASH_DIM + nx;
            for (int k = s_hashStart[cell]; k < s_hashStart[cell + 1]; k++) {
                int i = s_hashItems[k];
                float dx = s_routeP[i].x - x;
                float dz = s_routeP[i].y - z;
                float d2 = dx * dx + dz * dz;
                if (d2 < bestD2) {
                    bestD2 = d2;
                    best = i;
                }
            }
        }
    }
    if (best < 0) return;
    float bestSegD2 = bestD2;
    int bestSegA = -1;
    for (int s = best - 1; s <= best; s++) {
        if (s < 0 || s >= s_routeN - 1) continue;
        float ax = s_routeP[s].x, az = s_routeP[s].y;
        float bx = s_routeP[s + 1].x, bz = s_routeP[s + 1].y;
        float ex = bx - ax, ez = bz - az;
        float len2 = ex * ex + ez * ez;
        if (len2 < 1e-9f) continue;
        float t = ((x - ax) * ex + (z - az) * ez) / len2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float px = ax + ex * t;
        float pz = az + ez * t;
        float dx = x - px, dz = z - pz;
        float d2 = dx * dx + dz * dz;
        if (d2 < bestSegD2) {
            bestSegD2 = d2;
            bestSegA = s;
            out->along = s_routeS[s] + t * (s_routeS[s + 1] - s_routeS[s]);
            float cross = ex * (z - az) - ez * (x - ax);
            out->lateral = sqrtf(d2) * ((cross > 0.0f) ? 1.0f : -1.0f);
        }
    }
    if (bestSegA < 0) {
        out->idx = best;
        out->dist = sqrtf(bestD2);
        out->along = s_routeS[best];
        int a = best > 0 ? best - 1 : best;
        int b = best < s_routeN - 1 ? best + 1 : best;
        float ex = s_routeP[b].x - s_routeP[a].x;
        float ez = s_routeP[b].y - s_routeP[a].y;
        float cross = ex * (z - s_routeP[a].y) - ez * (x - s_routeP[a].x);
        out->lateral = sqrtf(bestD2) * ((cross > 0.0f) ? 1.0f : -1.0f);
        return;
    }
    out->idx = bestSegA;
    out->dist = sqrtf(bestSegD2);
}

static Color FogColor(float x, float z)
{
    float dx = x - s_listener.x;
    float dz = z - s_listener.z;
    float d = sqrtf(dx * dx + dz * dz);
    float t = (d - 90.0f) / (JPN_FOG_DIST - 90.0f);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    Color sky = { 135, 206, 235, 255 };
    Color ground = { 255, 255, 255, 255 };
    ground.r = (unsigned char)(ground.r + (sky.r - ground.r) * t);
    ground.g = (unsigned char)(ground.g + (sky.g - ground.g) * t);
    ground.b = (unsigned char)(ground.b + (sky.b - ground.b) * t);
    return ground;
}

static void MeshComputeNormalsFlat(Mesh *mesh)
{
    int tris = mesh->triangleCount;
    float *normals = (float *)RL_CALLOC((size_t)mesh->vertexCount * 3, sizeof(float));
    for (int t = 0; t < tris; t++) {
        int i0 = mesh->indices[t * 3 + 0];
        int i1 = mesh->indices[t * 3 + 1];
        int i2 = mesh->indices[t * 3 + 2];
        float ax = mesh->vertices[i1 * 3 + 0] - mesh->vertices[i0 * 3 + 0];
        float ay = mesh->vertices[i1 * 3 + 1] - mesh->vertices[i0 * 3 + 1];
        float az = mesh->vertices[i1 * 3 + 2] - mesh->vertices[i0 * 3 + 2];
        float bx = mesh->vertices[i2 * 3 + 0] - mesh->vertices[i0 * 3 + 0];
        float by = mesh->vertices[i2 * 3 + 1] - mesh->vertices[i0 * 3 + 1];
        float bz = mesh->vertices[i2 * 3 + 2] - mesh->vertices[i0 * 3 + 2];
        float nx = ay * bz - az * by;
        float ny = az * bx - ax * bz;
        float nz = ax * by - ay * bx;
        for (int k = 0; k < 3; k++) {
            int i = mesh->indices[t * 3 + k];
            normals[i * 3 + 0] += nx;
            normals[i * 3 + 1] += ny;
            normals[i * 3 + 2] += nz;
        }
    }
    for (int i = 0; i < mesh->vertexCount; i++) {
        float nx = normals[i * 3 + 0], ny = normals[i * 3 + 1], nz = normals[i * 3 + 2];
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        if (len > 1e-9f) {
            normals[i * 3 + 0] = nx / len;
            normals[i * 3 + 1] = ny / len;
            normals[i * 3 + 2] = nz / len;
        } else {
            normals[i * 3 + 1] = 1.0f;
        }
    }
    mesh->normals = normals;
}

static void MB_Init(MeshBuilder *mb)
{
    mb->vCap = 8192;
    mb->iCap = 16384;
    mb->vCount = 0;
    mb->iCount = 0;
    mb->verts = (float *)RL_MALLOC(sizeof(float) * (size_t)mb->vCap * 3);
    mb->uvs = (float *)RL_MALLOC(sizeof(float) * (size_t)mb->vCap * 2);
    mb->colors = (unsigned char *)RL_MALLOC((size_t)mb->vCap * 4);
    mb->indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mb->iCap);
}

static void MB_GrowV(MeshBuilder *mb, int need)
{
    if (mb->vCount + need <= mb->vCap) return;
    while (mb->vCap < mb->vCount + need) mb->vCap *= 2;
    mb->verts = (float *)realloc(mb->verts, sizeof(float) * (size_t)mb->vCap * 3);
    mb->uvs = (float *)realloc(mb->uvs, sizeof(float) * (size_t)mb->vCap * 2);
    mb->colors = (unsigned char *)realloc(mb->colors, (size_t)mb->vCap * 4);
}

static void MB_GrowI(MeshBuilder *mb, int need)
{
    if (mb->iCount + need <= mb->iCap) return;
    while (mb->iCap < mb->iCount + need) mb->iCap *= 2;
    mb->indices = (unsigned short *)realloc(mb->indices, sizeof(unsigned short) * (size_t)mb->iCap);
}

static int MB_Vert(MeshBuilder *mb, float x, float y, float z, Color c)
{
    MB_GrowV(mb, 1);
    int v = mb->vCount++;
    mb->verts[v * 3 + 0] = x;
    mb->verts[v * 3 + 1] = y;
    mb->verts[v * 3 + 2] = z;
    mb->uvs[v * 2 + 0] = 0.0f;
    mb->uvs[v * 2 + 1] = 0.0f;
    Color f = FogColor(x, z);
    mb->colors[v * 4 + 0] = (unsigned char)(c.r * f.r / 255);
    mb->colors[v * 4 + 1] = (unsigned char)(c.g * f.g / 255);
    mb->colors[v * 4 + 2] = (unsigned char)(c.b * f.b / 255);
    mb->colors[v * 4 + 3] = 255;
    return v;
}

static void MB_Tri(MeshBuilder *mb, int a, int b, int c)
{
    MB_GrowI(mb, 3);
    mb->indices[mb->iCount++] = (unsigned short)a;
    mb->indices[mb->iCount++] = (unsigned short)b;
    mb->indices[mb->iCount++] = (unsigned short)c;
}

static void MB_AddBox(MeshBuilder *mb, float cx, float cy, float cz,
                      float hx, float hy, float hz, Color c)
{
    static const float kN[6][3] = {
        { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
    };
    static const float kU[6][3] = {
        { 0, 0, -1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 }
    };
    static const float kV[6][3] = {
        { 0, 1, 0 }, { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1, 0 }
    };
    for (int f = 0; f < 6; f++) {
        float nx = kN[f][0], ny = kN[f][1], nz = kN[f][2];
        float ux = kU[f][0], uy = kU[f][1], uz = kU[f][2];
        float vx = kV[f][0], vy = kV[f][1], vz = kV[f][2];
        float hn = fabsf(nx) * hx + fabsf(ny) * hy + fabsf(nz) * hz;
        float hu = fabsf(ux) * hx + fabsf(uy) * hy + fabsf(uz) * hz;
        float hv = fabsf(vx) * hx + fabsf(vy) * hy + fabsf(vz) * hz;
        int corner[4];
        const float sg[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
        for (int k = 0; k < 4; k++) {
            float px = cx + nx * hn + ux * hu * sg[k][0] + vx * hv * sg[k][1];
            float py = cy + ny * hn + uy * hu * sg[k][0] + vy * hv * sg[k][1];
            float pz = cz + nz * hn + uz * hu * sg[k][0] + vz * hv * sg[k][1];
            corner[k] = MB_Vert(mb, px, py, pz, c);
        }
        MB_Tri(mb, corner[0], corner[1], corner[2]);
        MB_Tri(mb, corner[0], corner[2], corner[3]);
    }
}

static void MB_AddPyramid(MeshBuilder *mb, float cx, float baseY, float cz,
                          float hx, float h, Color c)
{
    int apex = MB_Vert(mb, cx, baseY + h, cz, c);
    int base[4];
    base[0] = MB_Vert(mb, cx - hx, baseY, cz - hx, c);
    base[1] = MB_Vert(mb, cx + hx, baseY, cz - hx, c);
    base[2] = MB_Vert(mb, cx + hx, baseY, cz + hx, c);
    base[3] = MB_Vert(mb, cx - hx, baseY, cz + hx, c);
    for (int f = 0; f < 4; f++) MB_Tri(mb, base[(f + 1) & 3], base[f], apex);
}

static bool MB_Build(MeshBuilder *mb, Model *out)
{
    if (mb->iCount < 3) return false;
    Mesh mesh = { 0 };
    mesh.vertexCount = mb->vCount;
    mesh.triangleCount = mb->iCount / 3;
    mesh.vertices = mb->verts;
    mesh.texcoords = mb->uvs;
    mesh.colors = mb->colors;
    mesh.indices = mb->indices;
    MeshComputeNormalsFlat(&mesh);
    UploadMesh(&mesh, false);
    *out = LoadModelFromMesh(mesh);
    return true;
}

bool JaponLoadData(void)
{
    if (s_dataLoaded) return true;
    char path[256];
    snprintf(path, sizeof(path), JPN_ASSET_DIR "heightmap.u16");
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t n = (size_t)JPN_HM_DIM * JPN_HM_DIM;
    s_hm = (unsigned short *)malloc(n * sizeof(unsigned short));
    if (!s_hm || fread(s_hm, sizeof(unsigned short), n, f) != n) {
        fclose(f);
        return false;
    }
    fclose(f);

    snprintf(path, sizeof(path), JPN_ASSET_DIR "roads.bin");
    f = fopen(path, "rb");
    if (!f) return false;
    unsigned int cnt = 0;
    if (fread(&cnt, 4, 1, f) != 1 || cnt == 0 || cnt > 200000u) {
        fclose(f);
        return false;
    }
    s_routeN = (int)cnt;
    s_routeP = (Vector2 *)malloc(sizeof(Vector2) * (size_t)s_routeN);
    s_routeY = (float *)malloc(sizeof(float) * (size_t)s_routeN);
    s_routeS = (float *)malloc(sizeof(float) * (size_t)s_routeN);
    s_routeWall = (unsigned char *)malloc((size_t)s_routeN);
    for (int i = 0; i < s_routeN; i++) {
        float rec[4];
        if (fread(rec, sizeof(float), 4, f) != 4 ||
            fread(&s_routeWall[i], 1, 1, f) != 1) {
            fclose(f);
            return false;
        }
        s_routeP[i].x = rec[0];
        s_routeP[i].y = rec[1];
        s_routeY[i] = rec[2];
        s_routeS[i] = rec[3];
    }
    fclose(f);
    s_routeLen = s_routeS[s_routeN - 1];
    BuildHash();

    snprintf(path, sizeof(path), JPN_ASSET_DIR "buildings.bin");
    f = fopen(path, "rb");
    if (!f) return false;
    if (fread(&cnt, 4, 1, f) != 1) {
        fclose(f);
        return false;
    }
    s_bldN = (int)cnt;
    s_blds = (BldDef *)malloc(sizeof(BldDef) * (size_t)(s_bldN > 0 ? s_bldN : 1));
    for (int i = 0; i < s_bldN; i++) {
        unsigned int m = 0;
        if (fread(&m, 4, 1, f) != 1 || m < 3 || m > 64u) {
            fclose(f);
            return false;
        }
        float rec[2];
        if (fread(rec, sizeof(float), 2, f) != 2) {
            fclose(f);
            return false;
        }
        s_blds[i].base = rec[0];
        s_blds[i].h = rec[1];
        s_blds[i].n = (int)m;
        s_blds[i].poly = (float *)malloc(sizeof(float) * 2u * m);
        if (fread(s_blds[i].poly, sizeof(float), 2u * m, f) != 2u * m) {
            fclose(f);
            return false;
        }
    }
    fclose(f);

    s_start.x = JPN_START_X;
    s_start.y = JapHeightRaw(JPN_START_X, JPN_START_Z) + 0.5f;
    s_start.z = JPN_START_Z;
    s_startYaw = JPN_START_YAW;
    s_progressHint = 0.0f;
    s_listener = s_start;
    s_dataLoaded = true;
    return true;
}

void JaponDataUnload(void)
{
    if (!s_dataLoaded) return;
    free(s_hm);
    s_hm = NULL;
    free(s_routeP);
    s_routeP = NULL;
    free(s_routeY);
    s_routeY = NULL;
    free(s_routeS);
    s_routeS = NULL;
    free(s_routeWall);
    s_routeWall = NULL;
    free(s_hashItems);
    s_hashItems = NULL;
    s_hashItemCount = 0;
    for (int i = 0; i < s_bldN; i++) free(s_blds[i].poly);
    free(s_blds);
    s_blds = NULL;
    s_bldN = 0;
    s_routeN = 0;
    s_routeLen = 0.0f;
    s_dataLoaded = false;
}

static bool BuildChunk(int ci, int cj)
{
    int slot = cj * JPN_CHUNK_N + ci;
    int dim = JPN_DIM;
    int verts = dim * dim;
    int quads = dim - 1;
    float ox = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float oz = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;

    Mesh mesh = { 0 };
    mesh.vertexCount = verts;
    mesh.triangleCount = quads * quads * 2;
    mesh.vertices = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 3);
    mesh.texcoords = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 2);
    mesh.indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mesh.triangleCount * 3);
    mesh.colors = (unsigned char *)RL_MALLOC(sizeof(unsigned char) * (size_t)verts * 4);

    for (int j = 0; j < dim; j++) {
        for (int i = 0; i < dim; i++) {
            int v = j * dim + i;
            float x = ox + i * JPN_STEP;
            float z = oz + j * JPN_STEP;
            int gx = ci * (dim - 1) + i;
            int gz = cj * (dim - 1) + j;
            float y = HmNode(gx, gz);
            mesh.vertices[v * 3 + 0] = x;
            mesh.vertices[v * 3 + 1] = y;
            mesh.vertices[v * 3 + 2] = z;
            mesh.texcoords[v * 2 + 0] = (x - JPN_WIN_X0) / JPN_WIN_SIZE;
            mesh.texcoords[v * 2 + 1] = (z - JPN_WIN_Z0) / JPN_WIN_SIZE;
            Color c = FogColor(x, z);
            mesh.colors[v * 4 + 0] = c.r;
            mesh.colors[v * 4 + 1] = c.g;
            mesh.colors[v * 4 + 2] = c.b;
            mesh.colors[v * 4 + 3] = 255;
        }
    }

    int idx = 0;
    for (int j = 0; j < dim - 1; j++) {
        for (int i = 0; i < dim - 1; i++) {
            unsigned short v0 = (unsigned short)(j * dim + i);
            unsigned short v1 = (unsigned short)(j * dim + i + 1);
            unsigned short v2 = (unsigned short)((j + 1) * dim + i);
            unsigned short v3 = (unsigned short)((j + 1) * dim + i + 1);
            mesh.indices[idx++] = v0;
            mesh.indices[idx++] = v2;
            mesh.indices[idx++] = v1;
            mesh.indices[idx++] = v1;
            mesh.indices[idx++] = v2;
            mesh.indices[idx++] = v3;
        }
    }

    MeshComputeNormalsFlat(&mesh);
    UploadMesh(&mesh, false);
    s_chunks[slot] = LoadModelFromMesh(mesh);
    s_chunks[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_groundTex;

    MeshBuilder mb;
    MB_Init(&mb);
    unsigned seed = (unsigned)(slot * 2654435761u + 12345u);
    for (int t = 0; t < 40; t++) {
        seed = seed * 1664525u + 1013904223u;
        float r0 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float r1 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float r2 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        float x = ox + r0 * JPN_CHUNK_SIZE;
        float z = oz + r1 * JPN_CHUNK_SIZE;
        if (r2 > 0.55f) continue;
        float y = JapHeightRaw(x, z);
        if (y < 640.0f || y > 1260.0f) continue;
        float dx = x - JPN_TOWN_X, dz = z - JPN_TOWN_Z;
        if (dx * dx + dz * dz < JPN_TOWN_R * JPN_TOWN_R) continue;
        RoadHit hit;
        RoadQuery(x, z, &hit);
        if (hit.idx >= 0 && hit.dist < 14.0f) continue;
        float sA = JapHeightRaw(x + 4.0f, z) - JapHeightRaw(x - 4.0f, z);
        float sB = JapHeightRaw(x, z + 4.0f) - JapHeightRaw(x, z - 4.0f);
        float slope = sqrtf(sA * sA + sB * sB) / 8.0f;
        if (slope > 0.55f) continue;
        float th = 1.6f + r2 * 1.4f;
        float ch = 3.0f + r2 * 2.4f;
        MB_AddBox(&mb, x, y + th * 0.5f, z, 0.16f, th * 0.5f, 0.16f,
                  (Color) { 84, 66, 48, 255 });
        MB_AddPyramid(&mb, x, y + th, z, 1.2f + r2 * 0.9f, ch,
                      (Color) { 38 + (int)(r0 * 20.0f), 78 + (int)(r1 * 24.0f), 46, 255 });
    }
    if (!MB_Build(&mb, &s_decor[slot])) {
        s_decor[slot] = (Model) { 0 };
    }
    s_chunkBuilt[slot] = true;
    return true;
}

static void UnloadChunk(int slot)
{
    if (!s_chunkBuilt[slot]) return;
    UnloadModel(s_chunks[slot]);
    if (s_decor[slot].meshCount > 0) UnloadModel(s_decor[slot]);
    s_decor[slot] = (Model) { 0 };
    s_chunkBuilt[slot] = false;
}

static Texture2D MakeRoadTexture(void)
{
    Image img = GenImageColor(64, 128, (Color) { 72, 72, 74, 255 });
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 64; x++) {
            unsigned char n = (unsigned char)(rand() % 22);
            Color c = GetImageColor(img, x, y);
            c.r = (unsigned char)(c.r + n - 11);
            c.g = (unsigned char)(c.g + n - 11);
            c.b = (unsigned char)(c.b + n - 11);
            ImageDrawPixel(&img, x, y, c);
        }
    }
    for (int y = 0; y < 128; y++) {
        if ((y / 12) % 2 == 0) {
            for (int x = 30; x < 34; x++) {
                ImageDrawPixel(&img, x, y, (Color) { 208, 202, 160, 255 });
            }
        }
    }
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 3; x++) {
            Color edge = { 190, 188, 182, 255 };
            ImageDrawPixel(&img, x, y, edge);
            ImageDrawPixel(&img, 63 - x, y, edge);
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

static void SideNormal(int i, float *nx, float *nz)
{
    int a = i > 0 ? i - 1 : 0;
    int b = i < s_routeN - 1 ? i + 1 : i;
    float tx = s_routeP[b].x - s_routeP[a].x;
    float tz = s_routeP[b].y - s_routeP[a].y;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) {
        tx = 1.0f;
        tz = 0.0f;
        len = 1.0f;
    }
    *nx = -tz / len;
    *nz = tx / len;
}

static bool BuildRibbon(void)
{
    int n = s_routeN;
    if (n < 2) return false;
    Mesh mesh = { 0 };
    mesh.vertexCount = n * 2;
    mesh.triangleCount = (n - 1) * 2;
    mesh.vertices = (float *)RL_MALLOC(sizeof(float) * (size_t)mesh.vertexCount * 3);
    mesh.texcoords = (float *)RL_MALLOC(sizeof(float) * (size_t)mesh.vertexCount * 2);
    mesh.indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mesh.triangleCount * 3);
    mesh.colors = (unsigned char *)RL_MALLOC(sizeof(unsigned char) * (size_t)mesh.vertexCount * 4);

    for (int i = 0; i < n; i++) {
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float x = s_routeP[i].x, z = s_routeP[i].y;
        float y = s_routeY[i] + 0.06f;
        float v = s_routeS[i] / 10.0f;
        float vx0 = x - nx * JPN_ROAD_HALF, vz0 = z - nz * JPN_ROAD_HALF;
        float vx1 = x + nx * JPN_ROAD_HALF, vz1 = z + nz * JPN_ROAD_HALF;
        mesh.vertices[i * 6 + 0] = vx0;
        mesh.vertices[i * 6 + 1] = y;
        mesh.vertices[i * 6 + 2] = vz0;
        mesh.vertices[i * 6 + 3] = vx1;
        mesh.vertices[i * 6 + 4] = y;
        mesh.vertices[i * 6 + 5] = vz1;
        mesh.texcoords[i * 4 + 0] = 0.0f;
        mesh.texcoords[i * 4 + 1] = v;
        mesh.texcoords[i * 4 + 2] = 1.0f;
        mesh.texcoords[i * 4 + 3] = v;
        Color c0 = FogColor(vx0, vz0);
        Color c1 = FogColor(vx1, vz1);
        mesh.colors[i * 8 + 0] = c0.r;
        mesh.colors[i * 8 + 1] = c0.g;
        mesh.colors[i * 8 + 2] = c0.b;
        mesh.colors[i * 8 + 3] = 255;
        mesh.colors[i * 8 + 4] = c1.r;
        mesh.colors[i * 8 + 5] = c1.g;
        mesh.colors[i * 8 + 6] = c1.b;
        mesh.colors[i * 8 + 7] = 255;
    }

    int idx = 0;
    for (int i = 0; i < n - 1; i++) {
        unsigned short a0 = (unsigned short)(i * 2 + 0);
        unsigned short a1 = (unsigned short)(i * 2 + 1);
        unsigned short b0 = (unsigned short)((i + 1) * 2 + 0);
        unsigned short b1 = (unsigned short)((i + 1) * 2 + 1);
        mesh.indices[idx++] = a0;
        mesh.indices[idx++] = a1;
        mesh.indices[idx++] = b0;
        mesh.indices[idx++] = a1;
        mesh.indices[idx++] = b1;
        mesh.indices[idx++] = b0;
    }

    MeshComputeNormalsFlat(&mesh);
    UploadMesh(&mesh, false);
    s_ribbon = LoadModelFromMesh(mesh);
    s_ribbon.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_roadTex;
    s_ribbonLoaded = true;
    return true;
}

static bool BuildRails(void)
{
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 0; i < s_routeN; i++) {
        if (!s_routeWall[i]) continue;
        if (i % 2 != 0) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float y = s_routeY[i];
        for (int side = -1; side <= 1; side += 2) {
            float px = s_routeP[i].x + nx * (JPN_ROAD_HALF + 0.55f) * side;
            float pz = s_routeP[i].y + nz * (JPN_ROAD_HALF + 0.55f) * side;
            MB_AddBox(&mb, px, y + 0.24f, pz, 0.08f, 0.26f, 0.08f,
                      (Color) { 150, 150, 154, 255 });
            if (i + 2 < s_routeN) {
                float nx2, nz2;
                SideNormal(i + 2, &nx2, &nz2);
                float qx = s_routeP[i + 2].x + nx2 * (JPN_ROAD_HALF + 0.55f) * side;
                float qz = s_routeP[i + 2].y + nz2 * (JPN_ROAD_HALF + 0.55f) * side;
                int steps = 4;
                for (int k = 0; k < steps; k++) {
                    float t0 = (float)k / steps;
                    float t1 = (float)(k + 1) / steps;
                    float cx = (px + (qx - px) * (t0 + t1) * 0.5f);
                    float cz = (pz + (qz - pz) * (t0 + t1) * 0.5f);
                    float seg = sqrtf((qx - px) * (qx - px) + (qz - pz) * (qz - pz)) / steps;
                    float ang = atan2f(qz - pz, qx - px);
                    float hx = fabsf(cosf(ang)) * seg * 0.5f + fabsf(sinf(ang)) * 0.035f;
                    float hz = fabsf(sinf(ang)) * seg * 0.5f + fabsf(cosf(ang)) * 0.035f;
                    MB_AddBox(&mb, cx, y + 0.58f, cz, hx, 0.035f, hz,
                              (Color) { 196, 196, 200, 255 });
                }
            }
        }
    }
    bool ok = MB_Build(&mb, &s_rails);
    if (ok) s_railsLoaded = true;
    return ok;
}

static bool BuildBuildingsMesh(void)
{
    if (s_bldN <= 0) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    unsigned seed = 777u;
    for (int b = 0; b < s_bldN; b++) {
        int m = s_blds[b].n;
        float base = s_blds[b].base;
        float top = base + s_blds[b].h;
        seed = seed * 1664525u + 1013904223u;
        int tint = (int)((seed >> 8) & 0x1F);
        Color wall = { (unsigned char)(196 + tint), (unsigned char)(190 + tint),
                       (unsigned char)(176 + tint), 255 };
        Color roof = { 104, 94, 88, 255 };
        int *ring = (int *)malloc(sizeof(int) * (size_t)m);
        for (int k = 0; k < m; k++) {
            float x = s_blds[b].poly[k * 2 + 0];
            float z = s_blds[b].poly[k * 2 + 1];
            ring[k] = MB_Vert(&mb, x, top, z, roof);
        }
        for (int k = 1; k < m - 1; k++) {
            MB_Tri(&mb, ring[0], ring[k], ring[k + 1]);
        }
        for (int k = 0; k < m; k++) {
            int k2 = (k + 1) % m;
            float ax = s_blds[b].poly[k * 2 + 0], az = s_blds[b].poly[k * 2 + 1];
            float bx = s_blds[b].poly[k2 * 2 + 0], bz = s_blds[b].poly[k2 * 2 + 1];
            int a0 = MB_Vert(&mb, ax, base, az, wall);
            int a1 = MB_Vert(&mb, ax, top, az, wall);
            int b0 = MB_Vert(&mb, bx, base, bz, wall);
            int b1 = MB_Vert(&mb, bx, top, bz, wall);
            MB_Tri(&mb, a0, a1, b0);
            MB_Tri(&mb, a1, b1, b0);
        }
        free(ring);
    }
    bool ok = MB_Build(&mb, &s_buildings);
    if (ok) s_buildingsLoaded = true;
    return ok;
}

bool JaponBuild(void)
{
    if (!JaponLoadData()) return false;

    if (!s_groundTexLoaded) {
        s_groundTex = LoadTexture(JPN_ASSET_DIR "ground.png");
        SetTextureFilter(s_groundTex, TEXTURE_FILTER_BILINEAR);
        s_groundTexLoaded = true;
    }
    if (!s_roadTexLoaded) {
        s_roadTex = MakeRoadTexture();
        s_roadTexLoaded = true;
    }

    int scx = (int)((s_listener.x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
    int scz = (int)((s_listener.z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            int ci = scx + i, cj = scz + j;
            if (ci < 0 || cj < 0 || ci >= JPN_CHUNK_N || cj >= JPN_CHUNK_N) continue;
            int slot = cj * JPN_CHUNK_N + ci;
            if (!s_chunkBuilt[slot]) BuildChunk(ci, cj);
        }
    }

    BuildRibbon();
    BuildRails();
    BuildBuildingsMesh();
    return true;
}

void JaponSetListener(Vector3 pos)
{
    s_listener = pos;
}

void JaponDraw(void)
{
    float cullD2 = JPN_CULL_DIST * JPN_CULL_DIST;
    int budget = 3;
    int scx = (int)((s_listener.x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
    int scz = (int)((s_listener.z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
    int reach = (int)(JPN_CULL_DIST / JPN_CHUNK_SIZE) + 1;
    for (int ring = 0; ring <= reach; ring++) {
        for (int j = scz - ring; j <= scz + ring; j++) {
            for (int i = scx - ring; i <= scx + ring; i++) {
                if (i < 0 || j < 0 || i >= JPN_CHUNK_N || j >= JPN_CHUNK_N) continue;
                if (ring > 0 && abs(i - scx) != ring && abs(j - scz) != ring) continue;
                int slot = j * JPN_CHUNK_N + i;
                if (!s_chunkBuilt[slot]) {
                    if (budget > 0) {
                        BuildChunk(i, j);
                        budget--;
                    }
                    continue;
                }
                float ccx = JPN_WIN_X0 + ((float)i + 0.5f) * JPN_CHUNK_SIZE;
                float ccz = JPN_WIN_Z0 + ((float)j + 0.5f) * JPN_CHUNK_SIZE;
                float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
                if (dx * dx + dz * dz > cullD2) continue;
                DrawModel(s_chunks[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                if (s_decor[slot].meshCount > 0) {
                    DrawModel(s_decor[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
            }
        }
    }
    for (int slot = 0; slot < JPN_CHUNK_N * JPN_CHUNK_N; slot++) {
        if (!s_chunkBuilt[slot]) continue;
        int ci = slot % JPN_CHUNK_N;
        int cj = slot / JPN_CHUNK_N;
        float ccx = JPN_WIN_X0 + ((float)ci + 0.5f) * JPN_CHUNK_SIZE;
        float ccz = JPN_WIN_Z0 + ((float)cj + 0.5f) * JPN_CHUNK_SIZE;
        float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
        if (dx * dx + dz * dz > (JPN_CULL_DIST + JPN_CHUNK_SIZE * 2.0f) *
            (JPN_CULL_DIST + JPN_CHUNK_SIZE * 2.0f)) {
            UnloadChunk(slot);
        }
    }
    if (s_ribbonLoaded) DrawModel(s_ribbon, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
    if (s_railsLoaded) DrawModel(s_rails, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
    if (s_buildingsLoaded) DrawModel(s_buildings, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
}

void JaponUnload(void)
{
    for (int slot = 0; slot < JPN_CHUNK_N * JPN_CHUNK_N; slot++) {
        UnloadChunk(slot);
    }
    if (s_ribbonLoaded) {
        UnloadModel(s_ribbon);
        s_ribbonLoaded = false;
    }
    if (s_railsLoaded) {
        UnloadModel(s_rails);
        s_railsLoaded = false;
    }
    if (s_buildingsLoaded) {
        UnloadModel(s_buildings);
        s_buildingsLoaded = false;
    }
    if (s_groundTexLoaded) {
        UnloadTexture(s_groundTex);
        s_groundTexLoaded = false;
    }
    if (s_roadTexLoaded) {
        UnloadTexture(s_roadTex);
        s_roadTexLoaded = false;
    }
    JaponDataUnload();
}

float JaponHeightAt(float x, float z)
{
    return JapHeightRaw(x, z);
}

void JaponSlopeAt(float x, float z, float *sX, float *sZ)
{
    *sX = 0.0f;
    *sZ = 0.0f;
    if (!s_dataLoaded) return;
    float e = 0.6f;
    float hx1 = JapHeightRaw(x + e, z);
    float hx0 = JapHeightRaw(x - e, z);
    float hz1 = JapHeightRaw(x, z + e);
    float hz0 = JapHeightRaw(x, z - e);
    *sX = (hx1 - hx0) / (2.0f * e);
    *sZ = (hz1 - hz0) / (2.0f * e);
}

bool JaponOnRoad(float x, float z)
{
    if (!s_dataLoaded) return false;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    return hit.idx >= 0 && hit.dist < JPN_ROAD_HALF + 0.2f;
}

bool JaponWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (!s_dataLoaded || radius <= 0.05f) return false;
    RoadHit hit;
    RoadQuery(pos.x, pos.z, &hit);
    if (hit.idx < 0) return false;
    if (hit.dist > JPN_WALL_LIMIT + 30.0f) return false;
    int i = hit.idx;
    if (!s_routeWall[i] && !(i + 1 < s_routeN && s_routeWall[i + 1])) return false;
    float absLat = fabsf(hit.lateral);
    if (absLat < JPN_WALL_LIMIT) return false;
    float ax = s_routeP[i].x, az = s_routeP[i].y;
    float bx = s_routeP[i + 1 < s_routeN ? i + 1 : i].x;
    float bz = s_routeP[i + 1 < s_routeN ? i + 1 : i].y;
    float tx = bx - ax, tz = bz - az;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) return false;
    tx /= len;
    tz /= len;
    float sgn = (hit.lateral > 0.0f) ? 1.0f : -1.0f;
    normal->x = -tz * -sgn;
    normal->y = tx * -sgn;
    *pen = absLat - JPN_WALL_LIMIT;
    return true;
}

Vector3 JaponStartPos(void)
{
    return s_start;
}

float JaponStartYaw(void)
{
    return s_startYaw;
}

float JaponProgressAt(float x, float z, float *distOut)
{
    if (!s_dataLoaded || s_routeN < 2) {
        if (distOut) *distOut = 1000.0f;
        return 0.0f;
    }
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) {
        if (distOut) *distOut = 1000.0f;
        s_progressHint = 0.0f;
        return 0.0f;
    }
    if (distOut) *distOut = hit.dist;
    if (hit.dist > 2500.0f) {
        s_progressHint = 0.0f;
        return 0.0f;
    }
    s_progressHint = hit.along / (s_routeLen > 0.0f ? s_routeLen : 1.0f);
    return s_progressHint;
}

void JaponProgressReset(void)
{
    s_progressHint = 0.0f;
}

float JaponRoadLength(void)
{
    return s_routeLen;
}

int JaponTriangleCount(void)
{
    int tris = 0;
    for (int slot = 0; slot < JPN_CHUNK_N * JPN_CHUNK_N; slot++) {
        if (!s_chunkBuilt[slot]) continue;
        for (int m = 0; m < s_chunks[slot].meshCount; m++) {
            tris += s_chunks[slot].meshes[m].triangleCount;
        }
        if (s_decor[slot].meshCount > 0) {
            for (int m = 0; m < s_decor[slot].meshCount; m++) {
                tris += s_decor[slot].meshes[m].triangleCount;
            }
        }
    }
    if (s_ribbonLoaded) {
        for (int m = 0; m < s_ribbon.meshCount; m++) tris += s_ribbon.meshes[m].triangleCount;
    }
    if (s_railsLoaded) {
        for (int m = 0; m < s_rails.meshCount; m++) tris += s_rails.meshes[m].triangleCount;
    }
    if (s_buildingsLoaded) {
        for (int m = 0; m < s_buildings.meshCount; m++) tris += s_buildings.meshes[m].triangleCount;
    }
    return tris;
}
