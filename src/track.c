#include "track.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

#define MAX_SAMPLES 256
#define TRACK_SUBDIV 20
#define ROAD_HALF_W 6.0f

static const Vector3 kCtrl[] = {
    {185.0f, 0.0f, -40.0f},  {164.0f, 6.0f, -135.0f}, {58.0f, 18.0f, -200.0f},
    {-51.0f, 30.0f, -181.0f},{-152.0f, 22.0f, -128.0f},{-195.0f, 8.0f, -40.0f},
    {-139.0f, 0.0f, 40.0f},  {-50.0f, 12.0f, 96.0f},  {58.0f, 20.0f, 120.0f},
    {152.0f, 8.0f, 66.0f},
};
#define CTRL_N ((int)(sizeof(kCtrl) / sizeof(kCtrl[0])))

static Vector3 s_pts[MAX_SAMPLES];
static int s_count = 0;
static Mesh s_roadMesh = {0};
static Material s_mat;
static bool s_matLoaded = false;

static void SampleSpline(void)
{
    int n = CTRL_N;
    s_count = 0;
    for (int j = 0; j < n; j++) {
        Vector3 p0 = kCtrl[(j + n - 1) % n];
        Vector3 p1 = kCtrl[j];
        Vector3 p2 = kCtrl[(j + 1) % n];
        Vector3 p3 = kCtrl[(j + 2) % n];
        for (int t = 0; t < TRACK_SUBDIV; t++) {
            float u = (float)t / (float)TRACK_SUBDIV;
            float u2 = u * u;
            float u3 = u2 * u;
            Vector3 p = {
                0.5f * ((2.0f * p1.x) + (-p0.x + p2.x) * u +
                        (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * u2 +
                        (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * u3),
                0.5f * ((2.0f * p1.y) + (-p0.y + p2.y) * u +
                        (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * u2 +
                        (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * u3),
                0.5f * ((2.0f * p1.z) + (-p0.z + p2.z) * u +
                        (2.0f * p0.z - 5.0f * p1.z + 4.0f * p2.z - p3.z) * u2 +
                        (-p0.z + 3.0f * p1.z - 3.0f * p2.z + p3.z) * u3),
            };
            if (s_count < MAX_SAMPLES) s_pts[s_count++] = p;
        }
    }
}

static int NearestSample(float x, float z)
{
    int best = 0;
    float bestD = 1e30f;
    for (int i = 0; i < s_count; i++) {
        float dx = s_pts[i].x - x;
        float dz = s_pts[i].z - z;
        float d = dx * dx + dz * dz;
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

static Vector3 SmpXZ(Vector3 p) { return (Vector3){p.x, 0.0f, p.z}; }

static int ProjectToTrack(float x, float z, float *outT, float *outDist)
{
    int i = NearestSample(x, z);
    int bestSeg = i;
    float bestT = 0.0f;
    float bestD = 1e30f;
    for (int s = 0; s < 2; s++) {
        int k = (s == 0) ? (i - 1 + s_count) % s_count : i;
        int j = (k + 1) % s_count;
        Vector3 a = SmpXZ(s_pts[k]);
        Vector3 b = SmpXZ(s_pts[j]);
        float abx = b.x - a.x, abz = b.z - a.z;
        float L2 = abx * abx + abz * abz;
        if (L2 < 1e-8f) continue;
        float t = ((x - a.x) * abx + (z - a.z) * abz) / L2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float cx = a.x + abx * t, cz = a.z + abz * t;
        float dx = x - cx, dz = z - cz;
        float d = dx * dx + dz * dz;
        if (d < bestD) { bestD = d; bestSeg = k; bestT = t; }
    }
    *outT = bestT;
    *outDist = sqrtf(bestD);
    return bestSeg;
}

void TrackBuild(void)
{
    SampleSpline();

    int quads = s_count;
    int vCount = quads * 6;
    Mesh mesh = {0};
    mesh.vertexCount = vCount;
    mesh.triangleCount = quads * 2;
    mesh.vertices = (float *)RL_MALLOC(vCount * 3 * sizeof(float));
    mesh.normals = (float *)RL_MALLOC(vCount * 3 * sizeof(float));
    mesh.texcoords = (float *)RL_MALLOC(vCount * 2 * sizeof(float));
    mesh.colors = (unsigned char *)RL_MALLOC(vCount * 4 * sizeof(unsigned char));

    float *vp = (float *)mesh.vertices;
    float *np = (float *)mesh.normals;
    float *tp = (float *)mesh.texcoords;
    unsigned char *cp = mesh.colors;

    for (int i = 0; i < s_count; i++) {
        int j = (i + 1) % s_count;
        Vector3 a = SmpXZ(s_pts[i]);
        Vector3 b = SmpXZ(s_pts[j]);
        float dx = b.x - a.x, dz = b.z - a.z;
        float len = sqrtf(dx * dx + dz * dz);
        if (len < 1e-5f) len = 1.0f;
        dx /= len; dz /= len;
        float px = -dz, pz = dx;

        float ya = s_pts[i].y;
        float yb = s_pts[j].y;

        Vector3 aL = {a.x - px * ROAD_HALF_W, ya, a.z - pz * ROAD_HALF_W};
        Vector3 aR = {a.x + px * ROAD_HALF_W, ya, a.z + pz * ROAD_HALF_W};
        Vector3 bL = {b.x - px * ROAD_HALF_W, yb, b.z - pz * ROAD_HALF_W};
        Vector3 bR = {b.x + px * ROAD_HALF_W, yb, b.z + pz * ROAD_HALF_W};

        Color col = {70, 72, 78, 255};
        if (i == 0) col = (Color){240, 240, 240, 255};
        else if (i % 16 == 0) col = (Color){120, 120, 128, 255};

        Vector3 tri[6] = {aL, bR, bL, aL, aR, bR};
        for (int v = 0; v < 6; v++) {
            *vp++ = tri[v].x; *vp++ = tri[v].y; *vp++ = tri[v].z;
            *np++ = 0.0f; *np++ = 1.0f; *np++ = 0.0f;
            *tp++ = 0.0f; *tp++ = 0.0f;
            *cp++ = col.r; *cp++ = col.g; *cp++ = col.b; *cp++ = col.a;
        }
    }

    UploadMesh(&mesh, false);
    s_roadMesh = mesh;

    if (!s_matLoaded) {
        s_mat = LoadMaterialDefault();
        s_mat.maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
        s_matLoaded = true;
    }
}

void TrackDraw(void)
{
    if (s_count <= 0) return;
    DrawMesh(s_roadMesh, s_mat, MatrixIdentity());
    for (int i = 0; i < s_count; i += 10) {
        int j = (i + 1) % s_count;
        Vector3 a = SmpXZ(s_pts[i]);
        Vector3 b = SmpXZ(s_pts[j]);
        float dx = b.x - a.x, dz = b.z - a.z;
        float len = sqrtf(dx * dx + dz * dz);
        if (len < 1e-5f) len = 1.0f;
        float px = -(dz / len), pz = (dx / len);
        for (int s = -1; s <= 1; s += 2) {
            Vector3 pos = {s_pts[i].x + px * (ROAD_HALF_W + 0.5f) * s,
                           s_pts[i].y + 0.55f,
                           s_pts[i].z + pz * (ROAD_HALF_W + 0.5f) * s};
            Color col = (i % 20 == 0) ? RED : WHITE;
            DrawCube(pos, 0.35f, 1.1f, 0.35f, col);
        }
    }
}

void TrackUnload(void)
{
    if (s_count > 0) {
        UnloadMesh(s_roadMesh);
        s_count = 0;
        s_roadMesh.vertexCount = 0;
    }
}

float TrackHeightAt(float x, float z)
{
    if (s_count <= 0) return 0.0f;
    float t, dist;
    int k = ProjectToTrack(x, z, &t, &dist);
    int j = (k + 1) % s_count;
    return s_pts[k].y + (s_pts[j].y - s_pts[k].y) * t;
}

void TrackSlopeAt(float x, float z, float *sX, float *sZ)
{
    *sX = 0.0f;
    *sZ = 0.0f;
    if (s_count <= 2) return;
    float t, dist;
    int k = ProjectToTrack(x, z, &t, &dist);
    int j = (k + 1) % s_count;
    float dx = s_pts[j].x - s_pts[k].x;
    float dz = s_pts[j].z - s_pts[k].z;
    float dy = s_pts[j].y - s_pts[k].y;
    float lenXZ = sqrtf(dx * dx + dz * dz);
    if (lenXZ < 1e-5f) return;
    float grade = dy / lenXZ;
    *sX = (dx / lenXZ) * grade;
    *sZ = (dz / lenXZ) * grade;
}

bool TrackOnRoad(float x, float z)
{
    if (s_count <= 0) return true;
    float t, dist;
    ProjectToTrack(x, z, &t, &dist);
    return dist <= (ROAD_HALF_W + 0.5f);
}

Vector3 TrackStartPos(void)
{
    if (s_count <= 0) return (Vector3){0.0f, 0.5f, 0.0f};
    return (Vector3){s_pts[0].x, s_pts[0].y + 0.5f, s_pts[0].z};
}
