#include "track.h"
#include "track_model.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

#define MAX_SAMPLES 1024

static const Vector3 kCtrlSpeed[] = {
    {185.0f, 0.0f, -40.0f},  {164.0f, 6.0f, -135.0f}, {58.0f, 18.0f, -200.0f},
    {-51.0f, 30.0f, -181.0f},{-152.0f, 22.0f, -128.0f},{-195.0f, 8.0f, -40.0f},
    {-139.0f, 0.0f, 40.0f},  {-50.0f, 12.0f, 96.0f},  {58.0f, 20.0f, 120.0f},
    {152.0f, 8.0f, 66.0f},
};

static const Vector3 kCtrlTouge[] = {
    {270.0f, 130.0f, -40.0f},
    {254.0f, 106.0f, -196.0f},
    {173.0f, 84.0f, -300.0f},
    {80.0f, 70.0f, -340.0f},
    {-10.0f, 60.0f, -345.0f},
    {-100.0f, 52.0f, -310.0f},
    {-170.0f, 45.0f, -270.0f},
    {-235.0f, 36.0f, -200.0f},
    {-280.0f, 31.0f, -120.0f},
    {-296.0f, 27.0f, -40.0f},
    {-290.0f, 23.0f, 10.0f},
    {-286.0f, 20.0f, 46.0f},
    {-282.0f, 18.0f, 60.0f},
    {-268.0f, 16.0f, 74.0f},
    {-254.0f, 15.0f, 60.0f},
    {-254.0f, 13.0f, 28.0f},
    {-250.0f, 12.0f, 16.0f},
    {-236.0f, 11.0f, 2.0f},
    {-218.0f, 10.0f, 26.0f},
    {-218.0f, 8.0f, 60.0f},
    {-200.0f, 6.5f, 80.0f},
    {-182.0f, 5.5f, 58.0f},
    {-182.0f, 5.0f, 28.0f},
    {-178.0f, 4.5f, 16.0f},
    {-166.0f, 4.0f, 4.0f},
    {-150.0f, 4.0f, 26.0f},
    {-146.0f, 3.5f, 100.0f},
    {-140.0f, 3.0f, 150.0f},
    {-60.0f, 8.0f, 240.0f},
    {60.0f, 34.0f, 285.0f},
    {160.0f, 62.0f, 295.0f},
    {235.0f, 84.0f, 248.0f},
    {272.0f, 110.0f, 115.0f},
    {272.0f, 130.0f, 25.0f},
};

static const Vector3 kCtrlCity[] = {
    {-160.0f, 0.0f, -160.0f},
    {  40.0f, 0.0f, -160.0f},
    { 124.0f, 0.0f, -160.0f},
    { 142.0f, 0.0f, -142.0f},
    { 142.0f, 0.0f,   20.0f},
    { 142.0f, 0.0f,   62.0f},
    { 124.0f, 0.0f,   80.0f},
    {  96.0f, 0.0f,   80.0f},
    {  62.0f, 0.0f,   98.0f},
    {  62.0f, 0.0f,  162.0f},
    {  44.0f, 0.0f,  180.0f},
    { -40.0f, 0.0f,  180.0f},
    { -82.0f, 0.0f,  180.0f},
    {-100.0f, 0.0f,  162.0f},
    {-100.0f, 0.0f,   38.0f},
    {-118.0f, 0.0f,   20.0f},
    {-162.0f, 0.0f,   20.0f},
    {-180.0f, 0.0f,    2.0f},
    {-180.0f, 0.0f, -120.0f},
    {-180.0f, 0.0f, -142.0f},
};

typedef struct {
    const Vector3 *ctrl;
    int ctrlN;
    int subdiv;
    float halfW;
    const char *name;
    int glbIdx;
} TrackDef;

#define DEF_N(def) ((int)(sizeof(def) / sizeof((def)[0])))

static const TrackDef kTracks[] = {
    { kCtrlSpeed, DEF_N(kCtrlSpeed), 20, 6.0f, "Velocidad", 0 },
    { kCtrlTouge, DEF_N(kCtrlTouge), 22, 4.5f, "Touge Akina", 0 },
    { kCtrlCity,  DEF_N(kCtrlCity),  14, 6.5f, "Mini Ciudad", 0 },
    { NULL, 0, 0, 0.0f, "Alpina 1 (TORCS)", 1 },
    { NULL, 0, 0, 0.0f, "Alpina 2 (TORCS)", 2 },
};
#define TRACK_N ((int)(sizeof(kTracks) / sizeof(kTracks[0])))

static int s_cur = 1;
static int s_ctrlN = 0;
static int s_subdiv = 20;
static float s_halfW = 6.0f;

static Vector3 s_pts[MAX_SAMPLES];
static int s_count = 0;
static int s_buildSerial = 0;
static Mesh s_roadMesh = {0};
static Material s_mat;
static bool s_matLoaded = false;

static void SampleSpline(void)
{
    int n = s_ctrlN;
    s_count = 0;
    for (int j = 0; j < n; j++) {
        Vector3 p0 = kTracks[s_cur].ctrl[(j + n - 1) % n];
        Vector3 p1 = kTracks[s_cur].ctrl[j];
        Vector3 p2 = kTracks[s_cur].ctrl[(j + 1) % n];
        Vector3 p3 = kTracks[s_cur].ctrl[(j + 2) % n];
        for (int t = 0; t < s_subdiv; t++) {
            float u = (float)t / (float)s_subdiv;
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

bool TrackIsModelTrack(void)
{
    return kTracks[s_cur].glbIdx > 0;
}

float TrackStartYaw(void)
{
    if (kTracks[s_cur].glbIdx > 0) return TrackModelStartYaw();
    if (s_count < 2) return 0.0f;
    Vector3 a = s_pts[0];
    Vector3 b = s_pts[1];
    return atan2f(b.z - a.z, b.x - a.x);
}

void TrackBuild(void)
{
    if (kTracks[s_cur].glbIdx > 0) {
        TrackUnload();
        if (TrackModelBuild(kTracks[s_cur].glbIdx - 1)) {
            s_buildSerial++;
            return;
        }
    }
    if (s_count > 0) {
        UnloadMesh(s_roadMesh);
        s_count = 0;
        s_roadMesh.vertexCount = 0;
    }

    s_ctrlN = kTracks[s_cur].ctrlN;
    s_subdiv = kTracks[s_cur].subdiv;
    s_halfW = kTracks[s_cur].halfW;

    SampleSpline();
    if (s_count < 2) return;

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

        Vector3 aL = {a.x - px * s_halfW, ya, a.z - pz * s_halfW};
        Vector3 aR = {a.x + px * s_halfW, ya, a.z + pz * s_halfW};
        Vector3 bL = {b.x - px * s_halfW, yb, b.z - pz * s_halfW};
        Vector3 bR = {b.x + px * s_halfW, yb, b.z + pz * s_halfW};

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
    s_buildSerial++;

    if (!s_matLoaded) {
        s_mat = LoadMaterialDefault();
        s_mat.maps[MATERIAL_MAP_DIFFUSE].color = WHITE;
        s_matLoaded = true;
    }
}

void TrackDraw(void)
{
    if (kTracks[s_cur].glbIdx > 0) {
        TrackModelDraw();
        return;
    }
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
            Vector3 pos = {s_pts[i].x + px * (s_halfW + 0.5f) * s,
                           s_pts[i].y + 0.55f,
                           s_pts[i].z + pz * (s_halfW + 0.5f) * s};
            Color col = (i % 20 == 0) ? RED : WHITE;
            DrawCube(pos, 0.35f, 1.1f, 0.35f, col);
        }
    }
}

void TrackUnload(void)
{
    if (kTracks[s_cur].glbIdx > 0) TrackModelUnload();
    if (s_count > 0) {
        UnloadMesh(s_roadMesh);
        s_count = 0;
        s_roadMesh.vertexCount = 0;
    }
}

float TrackHeightAt(float x, float z)
{
    if (kTracks[s_cur].glbIdx > 0) return TrackModelHeightAt(x, z);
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
    if (kTracks[s_cur].glbIdx > 0) {
        TrackModelSlopeAt(x, z, sX, sZ);
        return;
    }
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

bool TrackWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (kTracks[s_cur].glbIdx > 0) return TrackModelWallHit(pos, radius, normal, pen);
    return false;
}

bool TrackOnRoad(float x, float z)
{
    if (kTracks[s_cur].glbIdx > 0) return TrackModelOnRoad(x, z);
    if (s_count <= 0) return true;
    float t, dist;
    ProjectToTrack(x, z, &t, &dist);
    return dist <= (s_halfW + 0.5f);
}

Vector3 TrackStartPos(void)
{
    if (kTracks[s_cur].glbIdx > 0) return TrackModelStartPos();
    if (s_count <= 0) return (Vector3){0.0f, 0.5f, 0.0f};
    return (Vector3){s_pts[0].x, s_pts[0].y + 0.5f, s_pts[0].z};
}

int TrackCount(void)
{
    return TRACK_N;
}

int TrackCurrent(void)
{
    return s_cur;
}

const char *TrackName(int idx)
{
    if (idx < 0 || idx >= TRACK_N) return "?";
    return kTracks[idx].name;
}

void TrackSelect(int idx)
{
    if (idx < 0) idx = 0;
    if (idx >= TRACK_N) idx = TRACK_N - 1;
    if (idx == s_cur && s_count > 0) return;
    s_cur = idx;
    TrackBuild();
}

int TrackBuildSerial(void)
{
    return s_buildSerial;
}

int TrackSampleCount(void)
{
    return s_count;
}

Vector3 TrackSamplePoint(int i)
{
    if (i < 0 || i >= s_count) return (Vector3){ 0.0f, 0.0f, 0.0f };
    return s_pts[i];
}

float TrackHalfWidth(void)
{
    return s_halfW;
}
