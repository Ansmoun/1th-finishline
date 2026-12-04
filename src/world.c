#define _POSIX_C_SOURCE 200809L
#include "world.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define WORLD_HALF 128.0f
#define WORLD_TERRAIN_STEP 2.0f
#define WORLD_TERRAIN_DIM 129
#define WORLD_ROAD_HALF 3.5f
#define WORLD_SHOULDER 8.0f
#define WORLD_WALL_MARGIN 1.15f
#define WORLD_FOG_DIST 600.0f
#define WORLD_POST_STEP 8.0f

#define WR_SAMPLES_MAX 512

typedef struct {
    Vector2 p[WR_SAMPLES_MAX];
    float s[WR_SAMPLES_MAX];
    int count;
    float length;
} WorldRoute;

static WorldRoute s_route;
static Model s_terrain;
static Model s_asphalt;
static bool s_terrainLoaded = false;
static bool s_asphaltLoaded = false;
static Texture2D s_terrainTex;
static Texture2D s_roadTex;
static bool s_terrainTexLoaded = false;
static bool s_roadTexLoaded = false;
static Vector3 s_start;
static float s_startYaw;
static float s_progressHint;

#define WR_KEYFRAMES_MAX 64

typedef struct {
    float s;
    float y;
} RoadKey;

static RoadKey s_keys[WR_KEYFRAMES_MAX];
static int s_keyCount = 0;

static float RoadYAtS(float s)
{
    if (s_keyCount == 0) return 0.0f;
    if (s <= s_keys[0].s) return s_keys[0].y;
    if (s >= s_keys[s_keyCount - 1].s) return s_keys[s_keyCount - 1].y;
    int seg = 0;
    while (seg < s_keyCount - 2 && s > s_keys[seg + 1].s) seg++;
    float t = (s - s_keys[seg].s) / (s_keys[seg + 1].s - s_keys[seg].s);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    int i1 = seg;
    int i2 = seg + 1;
    int i3 = seg + 2 < s_keyCount ? seg + 2 : s_keyCount - 1;
    float ds1 = s_keys[i2].s - s_keys[i1].s;
    float ds2 = s_keys[i3].s - s_keys[i2].s;
    if (ds1 < 1e-4f) ds1 = 1.0f;
    if (ds2 < 1e-4f) ds2 = 1.0f;
    float m1 = (s_keys[i2].y - s_keys[i1].y) / ds1;
    float m2 = (s_keys[i3].y - s_keys[i2].y) / ds2;
    float t2 = t * t, t3 = t2 * t;
    float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    float h10 = t3 - 2.0f * t2 + t;
    float h01 = -2.0f * t3 + 3.0f * t2;
    float h11 = t3 - t2;
    return h00 * s_keys[i1].y + h10 * ds1 * m1 + h01 * s_keys[i2].y + h11 * ds2 * m2;
}

static float TerrainNaturalY(float x, float z)
{
    float h = 0.0f;
    h += 7.0f * sinf(x * 0.011f) * cosf(z * 0.013f);
    h += 3.5f * sinf(x * 0.031f + 1.7f) * sinf(z * 0.027f + 0.6f);
    h += 14.0f * cosf((x + z) * 0.0045f);
    return h + 28.0f;
}

static void RouteBuild(void)
{
    static const Vector2 kCtrl[] = {
        { -120.0f, -100.0f }, { -84.0f, -52.0f }, { -52.0f, -8.0f },
        { -18.0f,   6.0f },   {  10.0f, -18.0f }, {  26.0f, -56.0f },
        {  56.0f,  -78.0f },  {  92.0f, -60.0f }, { 110.0f, -22.0f },
        {  96.0f,  24.0f },   {  60.0f,  46.0f }, {  26.0f,  62.0f },
        {  -6.0f,   90.0f },
    };
    const int nCtrl = (int)(sizeof(kCtrl) / sizeof(kCtrl[0]));

    s_route.count = 0;
    s_route.length = 0.0f;

    float ctrlS[16] = { 0 };
    Vector2 prev = kCtrl[0];
    float step = 2.0f;
    int segments = nCtrl - 1;
    float stepU = 1.0f / 24.0f;
    for (int seg = 0; seg < segments; seg++) {
        Vector2 p0 = kCtrl[seg == 0 ? 0 : seg - 1];
        Vector2 p1 = kCtrl[seg];
        Vector2 p2 = kCtrl[seg + 1];
        Vector2 p3 = kCtrl[seg + 2 < nCtrl ? seg + 2 : nCtrl - 1];
        for (int k = 0; k < 24; k++) {
            if (seg == 0 && k == 0) {
                if (s_route.count < WR_SAMPLES_MAX) {
                    s_route.p[0] = p1;
                    s_route.s[0] = 0.0f;
                    s_route.count = 1;
                }
                prev = p1;
                continue;
            }
            float t = k * stepU;
            float t2 = t * t, t3 = t2 * t;
            float w0 = -0.5f * t3 + t2 - 0.5f * t;
            float w1 = 1.5f * t3 - 2.5f * t2 + 1.0f;
            float w2 = -1.5f * t3 + 2.0f * t2 + 0.5f * t;
            float w3 = 0.5f * t3 - 0.5f * t2;
            Vector2 q = { w0 * p0.x + w1 * p1.x + w2 * p2.x + w3 * p3.x,
                          w0 * p0.y + w1 * p1.y + w2 * p2.y + w3 * p3.y };
            float dx = q.x - prev.x, dz = q.y - prev.y;
            float d = sqrtf(dx * dx + dz * dz);
            if (d < step && k < 23) continue;
            if (s_route.count >= WR_SAMPLES_MAX) break;
            s_route.length += d;
            s_route.p[s_route.count] = q;
            s_route.s[s_route.count] = s_route.length;
            s_route.count++;
            prev = q;
            if (k == 23 && seg + 1 < 16) ctrlS[seg + 1] = s_route.length;
        }
    }

    if (s_route.count < 2) return;
    s_keyCount = nCtrl;
    if (s_keyCount > WR_KEYFRAMES_MAX) s_keyCount = WR_KEYFRAMES_MAX;
    for (int j = 0; j < s_keyCount; j++) {
        s_keys[j].s = ctrlS[j];
        s_keys[j].y = TerrainNaturalY(kCtrl[j].x, kCtrl[j].y);
    }
    for (int pass = 0; pass < 3; pass++) {
        for (int j = 1; j < s_keyCount; j++) {
            float ds = s_keys[j].s - s_keys[j - 1].s;
            float maxD = 0.07f * ds;
            if (s_keys[j].y - s_keys[j - 1].y > maxD) s_keys[j].y = s_keys[j - 1].y + maxD;
            if (s_keys[j - 1].y - s_keys[j].y > maxD) s_keys[j].y = s_keys[j - 1].y - maxD;
        }
        for (int j = s_keyCount - 2; j >= 0; j--) {
            float ds = s_keys[j + 1].s - s_keys[j].s;
            float maxD = 0.07f * ds;
            if (s_keys[j].y - s_keys[j + 1].y > maxD) s_keys[j].y = s_keys[j + 1].y + maxD;
            if (s_keys[j + 1].y - s_keys[j].y > maxD) s_keys[j].y = s_keys[j + 1].y - maxD;
        }
    }
}

static int NearestSample(float x, float z, float *dist2Out)
{
    int best = 0;
    float bestD2 = 1e30f;
    for (int i = 0; i < s_route.count; i++) {
        float dx = x - s_route.p[i].x, dz = z - s_route.p[i].y;
        float d2 = dx * dx + dz * dz;
        if (d2 < bestD2) { bestD2 = d2; best = i; }
    }
    if (dist2Out) *dist2Out = bestD2;
    return best;
}

static float SignedLateral(float x, float z, int idx)
{
    int a = idx > 0 ? idx - 1 : idx;
    int b = idx < s_route.count - 1 ? idx + 1 : idx;
    float tx = s_route.p[b].x - s_route.p[a].x;
    float tz = s_route.p[b].y - s_route.p[a].y;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) return 0.0f;
    tx /= len; tz /= len;
    float px = x - s_route.p[idx].x, pz = z - s_route.p[idx].y;
    return px * (-tz) + pz * tx;
}

static float WorldSurfaceY(float x, float z)
{
    float d2;
    int idx = NearestSample(x, z, &d2);
    float d = sqrtf(d2);
    float natural = TerrainNaturalY(x, z);
    float roadY = RoadYAtS(s_route.s[idx]);
    if (d < WORLD_ROAD_HALF) return roadY;
    if (d < WORLD_ROAD_HALF + WORLD_SHOULDER) {
        float t = (d - WORLD_ROAD_HALF) / WORLD_SHOULDER;
        t = t * t * (3.0f - 2.0f * t);
        return roadY * (1.0f - t) + natural * t;
    }
    return natural;
}

static Texture2D MakeTerrainTexture(void)
{
    Image img = GenImageColor(64, 64, (Color) { 74, 118, 62, 255 });
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            unsigned char r = (unsigned char)(rand() % 18);
            Color c = GetImageColor(img, x, y);
            c.r = (unsigned char)(c.r - r + 9);
            c.g = (unsigned char)(c.g - r);
            c.b = (unsigned char)(c.b - r + 5);
            ImageDrawPixel(&img, x, y, c);
        }
    }
    for (int k = 0; k < 26; k++) {
        int px = rand() % 56, py = rand() % 56;
        int w = 4 + rand() % 8, h = 3 + rand() % 6;
        ImageDrawRectangle(&img, px, py, w, h, (Color) { 58, 96, 52, 255 });
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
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

static Color FogColor(float x, float z)
{
    float d = sqrtf(x * x + z * z);
    float t = (d - 90.0f) / (WORLD_FOG_DIST - 90.0f);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    Color sky = { 135, 206, 235, 255 };
    Color ground = { 255, 255, 255, 255 };
    ground.r = (unsigned char)(ground.r + (sky.r - ground.r) * t);
    ground.g = (unsigned char)(ground.g + (sky.g - ground.g) * t);
    ground.b = (unsigned char)(ground.b + (sky.b - ground.b) * t);
    return ground;
}

static bool BuildTerrainMesh(void)
{
    int dim = WORLD_TERRAIN_DIM;
    int verts = dim * dim;
    int quads = (dim - 1) * (dim - 1);

    Mesh mesh = { 0 };
    mesh.vertexCount = verts;
    mesh.triangleCount = quads * 2;
    mesh.vertices = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 3);
    mesh.texcoords = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 2);
    mesh.indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mesh.triangleCount * 3);
    mesh.colors = (unsigned char *)RL_MALLOC(sizeof(unsigned char) * (size_t)verts * 4);

    for (int j = 0; j < dim; j++) {
        for (int i = 0; i < dim; i++) {
            int v = j * dim + i;
            float x = -WORLD_HALF + i * WORLD_TERRAIN_STEP;
            float z = -WORLD_HALF + j * WORLD_TERRAIN_STEP;
            float y = WorldSurfaceY(x, z);
            mesh.vertices[v * 3 + 0] = x;
            mesh.vertices[v * 3 + 1] = y;
            mesh.vertices[v * 3 + 2] = z;
            mesh.texcoords[v * 2 + 0] = x / 16.0f;
            mesh.texcoords[v * 2 + 1] = z / 16.0f;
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
    s_terrain = LoadModelFromMesh(mesh);
    s_terrain.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_terrainTex;
    s_terrainLoaded = true;
    return true;
}

static bool BuildAsphaltMesh(void)
{
    int n = s_route.count;
    if (n < 2) return false;

    Mesh mesh = { 0 };
    mesh.vertexCount = n * 2;
    mesh.triangleCount = (n - 1) * 2;
    mesh.vertices = (float *)RL_MALLOC(sizeof(float) * (size_t)mesh.vertexCount * 3);
    mesh.texcoords = (float *)RL_MALLOC(sizeof(float) * (size_t)mesh.vertexCount * 2);
    mesh.indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mesh.triangleCount * 3);
    mesh.colors = (unsigned char *)RL_MALLOC(sizeof(unsigned char) * (size_t)mesh.vertexCount * 4);

    for (int i = 0; i < n; i++) {
        int a = i > 0 ? i - 1 : 0;
        int b = i < n - 1 ? i + 1 : n - 1;
        float tx = s_route.p[b].x - s_route.p[a].x;
        float tz = s_route.p[b].y - s_route.p[a].y;
        float len = sqrtf(tx * tx + tz * tz);
        if (len < 1e-6f) { tx = 1.0f; tz = 0.0f; len = 1.0f; }
        tx /= len; tz /= len;
        float nx = -tz, nz = tx;
        float x = s_route.p[i].x, z = s_route.p[i].y;
        float y = RoadYAtS(s_route.s[i]) + 0.04f;
        float v = s_route.s[i] / 10.0f;

        float vx0 = x - nx * WORLD_ROAD_HALF, vz0 = z - nz * WORLD_ROAD_HALF;
        float vx1 = x + nx * WORLD_ROAD_HALF, vz1 = z + nz * WORLD_ROAD_HALF;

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
    s_asphalt = LoadModelFromMesh(mesh);
    s_asphalt.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_roadTex;
    s_asphaltLoaded = true;
    return true;
}

bool WorldBuild(void)
{
    RouteBuild();
    if (s_route.count < 2) return false;

    if (!s_terrainTexLoaded) {
        s_terrainTex = MakeTerrainTexture();
        s_terrainTexLoaded = true;
    }
    if (!s_roadTexLoaded) {
        s_roadTex = MakeRoadTexture();
        s_roadTexLoaded = true;
    }
    BuildTerrainMesh();
    BuildAsphaltMesh();

    float x0 = s_route.p[0].x, z0 = s_route.p[0].y;
    int b = s_route.count > 4 ? 4 : s_route.count - 1;
    float tx = s_route.p[b].x - x0, tz = s_route.p[b].y - z0;
    s_startYaw = atan2f(tx, tz);
    s_start = (Vector3) { x0, WorldHeightAt(x0, z0) + 0.5f, z0 };
    s_progressHint = 0.0f;
    return true;
}

void WorldDraw(void)
{
    if (s_terrainLoaded) DrawModel(s_terrain, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
    if (s_asphaltLoaded) DrawModel(s_asphalt, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);

    for (int i = 0; i < s_route.count; i += 4) {
        if (s_route.s[i] < 2.0f) continue;
        int a = i > 0 ? i - 1 : 0;
        int b = i < s_route.count - 1 ? i + 1 : i;
        float tx = s_route.p[b].x - s_route.p[a].x;
        float tz = s_route.p[b].y - s_route.p[a].y;
        float len = sqrtf(tx * tx + tz * tz);
        if (len < 1e-6f) continue;
        tx /= len; tz /= len;
        float nx = -tz, nz = tx;
        float y = RoadYAtS(s_route.s[i]);
        for (int side = -1; side <= 1; side += 2) {
            float px = s_route.p[i].x + nx * (WORLD_ROAD_HALF + 0.55f) * side;
            float pz = s_route.p[i].y + nz * (WORLD_ROAD_HALF + 0.55f) * side;
            DrawCube((Vector3) { px, y + 0.42f, pz }, 0.14f, 0.85f, 0.14f,
                     (Color) { 168, 168, 172, 255 });
            DrawCube((Vector3) { px, y + 0.78f, pz }, 0.08f, 0.1f, 0.08f,
                     (Color) { 200, 60, 50, 255 });
        }
    }
}

void WorldUnload(void)
{
    if (s_terrainLoaded) {
        UnloadModel(s_terrain);
        s_terrainLoaded = false;
    }
    if (s_asphaltLoaded) {
        UnloadModel(s_asphalt);
        s_asphaltLoaded = false;
    }
    if (s_terrainTexLoaded) {
        UnloadTexture(s_terrainTex);
        s_terrainTexLoaded = false;
    }
    if (s_roadTexLoaded) {
        UnloadTexture(s_roadTex);
        s_roadTexLoaded = false;
    }
    s_route.count = 0;
    s_route.length = 0.0f;
}

float WorldHeightAt(float x, float z)
{
    if (s_route.count < 2) return 0.0f;
    return WorldSurfaceY(x, z);
}

void WorldSlopeAt(float x, float z, float *sX, float *sZ)
{
    *sX = 0.0f;
    *sZ = 0.0f;
    if (s_route.count < 2) return;
    float e = 0.6f;
    float hx1 = WorldHeightAt(x + e, z);
    float hx0 = WorldHeightAt(x - e, z);
    float hz1 = WorldHeightAt(x, z + e);
    float hz0 = WorldHeightAt(x, z - e);
    *sX = (hx1 - hx0) / (2.0f * e);
    *sZ = (hz1 - hz0) / (2.0f * e);
}

bool WorldOnRoad(float x, float z)
{
    if (s_route.count < 2) return false;
    float d2;
    NearestSample(x, z, &d2);
    return sqrtf(d2) < WORLD_ROAD_HALF + 0.2f;
}

bool WorldWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (s_route.count < 2 || radius <= 0.05f) return false;
    float d2;
    int idx = NearestSample(pos.x, pos.z, &d2);
    float limit = WORLD_ROAD_HALF + WORLD_WALL_MARGIN;
    if (d2 > (limit + 30.0f) * (limit + 30.0f)) return false;
    float lat = SignedLateral(pos.x, pos.z, idx);
    float absLat = fabsf(lat);
    if (absLat < limit) return false;
    int a = idx > 0 ? idx - 1 : idx;
    int b = idx < s_route.count - 1 ? idx + 1 : idx;
    float tx = s_route.p[b].x - s_route.p[a].x;
    float tz = s_route.p[b].y - s_route.p[a].y;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) return false;
    tx /= len; tz /= len;
    float sgn = (lat > 0.0f) ? 1.0f : -1.0f;
    normal->x = -tz * -sgn;
    normal->y = tx * -sgn;
    *pen = absLat - limit;
    return true;
}

Vector3 WorldStartPos(void)
{
    return s_start;
}

float WorldStartYaw(void)
{
    return s_startYaw;
}

float WorldProgressAt(float x, float z, float *distOut)
{
    if (s_route.count < 2) {
        if (distOut) *distOut = 1000.0f;
        return 0.0f;
    }
    float d2;
    int idx = NearestSample(x, z, &d2);
    float lat = SignedLateral(x, z, idx);
    float along = 0.0f;
    if (idx > 0) {
        float ax = s_route.p[idx - 1].x, az = s_route.p[idx - 1].y;
        float bx = s_route.p[idx].x, bz = s_route.p[idx].y;
        float ex = bx - ax, ez = bz - az;
        float len2 = ex * ex + ez * ez;
        float t = 0.0f;
        if (len2 > 1e-9f) t = ((x - ax) * ex + (z - az) * ez) / len2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        along = s_route.s[idx - 1] + t * (s_route.s[idx] - s_route.s[idx - 1]);
    }
    if (distOut) *distOut = sqrtf(d2 + lat * lat);
    if (d2 > 2500.0f) {
        s_progressHint = 0.0f;
        return 0.0f;
    }
    s_progressHint = along / (s_route.length > 0.0f ? s_route.length : 1.0f);
    return s_progressHint;
}

void WorldProgressReset(void)
{
    s_progressHint = 0.0f;
}

float WorldRoadLength(void)
{
    return s_route.length;
}

int WorldTriangleCount(void)
{
    int tris = 0;
    if (s_terrainLoaded) {
        for (int i = 0; i < s_terrain.meshCount; i++) tris += s_terrain.meshes[i].triangleCount;
    }
    if (s_asphaltLoaded) {
        for (int i = 0; i < s_asphalt.meshCount; i++) tris += s_asphalt.meshes[i].triangleCount;
    }
    return tris;
}

int WorldRouteCount(void)
{
    return s_route.count;
}

Vector3 WorldRoutePoint(int i)
{
    if (i < 0 || i >= s_route.count) return (Vector3) { 0.0f, 0.0f, 0.0f };
    return (Vector3) { s_route.p[i].x, RoadYAtS(s_route.s[i]), s_route.p[i].y };
}
