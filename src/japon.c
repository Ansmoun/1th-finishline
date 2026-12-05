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
#define JPN_STEP JPN_HM_PX
#define JPN_DIM 33
#define JPN_WALL_LIMIT (JPN_ROAD_HALF + JPN_WALL_MARGIN)
#define JPN_RIBBON_LIFT 0.08f
#define JPN_HASH_CELL 32.0f
#define JPN_PLAZA_COS_GATE 0.57f
#define JPN_SLOT_N (JPN_CHUNK_N * JPN_CHUNK_N)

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

static Model s_chunks[JPN_SLOT_N];
static Model s_chunksMid[JPN_SLOT_N];
static Model s_chunksFar[JPN_SLOT_N];
static Model s_decor[JPN_SLOT_N];
static bool s_chunkBuilt[JPN_SLOT_N];
static bool s_chunkMidBuilt[JPN_SLOT_N];
static bool s_chunkFarBuilt[JPN_SLOT_N];
static bool s_extrasBuilt[JPN_SLOT_N];
static Model s_ribbonC[JPN_SLOT_N];
static Model s_railsC[JPN_SLOT_N];
static Model s_bldsC[JPN_SLOT_N];
static float s_chunkMinY[JPN_SLOT_N];
static float s_chunkMaxY[JPN_SLOT_N];
static float s_chunkBakeX[JPN_SLOT_N];
static float s_chunkBakeZ[JPN_SLOT_N];
static int *s_bldChunkStart = NULL;
static int *s_bldChunkItems = NULL;
static float s_drawDist = 1200.0f;
static float s_fogDist = 900.0f;
static float s_frustum[6][4];
static float s_plazaY = 0.0f;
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
    float t = (d - 90.0f) / (s_fogDist - 90.0f);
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

static int MB_VertUV(MeshBuilder *mb, float x, float y, float z, float u, float v, Color c)
{
    MB_GrowV(mb, 1);
    int i = mb->vCount++;
    mb->verts[i * 3 + 0] = x;
    mb->verts[i * 3 + 1] = y;
    mb->verts[i * 3 + 2] = z;
    mb->uvs[i * 2 + 0] = u;
    mb->uvs[i * 2 + 1] = v;
    Color f = FogColor(x, z);
    mb->colors[i * 4 + 0] = (unsigned char)(c.r * f.r / 255);
    mb->colors[i * 4 + 1] = (unsigned char)(c.g * f.g / 255);
    mb->colors[i * 4 + 2] = (unsigned char)(c.b * f.b / 255);
    mb->colors[i * 4 + 3] = 255;
    return i;
}

static int MB_Vert(MeshBuilder *mb, float x, float y, float z, Color c)
{
    return MB_VertUV(mb, x, y, z, 0.0f, 0.0f, c);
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

    s_bldChunkStart = (int *)malloc(sizeof(int) * (size_t)(JPN_SLOT_N + 1));
    s_bldChunkItems = (int *)malloc(sizeof(int) * (size_t)(s_bldN > 0 ? s_bldN : 1));
    for (int k = 0; k <= JPN_SLOT_N; k++) s_bldChunkStart[k] = 0;
    for (int b = 0; b < s_bldN; b++) {
        float cx = 0.0f, cz = 0.0f;
        for (int k = 0; k < s_blds[b].n; k++) {
            cx += s_blds[b].poly[k * 2 + 0];
            cz += s_blds[b].poly[k * 2 + 1];
        }
        cx /= (float)s_blds[b].n;
        cz /= (float)s_blds[b].n;
        int ci = (int)((cx - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((cz - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        if (ci < 0) ci = 0;
        if (cj < 0) cj = 0;
        if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
        if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
        s_bldChunkStart[cj * JPN_CHUNK_N + ci + 1]++;
    }
    for (int k = 0; k < JPN_SLOT_N; k++) s_bldChunkStart[k + 1] += s_bldChunkStart[k];
    {
        int *cursor = (int *)malloc(sizeof(int) * (size_t)JPN_SLOT_N);
        for (int k = 0; k < JPN_SLOT_N; k++) cursor[k] = s_bldChunkStart[k];
        for (int b = 0; b < s_bldN; b++) {
            float cx = 0.0f, cz = 0.0f;
            for (int k = 0; k < s_blds[b].n; k++) {
                cx += s_blds[b].poly[k * 2 + 0];
                cz += s_blds[b].poly[k * 2 + 1];
            }
            cx /= (float)s_blds[b].n;
            cz /= (float)s_blds[b].n;
            int ci = (int)((cx - JPN_WIN_X0) / JPN_CHUNK_SIZE);
            int cj = (int)((cz - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
            if (ci < 0) ci = 0;
            if (cj < 0) cj = 0;
            if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
            if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
            s_bldChunkItems[cursor[cj * JPN_CHUNK_N + ci]++] = b;
        }
        free(cursor);
    }

    s_start.x = JPN_START_X;
    s_start.y = JapHeightRaw(JPN_START_X, JPN_START_Z) + 0.5f;
    s_start.z = JPN_START_Z;
    s_startYaw = JPN_START_YAW;
    s_progressHint = 0.0f;
    s_listener = s_start;
    s_dataLoaded = true;
    s_plazaY = JapHeightRaw(JPN_PLAZA_X, JPN_PLAZA_Z);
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
    free(s_bldChunkStart);
    s_bldChunkStart = NULL;
    free(s_bldChunkItems);
    s_bldChunkItems = NULL;
    for (int i = 0; i < s_bldN; i++) free(s_blds[i].poly);
    free(s_blds);
    s_blds = NULL;
    s_bldN = 0;
    s_routeN = 0;
    s_routeLen = 0.0f;
    s_dataLoaded = false;
}

static void UpdateFrustum(void)
{
    Matrix p = rlGetMatrixProjection();
    Matrix v = rlGetMatrixModelview();
    Matrix m = MatrixMultiply(v, p);
    float e[16] = {
        m.m0, m.m4, m.m8, m.m12,
        m.m1, m.m5, m.m9, m.m13,
        m.m2, m.m6, m.m10, m.m14,
        m.m3, m.m7, m.m11, m.m15
    };
    for (int k = 0; k < 6; k++) {
        const float *r3 = &e[12];
        const float *rk = &e[(k / 2) * 4];
        float sgn = (k % 2 == 0) ? 1.0f : -1.0f;
        float a = r3[0] + sgn * rk[0];
        float b = r3[1] + sgn * rk[1];
        float c = r3[2] + sgn * rk[2];
        float d = r3[3] + sgn * rk[3];
        float ln = sqrtf(a * a + b * b + c * c);
        if (ln > 1e-9f) {
            a /= ln;
            b /= ln;
            c /= ln;
            d /= ln;
        }
        s_frustum[k][0] = a;
        s_frustum[k][1] = b;
        s_frustum[k][2] = c;
        s_frustum[k][3] = d;
    }
}

static bool FrustumSphere(float x, float y, float z, float r)
{
    for (int k = 0; k < 6; k++) {
        const float *p = s_frustum[k];
        if (p[0] * x + p[1] * y + p[2] * z + p[3] < -r) return false;
    }
    return true;
}

static void SideNormal(int i, float *nx, float *nz);

static void RibbonRow(MeshBuilder *mb, int i, float t, int *v0, int *v1)
{
    int j = i < s_routeN - 1 ? i + 1 : i;
    float x = s_routeP[i].x + (s_routeP[j].x - s_routeP[i].x) * t;
    float z = s_routeP[i].y + (s_routeP[j].y - s_routeP[i].y) * t;
    float nx, nz;
    SideNormal(i, &nx, &nz);
    float s = s_routeS[i] + (s_routeS[j] - s_routeS[i]) * t;
    float vv = s / 10.0f;
    float vx0 = x - nx * JPN_ROAD_HALF, vz0 = z - nz * JPN_ROAD_HALF;
    float vx1 = x + nx * JPN_ROAD_HALF, vz1 = z + nz * JPN_ROAD_HALF;
    float y0 = JapHeightRaw(vx0, vz0) + JPN_RIBBON_LIFT;
    float y1 = JapHeightRaw(vx1, vz1) + JPN_RIBBON_LIFT;
    *v0 = MB_VertUV(mb, vx0, y0, vz0, 0.0f, vv, WHITE);
    *v1 = MB_VertUV(mb, vx1, y1, vz1, 1.0f, vv, WHITE);
}

static bool BuildRibbonChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 0; i < s_routeN - 1; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        int a0, a1, b0, b1;
        RibbonRow(&mb, i, 0.0f, &a0, &a1);
        RibbonRow(&mb, i, 0.5f, &b0, &b1);
        MB_Tri(&mb, a0, a1, b0);
        MB_Tri(&mb, a1, b1, b0);
        RibbonRow(&mb, i, 1.0f, &b0, &b1);
        MB_Tri(&mb, a0, a1, b0);
        MB_Tri(&mb, a1, b1, b0);
    }
    if (MB_Build(&mb, out)) {
        out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_roadTex;
        return true;
    }
    return false;
}

static void RailPost(MeshBuilder *mb, int i, int side)
{
    float nx, nz;
    SideNormal(i, &nx, &nz);
    float px = s_routeP[i].x + nx * (JPN_ROAD_HALF + 0.55f) * side;
    float pz = s_routeP[i].y + nz * (JPN_ROAD_HALF + 0.55f) * side;
    float y = JapHeightRaw(px, pz);
    MB_AddBox(mb, px, y + 0.30f, pz, 0.08f, 0.26f, 0.08f,
              (Color) { 150, 150, 154, 255 });
}

static bool BuildRailsChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 0; i < s_routeN; i += 2) {
        float px = s_routeP[i].x;
        float pz = s_routeP[i].y;
        if (px < x0 || px >= x0 + JPN_CHUNK_SIZE ||
            pz < z0 || pz >= z0 + JPN_CHUNK_SIZE) continue;
        if (!s_routeWall[i]) continue;
        for (int side = -1; side <= 1; side += 2) {
            RailPost(&mb, i, side);
            if (i + 2 >= s_routeN || !s_routeWall[i + 2]) continue;
            float nx, nz, nx2, nz2;
            SideNormal(i, &nx, &nz);
            SideNormal(i + 2, &nx2, &nz2);
            float ax = px + nx * (JPN_ROAD_HALF + 0.55f) * side;
            float az = pz + nz * (JPN_ROAD_HALF + 0.55f) * side;
            float bx = s_routeP[i + 2].x + nx2 * (JPN_ROAD_HALF + 0.55f) * side;
            float bz = s_routeP[i + 2].y + nz2 * (JPN_ROAD_HALF + 0.55f) * side;
            float y0 = JapHeightRaw(ax, az) + 0.58f;
            float y1 = JapHeightRaw(bx, bz) + 0.58f;
            int steps = 4;
            for (int k = 0; k < steps; k++) {
                float t0 = (float)k / steps;
                float t1 = (float)(k + 1) / steps;
                float tm = 0.5f * (t0 + t1);
                float cx = ax + (bx - ax) * tm;
                float cz = az + (bz - az) * tm;
                float cy = y0 + (y1 - y0) * tm;
                float seg = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az)) / steps;
                float ang = atan2f(bz - az, bx - ax);
                float hx = fabsf(cosf(ang)) * seg * 0.5f + fabsf(sinf(ang)) * 0.035f;
                float hz = fabsf(sinf(ang)) * seg * 0.5f + fabsf(cosf(ang)) * 0.035f;
                MB_AddBox(&mb, cx, cy, cz, hx, 0.035f, hz,
                          (Color) { 196, 196, 200, 255 });
            }
        }
    }
    return MB_Build(&mb, out);
}

static void EmitBuilding(MeshBuilder *mb, int b)
{
    static unsigned seed = 777u;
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
        ring[k] = MB_Vert(mb, x, top, z, roof);
    }
    for (int k = 1; k < m - 1; k++) {
        MB_Tri(mb, ring[0], ring[k], ring[k + 1]);
    }
    for (int k = 0; k < m; k++) {
        int k2 = (k + 1) % m;
        float ax = s_blds[b].poly[k * 2 + 0], az = s_blds[b].poly[k * 2 + 1];
        float bx = s_blds[b].poly[k2 * 2 + 0], bz = s_blds[b].poly[k2 * 2 + 1];
        int a0 = MB_Vert(mb, ax, base, az, wall);
        int a1 = MB_Vert(mb, ax, top, az, wall);
        int b0 = MB_Vert(mb, bx, base, bz, wall);
        int b1 = MB_Vert(mb, bx, top, bz, wall);
        MB_Tri(mb, a0, a1, b0);
        MB_Tri(mb, a1, b1, b0);
    }
    free(ring);
}

static bool BuildBuildingsChunk(int ci, int cj, Model *out)
{
    int slot = cj * JPN_CHUNK_N + ci;
    if (!s_bldChunkStart || s_bldChunkStart[slot] == s_bldChunkStart[slot + 1]) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int k = s_bldChunkStart[slot]; k < s_bldChunkStart[slot + 1]; k++) {
        EmitBuilding(&mb, s_bldChunkItems[k]);
    }
    return MB_Build(&mb, out);
}

static void BuildChunkExtras(int slot)
{
    if (s_extrasBuilt[slot]) return;
    int ci = slot % JPN_CHUNK_N;
    int cj = slot / JPN_CHUNK_N;
    if (!BuildRibbonChunk(ci, cj, &s_ribbonC[slot])) {
        s_ribbonC[slot] = (Model) { 0 };
    }
    if (!BuildRailsChunk(ci, cj, &s_railsC[slot])) {
        s_railsC[slot] = (Model) { 0 };
    }
    if (!BuildBuildingsChunk(ci, cj, &s_bldsC[slot])) {
        s_bldsC[slot] = (Model) { 0 };
    }
    s_extrasBuilt[slot] = true;
}

static bool BuildChunk(int ci, int cj, int lod)
{
    int slot = cj * JPN_CHUNK_N + ci;
    int step = 1 << lod;
    int dim = (JPN_DIM - 1) / step + 1;
    int verts = dim * dim;
    float ox = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float oz = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;

    Mesh mesh = { 0 };
    mesh.vertexCount = verts;
    mesh.triangleCount = (dim - 1) * (dim - 1) * 2;
    mesh.vertices = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 3);
    mesh.texcoords = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 2);
    mesh.indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mesh.triangleCount * 3);
    mesh.colors = (unsigned char *)RL_MALLOC(sizeof(unsigned char) * (size_t)verts * 4);

    for (int j = 0; j < dim; j++) {
        for (int i = 0; i < dim; i++) {
            int v = j * dim + i;
            float x = ox + (float)i * (JPN_STEP * step);
            float z = oz + (float)j * (JPN_STEP * step);
            int gx = ci * (JPN_DIM - 1) + i * step;
            int gz = cj * (JPN_DIM - 1) + j * step;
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
    Model *dst = (lod == 0) ? &s_chunks[slot]
               : (lod == 1) ? &s_chunksMid[slot] : &s_chunksFar[slot];
    *dst = LoadModelFromMesh(mesh);
    dst->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_groundTex;
    if (lod == 0) s_chunkBuilt[slot] = true;
    else if (lod == 1) s_chunkMidBuilt[slot] = true;
    else s_chunkFarBuilt[slot] = true;

    {
        float mn = 1e9f, mx = -1e9f;
        for (int j = 0; j < JPN_DIM; j++) {
            for (int i = 0; i < JPN_DIM; i++) {
                float y = HmNode(ci * (JPN_DIM - 1) + i, cj * (JPN_DIM - 1) + j);
                if (y < mn) mn = y;
                if (y > mx) mx = y;
            }
        }
        s_chunkMinY[slot] = mn;
        s_chunkMaxY[slot] = mx;
        s_chunkBakeX[slot] = s_listener.x;
        s_chunkBakeZ[slot] = s_listener.z;
    }
    BuildChunkExtras(slot);

    if (lod != 0) return true;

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
    if (s_chunkBuilt[slot]) {
        UnloadModel(s_chunks[slot]);
        s_chunkBuilt[slot] = false;
    }
    if (s_chunkMidBuilt[slot]) {
        UnloadModel(s_chunksMid[slot]);
        s_chunkMidBuilt[slot] = false;
    }
    if (s_chunkFarBuilt[slot]) {
        UnloadModel(s_chunksFar[slot]);
        s_chunkFarBuilt[slot] = false;
    }
    if (s_decor[slot].meshCount > 0) UnloadModel(s_decor[slot]);
    s_decor[slot] = (Model) { 0 };
    if (s_extrasBuilt[slot]) {
        if (s_ribbonC[slot].meshCount > 0) UnloadModel(s_ribbonC[slot]);
        if (s_railsC[slot].meshCount > 0) UnloadModel(s_railsC[slot]);
        if (s_bldsC[slot].meshCount > 0) UnloadModel(s_bldsC[slot]);
        s_ribbonC[slot] = (Model) { 0 };
        s_railsC[slot] = (Model) { 0 };
        s_bldsC[slot] = (Model) { 0 };
        s_extrasBuilt[slot] = false;
    }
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
            if (!s_chunkBuilt[slot]) BuildChunk(ci, cj, 0);
        }
    }
    return true;
}

void JaponSetListener(Vector3 pos)
{
    s_listener = pos;
}

void JaponSetDrawDistance(float d)
{
    if (d < 600.0f) d = 600.0f;
    if (d > 2400.0f) d = 2400.0f;
    s_drawDist = d;
    s_fogDist = d - 300.0f;
    if (s_fogDist < 400.0f) s_fogDist = 400.0f;
}

float JaponGetDrawDistance(void)
{
    return s_drawDist;
}

void JaponDraw(void)
{
    UpdateFrustum();
    float cullD2 = s_drawDist * s_drawDist;
    float lod1D2 = (0.35f * s_drawDist) * (0.35f * s_drawDist);
    float lod2D2 = (0.70f * s_drawDist) * (0.70f * s_drawDist);
    int budget = 3;
    int rebake = 2;
    int scx = (int)((s_listener.x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
    int scz = (int)((s_listener.z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
    int reach = (int)(s_drawDist / JPN_CHUNK_SIZE) + 1;
    for (int ring = 0; ring <= reach; ring++) {
        for (int j = scz - ring; j <= scz + ring; j++) {
            for (int i = scx - ring; i <= scx + ring; i++) {
                if (i < 0 || j < 0 || i >= JPN_CHUNK_N || j >= JPN_CHUNK_N) continue;
                if (ring > 0 && abs(i - scx) != ring && abs(j - scz) != ring) continue;
                int slot = j * JPN_CHUNK_N + i;
                float ccx = JPN_WIN_X0 + ((float)i + 0.5f) * JPN_CHUNK_SIZE;
                float ccz = JPN_WIN_Z0 + ((float)j + 0.5f) * JPN_CHUNK_SIZE;
                float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
                float d2 = dx * dx + dz * dz;
                if (d2 > cullD2) continue;
                float cy = 0.5f * (s_chunkMinY[slot] + s_chunkMaxY[slot]);
                float hy = 0.5f * (s_chunkMaxY[slot] - s_chunkMinY[slot]);
                float rad = 181.0f + ((hy > 0.0f) ? hy : 0.0f);
                if (!FrustumSphere(ccx, cy, ccz, rad)) continue;
                int lod = (d2 > lod2D2) ? 2 : ((d2 > lod1D2) ? 1 : 0);
                bool built = (lod == 0) ? s_chunkBuilt[slot]
                           : ((lod == 1) ? s_chunkMidBuilt[slot] : s_chunkFarBuilt[slot]);
                if (!built) {
                    if (budget > 0) {
                        BuildChunk(i, j, lod);
                        budget--;
                    }
                    continue;
                }
                if (rebake > 0 &&
                    (fabsf(s_listener.x - s_chunkBakeX[slot]) > 256.0f ||
                     fabsf(s_listener.z - s_chunkBakeZ[slot]) > 256.0f)) {
                    UnloadChunk(slot);
                    BuildChunk(i, j, lod);
                    rebake--;
                }
                Model *m = (lod == 0) ? &s_chunks[slot]
                         : ((lod == 1) ? &s_chunksMid[slot] : &s_chunksFar[slot]);
                if (m->meshCount > 0) {
                    DrawModel(*m, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (lod == 0 && s_decor[slot].meshCount > 0) {
                    DrawModel(s_decor[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (s_extrasBuilt[slot]) {
                    if (s_ribbonC[slot].meshCount > 0) {
                        DrawModel(s_ribbonC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_railsC[slot].meshCount > 0) {
                        DrawModel(s_railsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_bldsC[slot].meshCount > 0) {
                        DrawModel(s_bldsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                }
            }
        }
    }
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        if (!s_chunkBuilt[slot] && !s_chunkMidBuilt[slot] && !s_chunkFarBuilt[slot]) continue;
        int ci = slot % JPN_CHUNK_N;
        int cj = slot / JPN_CHUNK_N;
        float ccx = JPN_WIN_X0 + ((float)ci + 0.5f) * JPN_CHUNK_SIZE;
        float ccz = JPN_WIN_Z0 + ((float)cj + 0.5f) * JPN_CHUNK_SIZE;
        float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
        if (dx * dx + dz * dz > (s_drawDist + JPN_CHUNK_SIZE * 2.0f) *
            (s_drawDist + JPN_CHUNK_SIZE * 2.0f)) {
            UnloadChunk(slot);
        }
    }
}

void JaponUnload(void)
{
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        UnloadChunk(slot);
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
    float pdx = pos.x - JPN_PLAZA_X;
    float pdz = pos.z - JPN_PLAZA_Z;
    float pd2 = pdx * pdx + pdz * pdz;
    float ringR = JPN_PLAZA_R - radius;
    if (pd2 > ringR * ringR && pd2 < (ringR + radius + 2.0f) * (ringR + radius + 2.0f)) {
        float pd = sqrtf(pd2);
        float ux = pdx / pd, uz = pdz / pd;
        float dot = ux * JPN_PLAZA_GX + uz * JPN_PLAZA_GZ;
        if (dot < JPN_PLAZA_COS_GATE && fabsf(pos.y - s_plazaY) < 25.0f) {
            normal->x = -ux;
            normal->y = -uz;
            float p = pd - ringR;
            *pen = (p > 0.0f) ? p : 0.0f;
            return true;
        }
    }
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

Vector3 JaponRespawnNearest(float x, float z, float *yawOut)
{
    Vector3 out = s_start;
    if (yawOut) *yawOut = s_startYaw;
    if (!s_dataLoaded || s_routeN < 2) return out;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) return out;
    int i = hit.idx;
    out.x = s_routeP[i].x;
    out.z = s_routeP[i].y;
    out.y = JapHeightRaw(out.x, out.z) + 0.5f;
    if (yawOut) {
        int a = i > 0 ? i - 1 : i;
        int b = i < s_routeN - 1 ? i + 1 : i;
        *yawOut = atan2f(s_routeP[b].x - s_routeP[a].x,
                         s_routeP[b].y - s_routeP[a].y);
    }
    return out;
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
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        Model *lists[4] = { &s_chunks[slot], &s_chunksMid[slot],
                            &s_chunksFar[slot], &s_decor[slot] };
        for (int k = 0; k < 4; k++) {
            for (int m = 0; m < lists[k]->meshCount; m++) {
                tris += lists[k]->meshes[m].triangleCount;
            }
        }
        if (s_extrasBuilt[slot]) {
            Model *ex[3] = { &s_ribbonC[slot], &s_railsC[slot], &s_bldsC[slot] };
            for (int k = 0; k < 3; k++) {
                for (int m = 0; m < ex[k]->meshCount; m++) {
                    tris += ex[k]->meshes[m].triangleCount;
                }
            }
        }
    }
    return tris;
}
