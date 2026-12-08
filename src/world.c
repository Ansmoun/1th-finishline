#define _POSIX_C_SOURCE 200809L
#include "world.h"
#include "japon.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WORLD_REGION_HALF 768.0f
#define WORLD_CHUNK_SIZE 256.0f
#define WORLD_CHUNK_N 6
#define WORLD_TERRAIN_STEP 4.0f
#define WORLD_TERRAIN_DIM 65
#define WORLD_ROAD_HALF 3.5f
#define WORLD_SHOULDER 8.0f
#define WORLD_WALL_MARGIN 1.15f
#define WORLD_FOG_DIST 600.0f
#define WORLD_POST_STEP 8.0f

#define WR_SAMPLES_MAX 4096
#define WR_CTRL_MAX 96
#define WR_HASH_CELL 32.0f
#define WR_HASH_DIM 48

typedef struct {
    Vector2 p[WR_SAMPLES_MAX];
    float s[WR_SAMPLES_MAX];
    float y[WR_SAMPLES_MAX];
    int count;
    float length;
} WorldRoute;

typedef struct {
    float x, z, y;
} CtrlPt;

static WorldRoute s_route;
static Model s_chunks[WORLD_CHUNK_N * WORLD_CHUNK_N];
static bool s_chunkLoaded[WORLD_CHUNK_N * WORLD_CHUNK_N];
static Model s_asphalt;
static bool s_asphaltLoaded = false;
static Model s_posts;
static bool s_postsLoaded = false;
static Model s_lines;
static bool s_linesLoaded = false;
static Model s_rails;
static bool s_railsLoaded = false;
static Model s_decor;
static bool s_decorLoaded = false;
static Model s_chev;
static bool s_chevLoaded = false;
static Model s_earth;
static bool s_earthLoaded = false;
static Model s_hair;
static bool s_hairLoaded = false;
static Texture2D s_terrainTex;
static Texture2D s_roadTex;
static bool s_terrainTexLoaded = false;
static bool s_roadTexLoaded = false;
static Vector3 s_start;
static float s_startYaw;
static float s_progressHint;
static Vector3 s_listener;

static int s_hashStart[WR_HASH_DIM * WR_HASH_DIM + 1];
static int *s_hashItems = NULL;
static int s_hashItemCount = 0;

#define WR_KEYFRAMES_MAX 96

typedef struct {
    float s;
    float y;
} RoadKey;

static RoadKey s_keys[WR_KEYFRAMES_MAX];
static int s_keyCount = 0;

static float KeysYAtS(float s)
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

static float RoadYAtS(float s)
{
    if (s_route.count < 2) return 0.0f;
    if (s <= s_route.s[0]) return s_route.y[0];
    if (s >= s_route.s[s_route.count - 1]) return s_route.y[s_route.count - 1];
    int lo = 0, hi = s_route.count - 1;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        if (s_route.s[mid] <= s) lo = mid;
        else hi = mid;
    }
    float ds = s_route.s[hi] - s_route.s[lo];
    if (ds < 1e-6f) return s_route.y[hi];
    float t = (s - s_route.s[lo]) / ds;
    return s_route.y[lo] * (1.0f - t) + s_route.y[hi] * t;
}

#define WR_RIDGE_MAX 192
#define WR_RIDGE_SIGMA2 (2.0f * 84.0f * 84.0f)

static Vector3 s_ridge[WR_RIDGE_MAX];
static int s_ridgeCount = 0;

static float TerrainNaturalY(float x, float z)
{
    float base = 24.0f;
    base += 6.0f * sinf(x * 0.021f) * sinf(z * 0.019f);
    base += 3.0f * sinf(x * 0.043f) * sinf(z * 0.037f + 0.4f);
    float h = base;
    for (int k = 0; k < s_ridgeCount; k++) {
        float dx = x - s_ridge[k].x;
        float dz = z - s_ridge[k].z;
        float d2 = dx * dx + dz * dz;
        float hk = base + (s_ridge[k].y - base) * expf(-d2 / WR_RIDGE_SIGMA2);
        if (hk > h) h = hk;
    }
    return h;
}

static float s_sampleCut[WR_SAMPLES_MAX];
static int s_segGen[WR_SAMPLES_MAX];
static int s_segGenCur = 0;

static void PrecomputeSampleCut(void)
{
    for (int i = 0; i < s_route.count; i++) {
        float natS = TerrainNaturalY(s_route.p[i].x, s_route.p[i].y);
        s_sampleCut[i] = fabsf(natS - s_route.y[i]);
    }
}

static CtrlPt s_ctrl[WR_CTRL_MAX];
static int s_ctrlCount = 0;

static void AddCtrl(float x, float z, float y)
{
    if (s_ctrlCount >= WR_CTRL_MAX) return;
    s_ctrl[s_ctrlCount].x = x;
    s_ctrl[s_ctrlCount].z = z;
    s_ctrl[s_ctrlCount].y = y;
    s_ctrlCount++;
}

static void AddHairpinComplex(float bx, float bz, float by,
                              float tx, float tz, float ix, float iz, float dy)
{
    static const float kU1T[] = { 31.1f, 44.0f, 31.1f, 0.0f };
    static const float kU1N[] = { 12.9f, 44.0f, 75.1f, 88.0f };
    static const float kU1F[] = { 0.10f, 0.20f, 0.30f, 0.40f };
    static const float kBkT[] = { -66.0f, -133.0f, -200.0f };
    static const float kBkF[] = { 0.50f, 0.60f, 0.70f };
    static const float kU2T[] = { -217.0f, -224.0f, -217.0f, -200.0f };
    static const float kU2N[] = { 95.0f, 112.0f, 129.0f, 136.0f };
    static const float kU2F[] = { 0.76f, 0.82f, 0.88f, 0.90f };
    static const float kShT[] = { -121.0f, -42.0f, 40.0f };
    static const float kShF[] = { 0.93f, 0.96f, 0.98f };
    for (int j = 0; j < 4; j++)
        AddCtrl(bx + tx * kU1T[j] + ix * kU1N[j],
                bz + tz * kU1T[j] + iz * kU1N[j],
                by + kU1F[j] * dy);
    for (int j = 0; j < 3; j++)
        AddCtrl(bx + tx * kBkT[j] + ix * 88.0f,
                bz + tz * kBkT[j] + iz * 88.0f,
                by + kBkF[j] * dy);
    for (int j = 0; j < 4; j++)
        AddCtrl(bx + tx * kU2T[j] + ix * kU2N[j],
                bz + tz * kU2T[j] + iz * kU2N[j],
                by + kU2F[j] * dy);
    for (int j = 0; j < 3; j++)
        AddCtrl(bx + tx * kShT[j] + ix * 136.0f,
                bz + tz * kShT[j] + iz * 136.0f,
                by + kShF[j] * dy);
}

static void BuildRouteCtrl(void)
{
    s_ctrlCount = 0;
    const float kDeg = 3.14159265f / 180.0f;
    const float th0 = 205.0f * kDeg;
    const int nSpiral = 26;
    Vector2 sp[32];
    float spy[32];
    for (int k = 0; k <= nSpiral; k++) {
        float t = (float)k / (float)nSpiral;
        float th = th0 + t * 400.0f * kDeg;
        float r = 620.0f - 260.0f * t;
        sp[k].x = cosf(th) * r;
        sp[k].y = sinf(th) * r;
        spy[k] = 26.0f + 330.0f * t;
    }
    for (int k = 0; k <= nSpiral; k++) {
        AddCtrl(sp[k].x, sp[k].y, spy[k]);
        if (k == 9 || k == 18) {
            float dy = 330.0f / (float)nSpiral;
            Vector2 prev = sp[k > 0 ? k - 1 : 0];
            Vector2 next = sp[k + 1 < nSpiral ? k + 1 : nSpiral];
            float tx = next.x - prev.x, tz = next.y - prev.y;
            float tl = sqrtf(tx * tx + tz * tz);
            if (tl < 1e-4f) { tx = 1.0f; tz = 0.0f; }
            else { tx /= tl; tz /= tl; }
            float rl = sqrtf(sp[k].x * sp[k].x + sp[k].y * sp[k].y);
            float ix = -sp[k].x / rl, iz = -sp[k].y / rl;
            float dn = ix * tx + iz * tz;
            ix -= dn * tx;
            iz -= dn * tz;
            float il = sqrtf(ix * ix + iz * iz);
            if (il < 1e-4f) { ix = -tz; iz = tx; }
            else { ix /= il; iz /= il; }
            AddHairpinComplex(sp[k].x, sp[k].y, spy[k], tx, tz, ix, iz, dy);
        }
    }
}

static void BuildRoadHash(void)
{
    for (int i = 0; i <= WR_HASH_DIM * WR_HASH_DIM; i++) s_hashStart[i] = 0;
    for (int i = 0; i < s_route.count; i++) {
        int cx = (int)((s_route.p[i].x + WORLD_REGION_HALF) / WR_HASH_CELL);
        int cz = (int)((s_route.p[i].y + WORLD_REGION_HALF) / WR_HASH_CELL);
        if (cx < 0) cx = 0;
        if (cz < 0) cz = 0;
        if (cx >= WR_HASH_DIM) cx = WR_HASH_DIM - 1;
        if (cz >= WR_HASH_DIM) cz = WR_HASH_DIM - 1;
        s_hashStart[cz * WR_HASH_DIM + cx + 1]++;
    }
    for (int i = 0; i < WR_HASH_DIM * WR_HASH_DIM; i++) s_hashStart[i + 1] += s_hashStart[i];
    s_hashItemCount = s_hashStart[WR_HASH_DIM * WR_HASH_DIM];
    if (s_hashItems) free(s_hashItems);
    s_hashItems = (int *)malloc(sizeof(int) * (size_t)(s_hashItemCount > 0 ? s_hashItemCount : 1));
    int *cursor = (int *)malloc(sizeof(int) * (size_t)WR_HASH_DIM * WR_HASH_DIM);
    for (int i = 0; i < WR_HASH_DIM * WR_HASH_DIM; i++) cursor[i] = s_hashStart[i];
    for (int i = 0; i < s_route.count; i++) {
        int cx = (int)((s_route.p[i].x + WORLD_REGION_HALF) / WR_HASH_CELL);
        int cz = (int)((s_route.p[i].y + WORLD_REGION_HALF) / WR_HASH_CELL);
        if (cx < 0) cx = 0;
        if (cz < 0) cz = 0;
        if (cx >= WR_HASH_DIM) cx = WR_HASH_DIM - 1;
        if (cz >= WR_HASH_DIM) cz = WR_HASH_DIM - 1;
        int cell = cz * WR_HASH_DIM + cx;
        s_hashItems[cursor[cell]++] = i;
    }
    free(cursor);
}

static void BuildBank(void); /* peralte: definido tras NearestSample */

static void RouteBuild(void)
{
    BuildRouteCtrl();
    const int nCtrl = s_ctrlCount;

    s_route.count = 0;
    s_route.length = 0.0f;

    float ctrlS[WR_CTRL_MAX] = { 0 };
    Vector2 prev = { s_ctrl[0].x, s_ctrl[0].z };
    float step = 2.0f;
    int segments = nCtrl - 1;
    float stepU = 1.0f / 24.0f;
    for (int seg = 0; seg < segments; seg++) {
        Vector2 p0 = { s_ctrl[seg == 0 ? 0 : seg - 1].x, s_ctrl[seg == 0 ? 0 : seg - 1].z };
        Vector2 p1 = { s_ctrl[seg].x, s_ctrl[seg].z };
        Vector2 p2 = { s_ctrl[seg + 1].x, s_ctrl[seg + 1].z };
        int ni = seg + 2 < nCtrl ? seg + 2 : nCtrl - 1;
        Vector2 p3 = { s_ctrl[ni].x, s_ctrl[ni].z };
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
            if (k == 23 && seg + 1 < WR_CTRL_MAX) ctrlS[seg + 1] = s_route.length;
        }
    }

    if (s_route.count < 2) return;
    s_keyCount = nCtrl;
    if (s_keyCount > WR_KEYFRAMES_MAX) s_keyCount = WR_KEYFRAMES_MAX;
    for (int j = 0; j < s_keyCount; j++) {
        s_keys[j].s = ctrlS[j];
        s_keys[j].y = s_ctrl[j].y;
    }
    for (int pass = 0; pass < 3; pass++) {
        for (int j = 1; j < s_keyCount; j++) {
            float ds = s_keys[j].s - s_keys[j - 1].s;
            float maxD = 0.095f * ds;
            if (s_keys[j].y - s_keys[j - 1].y > maxD) s_keys[j].y = s_keys[j - 1].y + maxD;
            if (s_keys[j - 1].y - s_keys[j].y > maxD) s_keys[j].y = s_keys[j - 1].y - maxD;
        }
        for (int j = s_keyCount - 2; j >= 0; j--) {
            float ds = s_keys[j + 1].s - s_keys[j].s;
            float maxD = 0.095f * ds;
            if (s_keys[j].y - s_keys[j + 1].y > maxD) s_keys[j].y = s_keys[j + 1].y + maxD;
            if (s_keys[j + 1].y - s_keys[j].y > maxD) s_keys[j].y = s_keys[j + 1].y - maxD;
        }
    }

    for (int i = 0; i < s_route.count; i++) s_route.y[i] = KeysYAtS(s_route.s[i]);
    s_keyCount = 0;
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 1; i < s_route.count; i++) {
            float ds = s_route.s[i] - s_route.s[i - 1];
            float maxD = 0.095f * ds;
            if (s_route.y[i] - s_route.y[i - 1] > maxD) s_route.y[i] = s_route.y[i - 1] + maxD;
            if (s_route.y[i - 1] - s_route.y[i] > maxD) s_route.y[i] = s_route.y[i - 1] - maxD;
        }
        for (int i = s_route.count - 2; i >= 0; i--) {
            float ds = s_route.s[i + 1] - s_route.s[i];
            float maxD = 0.095f * ds;
            if (s_route.y[i] - s_route.y[i + 1] > maxD) s_route.y[i] = s_route.y[i + 1] + maxD;
            if (s_route.y[i + 1] - s_route.y[i] > maxD) s_route.y[i] = s_route.y[i + 1] - maxD;
        }
    }

    s_ridgeCount = 0;
    int stride = 8;
    if (s_route.count / stride > WR_RIDGE_MAX) stride = s_route.count / WR_RIDGE_MAX + 1;
    for (int i = 0; i < s_route.count; i += stride) {
        if (s_ridgeCount >= WR_RIDGE_MAX) break;
        s_ridge[s_ridgeCount].x = s_route.p[i].x;
        s_ridge[s_ridgeCount].z = s_route.p[i].y;
        s_ridge[s_ridgeCount].y = s_route.y[i];
        s_ridgeCount++;
    }
    PrecomputeSampleCut();
    BuildRoadHash();
    BuildBank();
}

/* C6/Mundo: peralte antisimetrico (patron touge japon.c): amplitud por
 * curvatura con signo, maximo WR_BANK_MAX en horquillas, perfil lineal
 * dentro de la calzada y rampa a 0 en WR_BANK_FADE m fuera del canto. */
static float s_bankAmp[WR_SAMPLES_MAX];
#define WR_BANK_MAX 0.45f
#define WR_BANK_K 14.0f
#define WR_BANK_FADE 8.0f

static void BuildBank(void)
{
    int n = s_route.count;
    if (n < 8) return;
    for (int i = 0; i < n; i++) {
        int a = i > 2 ? i - 2 : 0;
        int b = i + 2 < n ? i + 2 : n - 1;
        float h1 = atan2f(s_route.p[i].x - s_route.p[a].x,
                          s_route.p[i].y - s_route.p[a].y);
        float h2 = atan2f(s_route.p[b].x - s_route.p[i].x,
                          s_route.p[b].y - s_route.p[i].y);
        float d = h2 - h1;
        if (d > PI) d -= 2.0f * PI;
        if (d < -PI) d += 2.0f * PI;
        float ds = s_route.s[b] - s_route.s[a];
        float k = ds > 1e-4f ? d / ds : 0.0f;
        float amp = -WR_BANK_K * k;
        if (amp > WR_BANK_MAX) amp = WR_BANK_MAX;
        if (amp < -WR_BANK_MAX) amp = -WR_BANK_MAX;
        s_bankAmp[i] = amp;
    }
    for (int pass = 0; pass < 2; pass++) {
        static float tmp[WR_SAMPLES_MAX];
        for (int i = 0; i < n; i++) {
            float acc = 0.0f;
            int w = 0;
            for (int k = -5; k <= 5; k++) {
                int j = i + k;
                if (j < 0 || j >= n) continue;
                acc += s_bankAmp[j];
                w++;
            }
            tmp[i] = acc / (float)(w > 0 ? w : 1);
        }
        for (int i = 0; i < n; i++) s_bankAmp[i] = tmp[i];
    }
}

static float BankAmpAt(float s)
{
    if (s_route.count < 8) return 0.0f;
    if (s <= s_route.s[0]) return s_bankAmp[0];
    if (s >= s_route.s[s_route.count - 1])
        return s_bankAmp[s_route.count - 1];
    int lo = 0, hi = s_route.count - 1;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        if (s_route.s[mid] <= s) lo = mid;
        else hi = mid;
    }
    float ds = s_route.s[hi] - s_route.s[lo];
    if (ds < 1e-6f) return s_bankAmp[hi];
    float t = (s - s_route.s[lo]) / ds;
    return s_bankAmp[lo] * (1.0f - t) + s_bankAmp[hi] * t;
}

/* offset de altura por peralte a una distancia lateral con signo
 * (positivo = izquierda del rumbo); 0 en el eje */
static float BankYAt(float s, float lat)
{
    if (s_route.count < 8) return 0.0f;
    float ad = fabsf(lat);
    float f;
    if (ad <= WORLD_ROAD_HALF) {
        f = ad / WORLD_ROAD_HALF;
    } else {
        f = 1.0f - (ad - WORLD_ROAD_HALF) / WR_BANK_FADE;
        if (f < 0.0f) f = 0.0f;
    }
    return -BankAmpAt(s) * (lat / WORLD_ROAD_HALF) * f;
}

static int NearestSample(float x, float z, float *dist2Out)
{
    int cx = (int)((x + WORLD_REGION_HALF) / WR_HASH_CELL);
    int cz = (int)((z + WORLD_REGION_HALF) / WR_HASH_CELL);
    if (cx < 2) cx = 2;
    if (cz < 2) cz = 2;
    if (cx > WR_HASH_DIM - 3) cx = WR_HASH_DIM - 3;
    if (cz > WR_HASH_DIM - 3) cz = WR_HASH_DIM - 3;
    int best = -1;
    float bestD2 = 1e30f;
    for (int gz = cz - 2; gz <= cz + 2; gz++) {
        for (int gx = cx - 2; gx <= cx + 2; gx++) {
            int cell = gz * WR_HASH_DIM + gx;
            for (int i = s_hashStart[cell]; i < s_hashStart[cell + 1]; i++) {
                int s = s_hashItems[i];
                float dx = x - s_route.p[s].x, dz = z - s_route.p[s].y;
                float d2 = dx * dx + dz * dz;
                if (d2 < bestD2) { bestD2 = d2; best = s; }
            }
        }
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
    float natural = TerrainNaturalY(x, z);
    int cx = (int)((x + WORLD_REGION_HALF) / WR_HASH_CELL);
    int cz = (int)((z + WORLD_REGION_HALF) / WR_HASH_CELL);
    if (cx < 2) cx = 2;
    if (cz < 2) cz = 2;
    if (cx > WR_HASH_DIM - 3) cx = WR_HASH_DIM - 3;
    if (cz > WR_HASH_DIM - 3) cz = WR_HASH_DIM - 3;
    s_segGenCur++;
    float wsum = 0.0f, hsum = 0.0f;
    float bestRoadD = WORLD_ROAD_HALF;
    float bestRoadY = 0.0f;
    int anyRoad = 0;
    for (int gz = cz - 2; gz <= cz + 2; gz++) {
        for (int gx = cx - 2; gx <= cx + 2; gx++) {
            int cell = gz * WR_HASH_DIM + gx;
            for (int i = s_hashStart[cell]; i < s_hashStart[cell + 1]; i++) {
                int s = s_hashItems[i];
                for (int a = s - 1; a <= s; a++) {
                    if (a < 0 || a >= s_route.count - 1) continue;
                    if (s_segGen[a] == s_segGenCur) continue;
                    s_segGen[a] = s_segGenCur;
                    int b = a + 1;
                    float ax = s_route.p[a].x, az = s_route.p[a].y;
                    float ex = s_route.p[b].x - ax, ez = s_route.p[b].y - az;
                    float L2 = ex * ex + ez * ez;
                    float t = 0.0f;
                    if (L2 > 1e-9f) t = ((x - ax) * ex + (z - az) * ez) / L2;
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                    float px = ax + ex * t, pz = az + ez * t;
                    float dx = x - px, dz = z - pz;
                    float d = sqrtf(dx * dx + dz * dz);
                    float roadY = s_route.y[a] + (s_route.y[b] - s_route.y[a]) * t;
                    float el = sqrtf(L2);
                    float lat = 0.0f;
                    if (el > 1e-6f) {
                        float ltx = -ez / el, ltz = ex / el;
                        lat = dx * ltx + dz * ltz;
                    }
                    float segS = s_route.s[a] + (s_route.s[b] - s_route.s[a]) * t;
                    if (d < WORLD_ROAD_HALF) {
                        if (!anyRoad || d < bestRoadD) {
                            bestRoadD = d;
                            bestRoadY = roadY + BankYAt(segS, lat);
                            anyRoad = 1;
                        }
                        continue;
                    }
                    float cut = s_sampleCut[a] + (s_sampleCut[b] - s_sampleCut[a]) * t;
                    float shoulder = WORLD_SHOULDER + cut * 0.55f;
                    if (shoulder > 45.0f) shoulder = 45.0f;
                    if (d > WORLD_ROAD_HALF + shoulder) continue;
                    float u = (d - WORLD_ROAD_HALF) / shoulder;
                    if (u < 0.0f) u = 0.0f;
                    if (u > 1.0f) u = 1.0f;
                    float ss = u * u * (3.0f - 2.0f * u);
                    float w = (1.0f - ss) * (1.0f - ss) * (1.0f - ss);
                    float edgeY = roadY + BankYAt(segS, lat);
                    float hs = edgeY + (natural - edgeY) * ss;
                    hsum += hs * w;
                    wsum += w;
                }
            }
        }
    }
    if (anyRoad) return bestRoadY;
    if (wsum > 1e-6f) return hsum / wsum;
    return natural;
}

/* Criterio (b) C3/Mundo: saturacion del terreno bajo la calzada (patron
 * touge japon.c JapTerrainClamp). Todo nodo del terreno a menos de
 * WORLD_ROAD_HALF + margin del corredor (margin >= paso de rejilla, para
 * cubrir los nodos que influyen por interpolacion) no puede superar la
 * cota del asfalto en el borde (con banco) - pad; multi-segmento: se
 * aplica el bound de TODOS los segmentos cuyo corredor cubre el nodo
 * (horquillas). Solo afecta a la malla visual, no a la fisica. */
#define WR_TERRAIN_PAD 0.06f

float WorldTerrainNodeY(float x, float z)
{
    float y = WorldSurfaceY(x, z);
    if (s_route.count < 2) return y;
    int cx = (int)((x + WORLD_REGION_HALF) / WR_HASH_CELL);
    int cz = (int)((z + WORLD_REGION_HALF) / WR_HASH_CELL);
    if (cx < 2) cx = 2;
    if (cz < 2) cz = 2;
    if (cx > WR_HASH_DIM - 3) cx = WR_HASH_DIM - 3;
    if (cz > WR_HASH_DIM - 3) cz = WR_HASH_DIM - 3;
    float reach = WORLD_ROAD_HALF + WORLD_TERRAIN_STEP;
    for (int gz = cz - 2; gz <= cz + 2; gz++) {
        for (int gx = cx - 2; gx <= cx + 2; gx++) {
            int cell = gz * WR_HASH_DIM + gx;
            for (int i = s_hashStart[cell]; i < s_hashStart[cell + 1]; i++) {
                int a = s_hashItems[i];
                if (a >= s_route.count - 1) continue;
                int b = a + 1;
                float ax = s_route.p[a].x, az = s_route.p[a].y;
                float ex = s_route.p[b].x - ax, ez = s_route.p[b].y - az;
                float L2 = ex * ex + ez * ez;
                if (L2 < 1e-9f) continue;
                float t = ((x - ax) * ex + (z - az) * ez) / L2;
                bool edge = (a == 0 || a == s_route.count - 2);
                if (edge) {
                    /* extremos: extrapolar para cubrir nodos fuera del
                     * primer/ultimo segmento (poke en i=0) */
                    if (t < -1.0f) t = -1.0f;
                    if (t > 2.0f) t = 2.0f;
                } else {
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                }
                float px = ax + ex * t, pz = az + ez * t;
                float dx = x - px, dz = z - pz;
                float d = sqrtf(dx * dx + dz * dz);
                if (d > reach) continue;
                float el = sqrtf(L2);
                float lat = 0.0f;
                if (el > 1e-6f) {
                    float ltx = -ez / el, ltz = ex / el;
                    lat = dx * ltx + dz * ltz;
                }
                float latC = lat;
                if (latC > WORLD_ROAD_HALF) latC = WORLD_ROAD_HALF;
                if (latC < -WORLD_ROAD_HALF) latC = -WORLD_ROAD_HALF;
                float roadY = s_route.y[a] + (s_route.y[b] - s_route.y[a]) * t;
                float segS = s_route.s[a] + (s_route.s[b] - s_route.s[a]) * t;
                float top = roadY + 0.04f + BankYAt(segS, latC) - WR_TERRAIN_PAD;
                if (y > top) y = top;
            }
        }
    }
    return y;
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
    /* C3: las marcas viales (discontinua central, bordes) ya no se pintan
     * aqui: viven en GEOMETRIA (BuildLinesMesh), patron touge. */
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
    /* niebla relativa al OYENTE (patron japon: horneado por bake del chunk
     * y rehornedo cuando el oyente se mueve >256 m); antes era radial desde
     * el origen, lo que dejaba toda la mitad lejana de la etapa a color
     * cielo plano */
    float dx = x - s_listener.x, dz = z - s_listener.z;
    float d = sqrtf(dx * dx + dz * dz);
    float t = (d - 90.0f) / (WORLD_FOG_DIST - 90.0f);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    /* M12: la lluvia cierra la distancia (factor de japon.c) */
    t *= 1.0f + 0.95f * JaponRainLevel();
    if (t > 1.0f) t = 1.0f;
    Color sky = JaponGetSkyColor();
    /* bruma clara (patron japon.c): de noche el fundido a cielo puro no se
     * lee como niebla; el tinte nocturno horneado la deja como velo azulado */
    Color bruma = { 196, 204, 224, 255 };
    Color objetivo = {
        (unsigned char)(sky.r * 0.15f + bruma.r * 0.85f),
        (unsigned char)(sky.g * 0.15f + bruma.g * 0.85f),
        (unsigned char)(sky.b * 0.15f + bruma.b * 0.85f),
        255
    };
    Color ground = { 255, 255, 255, 255 };
    ground.r = (unsigned char)(ground.r + (objetivo.r - ground.r) * t);
    ground.g = (unsigned char)(ground.g + (objetivo.g - ground.g) * t);
    ground.b = (unsigned char)(ground.b + (objetivo.b - ground.b) * t);
    /* M5: ambiente horneado (RLSW ignora colDiffuse; en GL real el tinte de
     * material ya aplica, multiplicar aqui lo hace consistente en ambos) */
    Color amb = { 255, 255, 255, 255 };
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, &amb, NULL);
    ground.r = (unsigned char)(ground.r * amb.r / 255);
    ground.g = (unsigned char)(ground.g * amb.g / 255);
    ground.b = (unsigned char)(ground.b * amb.b / 255);
    return ground;
}

static bool BuildTerrainChunk(int ci, int cj)
{
    int dim = WORLD_TERRAIN_DIM;
    int verts = dim * dim;
    int quads = (dim - 1) * (dim - 1);
    float ox = -WORLD_REGION_HALF + (float)ci * WORLD_CHUNK_SIZE;
    float oz = -WORLD_REGION_HALF + (float)cj * WORLD_CHUNK_SIZE;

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
            float x = ox + i * WORLD_TERRAIN_STEP;
            float z = oz + j * WORLD_TERRAIN_STEP;
            float y = WorldTerrainNodeY(x, z);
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
    int slot = cj * WORLD_CHUNK_N + ci;
    s_chunks[slot] = LoadModelFromMesh(mesh);
    s_chunks[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_terrainTex;
    s_chunkLoaded[slot] = true;
    return true;
}

typedef struct {
    float *verts;
    float *uvs;
    unsigned char *colors;
    unsigned short *indices;
    int vCount, iCount, vCap, iCap;
} MeshBuilder;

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

static bool BuildPostsMesh(void)
{
    MeshBuilder mb;
    MB_Init(&mb);
    float nextPost = 2.0f;
    float nextLamp = 35.0f;
    int lampSide = 1;
    for (int i = 0; i < s_route.count; i++) {
        if (s_route.s[i] < nextPost) continue;
        nextPost = s_route.s[i] + 8.0f;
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
            float off = WORLD_ROAD_HALF + WORLD_WALL_MARGIN - 0.05f;
            float px = s_route.p[i].x + nx * off * side;
            float pz = s_route.p[i].y + nz * off * side;
            float ys = y + BankYAt(s_route.s[i], off * side);
            MB_AddBox(&mb, px, ys + 0.97f, pz, 0.07f, 0.45f, 0.07f,
                      (Color) { 168, 168, 172, 255 });
            MB_AddBox(&mb, px, ys + 1.22f, pz, 0.04f, 0.05f, 0.04f,
                      (Color) { 200, 60, 50, 255 });
        }
        /* M10: farola cada 70 m alternando lado (patron farolas de japon.c:
         * horneada en vertex color, el glow nocturno la superpone) */
        if (s_route.s[i] >= nextLamp) {
            nextLamp = s_route.s[i] + 70.0f;
            float off = WORLD_ROAD_HALF + WORLD_WALL_MARGIN + 0.7f;
            float px = s_route.p[i].x + nx * off * lampSide;
            float pz = s_route.p[i].y + nz * off * lampSide;
            float ys = y + BankYAt(s_route.s[i], off * lampSide);
            MB_AddBox(&mb, px, ys + 2.6f, pz, 0.09f, 5.2f, 0.09f,
                      (Color) { 120, 122, 128, 255 });
            MB_AddBox(&mb, px - nx * 0.55f * lampSide, ys + 5.15f,
                      pz - nz * 0.55f * lampSide, 0.10f, 0.08f, 0.10f,
                      (Color) { 140, 142, 148, 255 });
            MB_AddBox(&mb, px - nx * 0.95f * lampSide, ys + 5.05f,
                      pz - nz * 0.95f * lampSide, 0.34f, 0.10f, 0.22f,
                      (Color) { 230, 226, 205, 255 });
            lampSide = -lampSide;
        }
    }
    bool ok = MB_Build(&mb, &s_posts);
    if (ok) s_postsLoaded = true;
    return ok;
}

/* C3/Mundo: marcas viales en GEOMETRIA (patron touge japon.c C3):
 * linea de borde continua blanca a 0.45 m del canto (ancho 0.15 m) y
 * linea central discontinua de 5 m de trazo / 5 m de hueco anclada a la
 * metrica s del ribbon (trazo constante en metros, no en UV). Doble
 * cara, +0.015 m sobre el asfalto (asfalto plano a RoadYAtS + 0.04).
 * Blancas por vertice, sin textura, niebla horneada de MB_Vert. */
static bool BuildLinesMesh(void)
{
    MeshBuilder mb;
    MB_Init(&mb);
    int n = s_route.count;
    for (int i = 0; i + 1 < n; i++) {
        int a = i > 0 ? i - 1 : 0;
        int b = i < n - 1 ? i + 1 : n - 1;
        float tx = s_route.p[b].x - s_route.p[a].x;
        float tz = s_route.p[b].y - s_route.p[a].y;
        float len = sqrtf(tx * tx + tz * tz);
        if (len < 1e-6f) continue;
        tx /= len; tz /= len;
        float nx = -tz, nz = tx;
        float ya = RoadYAtS(s_route.s[i]) + 0.055f;
        float yb = RoadYAtS(s_route.s[i + 1]) + 0.055f;
        float ax = s_route.p[i].x, az = s_route.p[i].y;
        float bx = s_route.p[i + 1].x, bz = s_route.p[i + 1].y;
        for (int side = -1; side <= 1; side += 2) {
            float i0 = (WORLD_ROAD_HALF - 0.60f) * side;
            float i1 = (WORLD_ROAD_HALF - 0.45f) * side;
            float ya0 = ya + BankYAt(s_route.s[i], i0);
            float yb0 = yb + BankYAt(s_route.s[i + 1], i0);
            float ya1 = ya + BankYAt(s_route.s[i], i1);
            float yb1 = yb + BankYAt(s_route.s[i + 1], i1);
            int v0 = MB_Vert(&mb, ax + nx * i0, ya0, az + nz * i0, WHITE);
            int v1 = MB_Vert(&mb, bx + nx * i0, yb0, bz + nz * i0, WHITE);
            int v2 = MB_Vert(&mb, bx + nx * i1, yb1, bz + nz * i1, WHITE);
            int v3 = MB_Vert(&mb, ax + nx * i1, ya1, az + nz * i1, WHITE);
            MB_Tri(&mb, v0, v1, v2);
            MB_Tri(&mb, v0, v2, v3);
            MB_Tri(&mb, v0, v2, v1);
            MB_Tri(&mb, v0, v3, v2);
        }
        /* bordillo rojo-blanco en el interior de segmentos de alta
         * curvatura (patron touge japon.c BuildCurbsChunk): tira de
         * 0.85 m en el canto (half-0.90..half-0.05), tope +0.07 sobre
         * calzada, cara frontal 0.12 m, color alternado por cuad */
        {
            int a = i > 4 ? i - 4 : 0;
            int b = i + 4 < n ? i + 4 : n - 1;
            float Dx = s_route.p[b].x - 2.0f * s_route.p[i].x + s_route.p[a].x;
            float Dz = s_route.p[b].y - 2.0f * s_route.p[i].y + s_route.p[a].y;
            float Dl = sqrtf(Dx * Dx + Dz * Dz);
            if (Dl > 0.55f) {
                float dn = (Dx * nx + Dz * nz) / Dl;
                if (fabsf(dn) > 0.30f) {
                    float sgn = (dn > 0.0f) ? -1.0f : 1.0f;
                    float inL = (WORLD_ROAD_HALF - 0.90f) * sgn;
                    float outL = (WORLD_ROAD_HALF - 0.05f) * sgn;
                    float bi0 = BankYAt(s_route.s[i], inL);
                    float bi1 = BankYAt(s_route.s[i + 1], inL);
                    float bo0 = BankYAt(s_route.s[i], outL);
                    float bo1 = BankYAt(s_route.s[i + 1], outL);
                    for (int k = 0; k < 4; k++) {
                        float t0 = (float)k / 4.0f;
                        float t1 = (float)(k + 1) / 4.0f;
                        float cx0 = ax + (bx - ax) * t0;
                        float cz0 = az + (bz - az) * t0;
                        float cx1 = ax + (bx - ax) * t1;
                        float cz1 = az + (bz - az) * t1;
                        float py0 = ya - 0.055f + 0.07f + bi0;
                        float py1 = yb - 0.055f + 0.07f + bi1;
                        float qy0 = ya - 0.055f + 0.07f + bo0;
                        float qy1 = yb - 0.055f + 0.07f + bo1;
                        Color cc = ((i * 4 + k) & 1) ? (Color) { 198, 42, 42, 255 }
                                                     : (Color) { 232, 232, 232, 255 };
                        int v0 = MB_Vert(&mb, cx0 + nx * inL, py0, cz0 + nz * inL, cc);
                        int v1 = MB_Vert(&mb, cx1 + nx * inL, py1, cz1 + nz * inL, cc);
                        int v2 = MB_Vert(&mb, cx1 + nx * outL, qy1, cz1 + nz * outL, cc);
                        int v3 = MB_Vert(&mb, cx0 + nx * outL, qy0, cz0 + nz * outL, cc);
                        MB_Tri(&mb, v0, v1, v2);
                        MB_Tri(&mb, v0, v2, v3);
                        int f0 = MB_Vert(&mb, cx0 + nx * outL, qy0, cz0 + nz * outL, cc);
                        int f1 = MB_Vert(&mb, cx1 + nx * outL, qy1, cz1 + nz * outL, cc);
                        int f2 = MB_Vert(&mb, cx1 + nx * outL, py1 - 0.12f, cz1 + nz * outL, cc);
                        int f3 = MB_Vert(&mb, cx0 + nx * outL, py0 - 0.12f, cz0 + nz * outL, cc);
                        MB_Tri(&mb, f0, f1, f2);
                        MB_Tri(&mb, f0, f2, f3);
                    }
                }
            }
        }
        float ds = s_route.s[i + 1] - s_route.s[i];
        if (ds < 1e-4f) continue;
        int k0 = (int)floorf(s_route.s[i] / 10.0f);
        int k1 = (int)floorf(s_route.s[i + 1] / 10.0f);
        for (int k = k0; k <= k1; k++) {
            float da = (float)k * 10.0f;
            float db = da + 5.0f;
            if (da < s_route.s[i]) da = s_route.s[i];
            if (db > s_route.s[i + 1]) db = s_route.s[i + 1];
            if (db - da < 0.4f) continue;
            float t0 = (da - s_route.s[i]) / ds;
            float t1 = (db - s_route.s[i]) / ds;
            float px0 = ax + (bx - ax) * t0, pz0 = az + (bz - az) * t0;
            float px1 = ax + (bx - ax) * t1, pz1 = az + (bz - az) * t1;
            float sA0 = s_route.s[i] + (da - s_route.s[i]);
            float sB0 = s_route.s[i] + (db - s_route.s[i]);
            float py0 = ya + (yb - ya) * t0 + BankYAt(sA0, -0.075f);
            float py1 = ya + (yb - ya) * t1 + BankYAt(sB0, -0.075f);
            float py2 = ya + (yb - ya) * t1 + BankYAt(sB0, 0.075f);
            float py3 = ya + (yb - ya) * t0 + BankYAt(sA0, 0.075f);
            int w0 = MB_Vert(&mb, px0 - nx * 0.075f, py0, pz0 - nz * 0.075f, WHITE);
            int w1 = MB_Vert(&mb, px1 - nx * 0.075f, py1, pz1 - nz * 0.075f, WHITE);
            int w2 = MB_Vert(&mb, px1 + nx * 0.075f, py2, pz1 + nz * 0.075f, WHITE);
            int w3 = MB_Vert(&mb, px0 + nx * 0.075f, py3, pz0 + nz * 0.075f, WHITE);
            MB_Tri(&mb, w0, w1, w2);
            MB_Tri(&mb, w0, w2, w3);
            MB_Tri(&mb, w0, w2, w1);
            MB_Tri(&mb, w0, w3, w2);
        }
    }
    bool ok = MB_Build(&mb, &s_lines);
    if (ok) s_linesLoaded = true;
    return ok;
}

/* C3/Mundo: guardarraya W-beam REAL para el prototipo (antes solo
 * delineadores cada 8 m). Mismo perfil AASHTO M180 que el touge
 * (japon.c RailCross): canto 0.31 m, cresta superior a 0.75 m, crestas
 * hacia la calzada, postes cada 4 m detras de la viga. Extruido a lo
 * largo del ribbon con subdivision adaptativa (cuerda < 5 cm). */
#define WRL_PN 5
static const float kWrT[WRL_PN] = { 0.000f, 0.038f, 0.000f, 0.038f, 0.000f };
static const float kWrY[WRL_PN] = { 0.44f, 0.51f, 0.60f, 0.69f, 0.75f };
static const unsigned char kWrShade[WRL_PN] = { 255, 205, 235, 205, 255 };

static Color WrSteel(int k)
{
    unsigned char s = kWrShade[k];
    Color c = { (unsigned char)(150 * s / 255),
                (unsigned char)(152 * s / 255),
                (unsigned char)(156 * s / 255), 255 };
    return c;
}

static int WrSubdiv(float ax, float az, float bx, float bz,
                    float cx, float cz, float segLen)
{
    float dx1 = bx - ax, dz1 = bz - az;
    float dx2 = cx - bx, dz2 = cz - bz;
    float cross = dx1 * dz2 - dz1 * dx2;
    float l1 = sqrtf(dx1 * dx1 + dz1 * dz1);
    float l2 = sqrtf(dx2 * dx2 + dz2 * dz2);
    if (l1 < 1e-4f || l2 < 1e-4f) return 1;
    float r = l1 * l2 * (l1 + l2) * 0.5f / (2.0f * fabsf(cross) + 1e-9f);
    if (r > 400.0f) return 1;
    float half = segLen * 0.5f;
    float disc = r * r - half * half;
    float dev = (disc > 0.0f) ? r - sqrtf(disc) : half;
    int n = (int)ceilf(sqrtf(dev * 20.0f));
    if (n < 1) n = 1;
    if (n > 8) n = 8;
    return n;
}

static bool BuildRailsMesh(void)
{
    int n = s_route.count;
    if (n < 2) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 0; i + 1 < n; i++) {
        int ia = i > 0 ? i - 1 : i;
        int ib = i + 2 < n ? i + 2 : i + 1;
        float ax = s_route.p[ia].x, az = s_route.p[ia].y;
        float bx = s_route.p[i + 1].x, bz = s_route.p[i + 1].y;
        float cx2 = s_route.p[ib].x, cz2 = s_route.p[ib].y;
        float segLen = s_route.s[i + 1] - s_route.s[i];
        int sub = WrSubdiv(ax, az, bx, bz, cx2, cz2, segLen);
        float tx = bx - s_route.p[i].x;
        float tz = bz - s_route.p[i].y;
        float ln = sqrtf(tx * tx + tz * tz);
        if (ln < 1e-6f) continue;
        float nx = -tz / ln, nz = tx / ln;
        for (int side = -1; side <= 1; side += 2) {
            float off = WORLD_ROAD_HALF + WORLD_WALL_MARGIN - 0.05f;
            float yBase = RoadYAtS(s_route.s[i]) + 0.04f +
                          BankYAt(s_route.s[i], off * side);
            float yNext = RoadYAtS(s_route.s[i + 1]) + 0.04f +
                          BankYAt(s_route.s[i + 1], off * side);
            int vA[WRL_PN], vB[WRL_PN];
            bool haveA = false;
            for (int k = 0; k <= sub; k++) {
                float t = (float)k / (float)sub;
                float px = s_route.p[i].x + tx * t;
                float pz = s_route.p[i].y + tz * t;
                float py = yBase + (yNext - yBase) * t;
                float ex = px + nx * (WORLD_ROAD_HALF + WORLD_WALL_MARGIN
                                      - 0.05f) * side;
                float ez = pz + nz * (WORLD_ROAD_HALF + WORLD_WALL_MARGIN
                                      - 0.05f) * side;
                for (int kk = 0; kk < WRL_PN; kk++)
                    vB[kk] = MB_Vert(&mb, ex - nx * (float)side * kWrT[kk],
                                     py + kWrY[kk], ez - nz * (float)side * kWrT[kk],
                                     WrSteel(kk));
                if (haveA) {
                    for (int kk = 0; kk + 1 < WRL_PN; kk++) {
                        if (side < 0) {
                            MB_Tri(&mb, vA[kk], vB[kk], vB[kk + 1]);
                            MB_Tri(&mb, vA[kk], vB[kk + 1], vA[kk + 1]);
                        } else {
                            MB_Tri(&mb, vB[kk], vA[kk], vA[kk + 1]);
                            MB_Tri(&mb, vB[kk], vA[kk + 1], vB[kk + 1]);
                        }
                    }
                }
                memcpy(vA, vB, sizeof(vA));
                haveA = true;
            }
            /* postes cada 4 m de arco, detras de la viga (2 quads cruzados) */
            int q0 = (int)(s_route.s[i] / 4.0f) + 1;
            int q1 = (int)(s_route.s[i + 1] / 4.0f);
            for (int q = q0; q <= q1; q++) {
                float t = (float)q * 4.0f;
                if (segLen < 1e-6f) continue;
                t = (t - s_route.s[i]) / segLen;
                if (t < 0.0f || t > 1.0f) continue;
                float px = s_route.p[i].x + tx * t;
                float pz = s_route.p[i].y + tz * t;
                float py = yBase + (yNext - yBase) * t;
                float gx = px + nx * (WORLD_ROAD_HALF + WORLD_WALL_MARGIN
                                      + 0.09f) * side;
                float gz = pz + nz * (WORLD_ROAD_HALF + WORLD_WALL_MARGIN
                                      + 0.09f) * side;
                Color pc = { 128, 130, 134, 255 };
                float y0 = py - 0.10f, y1 = py + 0.58f;
                int a = MB_Vert(&mb, gx - nx * 0.07f, y0, gz - nz * 0.07f, pc);
                int b = MB_Vert(&mb, gx + nx * 0.07f, y0, gz + nz * 0.07f, pc);
                int d = MB_Vert(&mb, gx + nx * 0.07f, y1, gz + nz * 0.07f, pc);
                int e = MB_Vert(&mb, gx - nx * 0.07f, y1, gz - nz * 0.07f, pc);
                MB_Tri(&mb, a, b, d);
                MB_Tri(&mb, a, d, e);
                MB_Tri(&mb, a, d, b);
                MB_Tri(&mb, a, e, d);
                float px2 = -nz, pz2 = nx;
                int f0 = MB_Vert(&mb, gx - px2 * 0.07f, y0, gz - pz2 * 0.07f, pc);
                int f1 = MB_Vert(&mb, gx + px2 * 0.07f, y0, gz + pz2 * 0.07f, pc);
                int f2 = MB_Vert(&mb, gx + px2 * 0.07f, y1, gz + pz2 * 0.07f, pc);
                int f3 = MB_Vert(&mb, gx - px2 * 0.07f, y1, gz - pz2 * 0.07f, pc);
                MB_Tri(&mb, f0, f1, f2);
                MB_Tri(&mb, f0, f2, f3);
                MB_Tri(&mb, f0, f2, f1);
                MB_Tri(&mb, f0, f3, f2);
            }
        }
    }
    bool ok = MB_Build(&mb, &s_rails);
    if (ok) s_railsLoaded = true;
    return ok;
}

/* B5/#28/Mundo: chevron amarillo/negro en horquillas (r < 30 m), patron
 * touge japon.c EmitChevron/BuildChevronsChunk: 3 franjas verticales
 * (amarillo-negro-amarillo) sobre poste, cara mirando al conductor que
 * llega (normal = -tangente), colocadas en el EXTERIOR de la curva
 * detras de la guardarraya (ROAD_HALF+1.4 = 4.9 m) */
static void EmitChevronW(MeshBuilder *mb, float x, float z, float gy,
                         float tx, float tz)
{
    Color yel = { 244, 196, 48, 255 };
    Color blk = { 26, 24, 22, 255 };
    MB_AddBox(mb, x, gy + 0.65f, z, 0.05f, 0.65f, 0.05f,
              (Color) { 26, 24, 22, 255 });
    float nx2 = -tz, nz2 = tx;
    float rx = -nz2, rz = nx2;
    float y0 = gy + 1.10f, y1 = gy + 1.86f;
    for (int k = 0; k < 3; k++) {
        float off = 0.40f * (float)(k - 1);
        float cx = x + rx * off, cz = z + rz * off;
        Color cc = (k == 1) ? blk : yel;
        int a = MB_Vert(mb, cx - rx * 0.10f, y0, cz - rz * 0.10f, cc);
        int b = MB_Vert(mb, cx + rx * 0.10f, y0, cz + rz * 0.10f, cc);
        int c = MB_Vert(mb, cx + rx * 0.10f, y1, cz + rz * 0.10f, cc);
        int d = MB_Vert(mb, cx - rx * 0.10f, y1, cz - rz * 0.10f, cc);
        MB_Tri(mb, a, b, c);
        MB_Tri(mb, a, c, d);
        MB_Tri(mb, a, c, b);
        MB_Tri(mb, a, d, c);
    }
}

static bool BuildChevronsMesh(void)
{
    int n = s_route.count;
    if (n < 8) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 2; i + 2 < n; i++) {
        if ((i & 1) != 0) continue;
        float ax = s_route.p[i - 2].x, az = s_route.p[i - 2].y;
        float bx = s_route.p[i + 2].x, bz = s_route.p[i + 2].y;
        float chL = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        if (chL < 1e-4f) continue;
        float Dx = s_route.p[i + 2].x - 2.0f * s_route.p[i].x + ax;
        float Dz = s_route.p[i + 2].y - 2.0f * s_route.p[i].y + az;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        if (Dl < 1e-5f) continue;
        float r = chL * chL / (8.0f * Dl);
        if (r > 30.0f) continue;
        int ia = i > 0 ? i - 1 : 0;
        int ib = i + 1 < n ? i + 1 : i;
        float tx = s_route.p[ib].x - s_route.p[ia].x;
        float tz = s_route.p[ib].y - s_route.p[ia].y;
        float ln = sqrtf(tx * tx + tz * tz);
        if (ln < 1e-6f) continue;
        tx /= ln; tz /= ln;
        float nx = -tz, nz = tx;
        float dn = (Dx * nx + Dz * nz) / Dl;
        int side = (dn > 0.0f) ? -1 : 1;
        float px = s_route.p[i].x + nx * (WORLD_ROAD_HALF + 1.4f) * side;
        float pz = s_route.p[i].y + nz * (WORLD_ROAD_HALF + 1.4f) * side;
        float gy = WorldSurfaceY(px, pz);
        EmitChevronW(&mb, px, pz, gy, tx, tz);
    }
    bool ok = MB_Build(&mb, &s_chev);
    if (ok) s_chevLoaded = true;
    return ok;
}

/* B5/#28/Mundo: obra de tierra en cortes (patron touge japon.c
 * BuildEarthworksChunk): donde el terreno natural corta la via, muro de
 * contencion detras de la guardarraya (hormigon en cortes altos >=1.6 m,
 * tierra marron en bajos) y cuneta sombreada pegada al pie en el mismo
 * lado. El corte se mide contra TerrainNaturalY (el shoulder ya mezcla). */
static bool BuildEarthworksMesh(void)
{
    int n = s_route.count;
    if (n < 2) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    Color ditch = { 58, 55, 50, 255 };
    float wallOff = WORLD_ROAD_HALF + WORLD_WALL_MARGIN + 0.20f;
    float ditchIn = WORLD_ROAD_HALF + WORLD_WALL_MARGIN + 0.05f;
    float ditchOut = WORLD_ROAD_HALF + WORLD_WALL_MARGIN + 0.70f;
    for (int i = 0; i + 1 < n; i++) {
        int ia = i > 0 ? i - 1 : 0;
        int ib = i + 2 < n ? i + 2 : i + 1;
        float tx = s_route.p[ib].x - s_route.p[ia].x;
        float tz = s_route.p[ib].y - s_route.p[ia].y;
        float ln = sqrtf(tx * tx + tz * tz);
        if (ln < 1e-6f) continue;
        tx /= ln; tz /= ln;
        float nx = -tz, nz = tx;
        int ja = i + 1 > 0 ? i : 0;
        int jb = i + 2 < n ? i + 2 : i + 1;
        float tx2 = s_route.p[jb].x - s_route.p[ja].x;
        float tz2 = s_route.p[jb].y - s_route.p[ja].y;
        float ln2 = sqrtf(tx2 * tx2 + tz2 * tz2);
        if (ln2 < 1e-6f) continue;
        tx2 /= ln2; tz2 /= ln2;
        float nx2 = -tz2, nz2 = tx2;
        float ry = RoadYAtS(s_route.s[i]);
        float ry1 = RoadYAtS(s_route.s[i + 1]);
        for (int side = -1; side <= 1; side += 2) {
            float qx = s_route.p[i].x + nx * (wallOff + 1.0f) * side;
            float qz = s_route.p[i].y + nz * (wallOff + 1.0f) * side;
            float ty = TerrainNaturalY(qx, qz);
            float diff = ty - ry;
            if (diff < 0.55f) continue;
            float wh = diff + 0.25f;
            if (wh > 2.6f) wh = 2.6f;
            float wx0 = s_route.p[i].x + nx * wallOff * side;
            float wz0 = s_route.p[i].y + nz * wallOff * side;
            float wx1 = s_route.p[i + 1].x + nx2 * wallOff * side;
            float wz1 = s_route.p[i + 1].y + nz2 * wallOff * side;
            Color wcol = { 196, 193, 188, 255 };
            if (wh < 1.6f) {
                unsigned int hsh = (unsigned int)i * 2654435761u;
                hsh ^= hsh >> 13;
                hsh *= 1274126177u;
                int tt = (int)((hsh >> 7) & 7u);
                wcol = (Color) { (unsigned char)(132 + tt * 4),
                                 (unsigned char)(100 + tt * 3),
                                 (unsigned char)(70 + tt * 2), 255 };
            }
            int w0 = MB_Vert(&mb, wx0, ry + 0.05f, wz0, wcol);
            int w1 = MB_Vert(&mb, wx1, ry1 + 0.05f, wz1, wcol);
            int w2 = MB_Vert(&mb, wx1, ry1 + 0.05f + wh, wz1, wcol);
            int w3 = MB_Vert(&mb, wx0, ry + 0.05f + wh, wz0, wcol);
            if (side < 0) {
                MB_Tri(&mb, w0, w1, w2);
                MB_Tri(&mb, w0, w2, w3);
            } else {
                MB_Tri(&mb, w1, w0, w3);
                MB_Tri(&mb, w1, w3, w2);
            }
            float d0x = s_route.p[i].x + nx * ditchIn * side;
            float d0z = s_route.p[i].y + nz * ditchIn * side;
            float d1x = s_route.p[i].x + nx * ditchOut * side;
            float d1z = s_route.p[i].y + nz * ditchOut * side;
            float d2x = s_route.p[i + 1].x + nx2 * ditchOut * side;
            float d2z = s_route.p[i + 1].y + nz2 * ditchOut * side;
            float d3x = s_route.p[i + 1].x + nx2 * ditchIn * side;
            float d3z = s_route.p[i + 1].y + nz2 * ditchIn * side;
            int c0 = MB_Vert(&mb, d0x, ry + 0.03f, d0z, ditch);
            int c1 = MB_Vert(&mb, d3x, ry1 + 0.03f, d3z, ditch);
            int c2 = MB_Vert(&mb, d2x, WorldSurfaceY(d2x, d2z) + 0.06f, d2z, ditch);
            int c3 = MB_Vert(&mb, d1x, WorldSurfaceY(d1x, d1z) + 0.06f, d1z, ditch);
            if (side < 0) {
                MB_Tri(&mb, c0, c1, c2);
                MB_Tri(&mb, c0, c2, c3);
            } else {
                MB_Tri(&mb, c1, c0, c3);
                MB_Tri(&mb, c1, c3, c2);
            }
        }
    }
    bool ok = MB_Build(&mb, &s_earth);
    if (ok) s_earthLoaded = true;
    return ok;
}

/* B3+B7/Mundo: senalizacion de horquillas (patron touge japon.c
 * BuildHairpinBandsChunk): bandas rojo/blancas de emergencia en el borde
 * EXTERIOR (r<30, franjas de 2 m por arco), marcas de derrapaje oscuras
 * en la aproximacion (curva r<25 mas adelante, intermitentes cada 16 m)
 * y flechas blancas de carril (una cada ~48 m por sentido). Alturas
 * relativas al asfalto con peralte via WorldHeightAt. */
static float HairpinRadiusAt(int i, int *sideOut)
{
    int n = s_route.count;
    int a = i - 2 > 0 ? i - 2 : 0;
    int b = i + 2 < n ? i + 2 : n - 1;
    float chL = sqrtf((s_route.p[b].x - s_route.p[a].x) *
                          (s_route.p[b].x - s_route.p[a].x) +
                      (s_route.p[b].y - s_route.p[a].y) *
                          (s_route.p[b].y - s_route.p[a].y));
    if (chL < 1e-4f) return 1e9f;
    float Dx = s_route.p[b].x - 2.0f * s_route.p[i].x + s_route.p[a].x;
    float Dz = s_route.p[b].y - 2.0f * s_route.p[i].y + s_route.p[a].y;
    float Dl = sqrtf(Dx * Dx + Dz * Dz);
    if (Dl < 1e-5f) return 1e9f;
    int ia = i > 0 ? i - 1 : 0;
    int ib = i + 1 < n ? i + 1 : i;
    float tx = s_route.p[ib].x - s_route.p[ia].x;
    float tz = s_route.p[ib].y - s_route.p[ia].y;
    float ln = sqrtf(tx * tx + tz * tz);
    if (ln < 1e-6f) return 1e9f;
    tx /= ln; tz /= ln;
    float dn = (Dx * (-tz) + Dz * tx) / Dl;
    *sideOut = (dn > 0.0f) ? -1 : 1;
    return chL * chL / (8.0f * Dl);
}

static void HairpinNormal(int i, float *nx, float *nz)
{
    int n = s_route.count;
    int ia = i > 0 ? i - 1 : 0;
    int ib = i + 1 < n ? i + 1 : i;
    float tx = s_route.p[ib].x - s_route.p[ia].x;
    float tz = s_route.p[ib].y - s_route.p[ia].y;
    float ln = sqrtf(tx * tx + tz * tz);
    if (ln < 1e-6f) { *nx = 1.0f; *nz = 0.0f; return; }
    *nx = -tz / ln;
    *nz = tx / ln;
}

static bool BuildHairpinMesh(void)
{
    int n = s_route.count;
    if (n < 12) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    Color red = { 196, 38, 30, 255 };
    Color wht = { 238, 235, 228, 255 };
    Color skid = { 54, 52, 50, 255 };
    Color arc = { 240, 238, 232, 255 };
    for (int i = 2; i + 2 < n; i++) {
        int side = 0;
        float r = HairpinRadiusAt(i, &side);
        /* B3: banda de emergencia en el borde exterior, franjas 2 m */
        if (r < 30.0f) {
            float nx, nz, nx2, nz2;
            HairpinNormal(i, &nx, &nz);
            HairpinNormal(i + 1, &nx2, &nz2);
            Color col = (((int)(s_route.s[i] * 0.5f)) & 1) ? red : wht;
            float l0 = (WORLD_ROAD_HALF - 0.65f) * side;
            float l1 = WORLD_ROAD_HALF * side;
            float p0x = s_route.p[i].x + nx * l0;
            float p0z = s_route.p[i].y + nz * l0;
            float p1x = s_route.p[i].x + nx * l1;
            float p1z = s_route.p[i].y + nz * l1;
            float p2x = s_route.p[i + 1].x + nx2 * l1;
            float p2z = s_route.p[i + 1].y + nz2 * l1;
            float p3x = s_route.p[i + 1].x + nx2 * l0;
            float p3z = s_route.p[i + 1].y + nz2 * l0;
            int b0 = MB_Vert(&mb, p0x, WorldHeightAt(p0x, p0z) + 0.06f, p0z, col);
            int b1 = MB_Vert(&mb, p1x, WorldHeightAt(p1x, p1z) + 0.06f, p1z, col);
            int b2 = MB_Vert(&mb, p2x, WorldHeightAt(p2x, p2z) + 0.06f, p2z, col);
            int b3 = MB_Vert(&mb, p3x, WorldHeightAt(p3x, p3z) + 0.06f, p3z, col);
            if (side > 0) {
                MB_Tri(&mb, b0, b1, b2);
                MB_Tri(&mb, b0, b2, b3);
            } else {
                MB_Tri(&mb, b1, b0, b3);
                MB_Tri(&mb, b1, b3, b2);
            }
        }
        /* B7: marcas de derrapaje en la aproximacion (curva cerrada
         * r<25 a i+8), intermitentes cada 16 m */
        {
            int ja = i + 8 < n ? i + 8 : n - 1;
            int jb = ja + 4 < n ? ja + 4 : n - 1;
            int jc = ja - 4 > 0 ? ja - 4 : 0;
            float ax2 = s_route.p[jb].x, az2 = s_route.p[jb].y;
            float bx2 = s_route.p[jc].x, bz2 = s_route.p[jc].y;
            float chL2 = sqrtf((bx2 - ax2) * (bx2 - ax2) +
                               (bz2 - az2) * (bz2 - az2));
            if (chL2 > 1e-4f) {
                float Dx2 = bx2 - 2.0f * s_route.p[ja].x + ax2;
                float Dz2 = bz2 - 2.0f * s_route.p[ja].y + az2;
                float Dl2 = sqrtf(Dx2 * Dx2 + Dz2 * Dz2);
                float r2 = (Dl2 > 1e-5f) ? chL2 * chL2 / (8.0f * Dl2) : 1e9f;
                if (r2 < 25.0f && (((int)(s_route.s[i] / 16.0f)) & 1)) {
                    float nx, nz, nx2, nz2;
                    HairpinNormal(i, &nx, &nz);
                    HairpinNormal(i + 1, &nx2, &nz2);
                    float la[2][2] = {
                        { (WORLD_ROAD_HALF - 0.85f) * side, (WORLD_ROAD_HALF - 1.15f) * side },
                        { (WORLD_ROAD_HALF - 1.25f) * side, (WORLD_ROAD_HALF - 1.55f) * side }
                    };
                    for (int q = 0; q < 2; q++) {
                        float p0x = s_route.p[i].x + nx * la[q][0];
                        float p0z = s_route.p[i].y + nz * la[q][0];
                        float p1x = s_route.p[i].x + nx * la[q][1];
                        float p1z = s_route.p[i].y + nz * la[q][1];
                        float p2x = s_route.p[i + 1].x + nx2 * la[q][0];
                        float p2z = s_route.p[i + 1].y + nz2 * la[q][0];
                        float p3x = s_route.p[i + 1].x + nx2 * la[q][1];
                        float p3z = s_route.p[i + 1].y + nz2 * la[q][1];
                        int w0 = MB_Vert(&mb, p0x, WorldHeightAt(p0x, p0z) + 0.02f, p0z, skid);
                        int w1 = MB_Vert(&mb, p1x, WorldHeightAt(p1x, p1z) + 0.02f, p1z, skid);
                        int w2 = MB_Vert(&mb, p2x, WorldHeightAt(p2x, p2z) + 0.02f, p2z, skid);
                        int w3 = MB_Vert(&mb, p3x, WorldHeightAt(p3x, p3z) + 0.02f, p3z, skid);
                        if (side > 0) {
                            MB_Tri(&mb, w0, w3, w2);
                            MB_Tri(&mb, w0, w2, w1);
                        } else {
                            MB_Tri(&mb, w0, w1, w2);
                            MB_Tri(&mb, w0, w2, w3);
                        }
                    }
                }
                /* B7: flechas de carril antes de la horquilla, una cada
                 * ~48 m por sentido */
                if (r2 < 25.0f &&
                    (int)(s_route.s[i] / 48.0f) != (int)(s_route.s[i - 1] / 48.0f)) {
                    float tx3, tz3;
                    HairpinNormal(i, &tx3, &tz3);
                    float lsc = WORLD_ROAD_HALF * (1.0f / 4.0f);
                    float ay0 = WorldHeightAt(s_route.p[i].x, s_route.p[i].y) + 0.05f;
                    for (int d = 1; d >= -1; d -= 2) {
                        float ux = -tz3 * (float)d, uz = tx3 * (float)d;
                        float ox = s_route.p[i].x + tx3 * (float)d * 1.9f * lsc;
                        float oz = s_route.p[i].y + tz3 * (float)d * 1.9f * lsc;
                        float pxr = -uz, pzr = ux;
                        float a0x = ox - ux * 0.75f + pxr * 0.10f;
                        float a0z = oz - uz * 0.75f + pzr * 0.10f;
                        float a1x = ox - ux * 0.75f - pxr * 0.10f;
                        float a1z = oz - uz * 0.75f - pzr * 0.10f;
                        float a2x = ox + ux * 0.15f - pxr * 0.10f;
                        float a2z = oz + ux * 0.15f - pzr * 0.10f;
                        float a3x = ox + ux * 0.15f + pxr * 0.10f;
                        float a3z = oz + ux * 0.15f + pzr * 0.10f;
                        int f0 = MB_Vert(&mb, a0x, ay0, a0z, arc);
                        int f1 = MB_Vert(&mb, a1x, ay0, a1z, arc);
                        int f2 = MB_Vert(&mb, a2x, ay0, a2z, arc);
                        int f3 = MB_Vert(&mb, a3x, ay0, a3z, arc);
                        MB_Tri(&mb, f0, f1, f2);
                        MB_Tri(&mb, f0, f2, f3);
                        MB_Tri(&mb, f0, f2, f1);
                        MB_Tri(&mb, f0, f3, f2);
                        float b0x = ox + ux * 0.15f + pxr * 0.30f;
                        float b0z = oz + uz * 0.15f + pzr * 0.30f;
                        float b1x = ox + ux * 0.15f - pxr * 0.30f;
                        float b1z = oz + uz * 0.15f - pzr * 0.30f;
                        float b2x = ox + ux * 0.60f;
                        float b2z = oz + uz * 0.60f;
                        int g0 = MB_Vert(&mb, b0x, ay0, b0z, arc);
                        int g1 = MB_Vert(&mb, b1x, ay0, b1z, arc);
                        int g2 = MB_Vert(&mb, b2x, ay0, b2z, arc);
                        MB_Tri(&mb, g0, g1, g2);
                        MB_Tri(&mb, g0, g2, g1);
                    }
                }
            }
        }
    }
    bool ok = MB_Build(&mb, &s_hair);
    if (ok) s_hairLoaded = true;
    return ok;
}

/* C4: true si (x,z) cae a menos de r metros de alguna cresta */
static bool IsNearCrest(float x, float z, const Vector2 *crests, int n, float r)
{
    float r2 = r * r;
    for (int i = 0; i < n; i++) {
        float dx = x - crests[i].x, dz = z - crests[i].y;
        if (dx * dx + dz * dz < r2) return true;
    }
    return false;
}

/* C4/Mundo fase 2: colocacion determinista de la casa k del pueblo del
 * pie (valle = segmento de menor altitud). Compartida por el horneado
 * (BuildDecorMesh) y el glow nocturno (WTownGlowDraw). */
#define WTOWN_HOUSE_N 19

static bool WTownHouse(int k, Vector3 *pos, float *w, float *dep, float *h,
                       float *r1out)
{
    int nT = s_route.count;
    if (nT < 16 || k < 0 || k >= WTOWN_HOUSE_N) return false;
    int townI = 0;
    float townY = 1e9f;
    for (int i = 4; i + 4 < nT; i++) {
        float y = RoadYAtS(s_route.s[i]);
        if (y < townY) { townY = y; townI = i; }
    }
    int i = townI + 2 + k * 3;
    if (i < 2 || i + 2 >= nT) return false;
    unsigned tseed = 4242u;
    float r0 = 0.0f, r1 = 0.0f, r2 = 0.0f;
    for (int j = 0; j <= k; j++) {
        tseed = tseed * 1664525u + 1013904223u;
        r0 = (float)((tseed >> 8) & 0xFFFF) / 65535.0f;
        tseed = tseed * 1664525u + 1013904223u;
        r1 = (float)((tseed >> 8) & 0xFFFF) / 65535.0f;
        tseed = tseed * 1664525u + 1013904223u;
        r2 = (float)((tseed >> 8) & 0xFFFF) / 65535.0f;
    }
    int ia = i > 0 ? i - 1 : 0;
    int ib = i + 1 < nT ? i + 1 : nT - 1;
    float tvx = s_route.p[ib].x - s_route.p[ia].x;
    float tvz = s_route.p[ib].y - s_route.p[ia].y;
    float tvl = sqrtf(tvx * tvx + tvz * tvz);
    if (tvl < 1e-5f) return false;
    tvx /= tvl; tvz /= tvl;
    float nvx = -tvz, nvz = tvx;
    int tside = (k % 2 == 0) ? -1 : 1;
    float lat = 12.0f + r0 * 4.0f;
    float px = s_route.p[i].x + nvx * lat * (float)tside;
    float pz = s_route.p[i].y + nvz * lat * (float)tside;
    float d2;
    NearestSample(px, pz, &d2);
    if (d2 < 12.0f * 12.0f) return false;
    float py = WorldSurfaceY(px, pz);
    float sA = WorldSurfaceY(px + 3.0f, pz) - WorldSurfaceY(px - 3.0f, pz);
    float sB = WorldSurfaceY(px, pz + 3.0f) - WorldSurfaceY(px, pz - 3.0f);
    float slope = sqrtf(sA * sA + sB * sB) / 6.0f;
    if (slope > 0.30f) return false;
    pos->x = px; pos->y = py; pos->z = pz;
    *w = 4.5f + r1 * 2.5f;
    *dep = 3.5f + r2 * 2.0f;
    *h = 2.6f + r0 * 1.2f;
    *r1out = r1;
    return true;
}

int WorldTownHouseCount(void)
{
    if (s_route.count < 16) return 0;
    int cnt = 0;
    for (int k = 0; k < WTOWN_HOUSE_N; k++) {
        Vector3 hp;
        float w, dep, h, r1;
        if (WTownHouse(k, &hp, &w, &dep, &h, &r1)) cnt++;
    }
    return cnt;
}

Vector3 WorldTownHousePos(int k)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    float w, dep, h, r1;
    WTownHouse(k, &out, &w, &dep, &h, &r1);
    return out;
}

static bool BuildDecorMesh(void)
{
    MeshBuilder mb;
    MB_Init(&mb);
    unsigned seed = 12345u;
    for (int gz = -19; gz <= 19; gz++) {
        for (int gx = -19; gx <= 19; gx++) {
            seed = seed * 1664525u + 1013904223u;
            float r0 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
            seed = seed * 1664525u + 1013904223u;
            float r1 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
            seed = seed * 1664525u + 1013904223u;
            float r2 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
            float x = gx * 40.0f + (r0 - 0.5f) * 28.0f;
            float z = gz * 40.0f + (r1 - 0.5f) * 28.0f;
            if (fabsf(x) > WORLD_REGION_HALF - 10.0f) continue;
            if (fabsf(z) > WORLD_REGION_HALF - 10.0f) continue;
            float d2;
            NearestSample(x, z, &d2);
            if (d2 < 15.0f * 15.0f) continue;
            float y = WorldSurfaceY(x, z);
            float sA = WorldSurfaceY(x + 3.0f, z) - WorldSurfaceY(x - 3.0f, z);
            float sB = WorldSurfaceY(x, z + 3.0f) - WorldSurfaceY(x, z - 3.0f);
            float slope = sqrtf(sA * sA + sB * sB) / 6.0f;
            if (r0 < 0.42f && y > 55.0f && y < 300.0f && slope < 0.55f) {
                float th = 2.0f + r1 * 1.5f;
                float ch = 3.5f + r2 * 2.5f;
                MB_AddBox(&mb, x, y + th * 0.5f, z, 0.18f, th * 0.5f, 0.18f,
                          (Color) { 94, 74, 52, 255 });
                MB_AddPyramid(&mb, x, y + th, z, 1.4f + r2 * 0.8f, ch,
                              (Color) { 46, 92, 54, 255 });
            } else if (r0 > 0.90f && y < 345.0f) {
                float s = 0.5f + r1 * 1.2f;
                MB_AddBox(&mb, x, y + s * 0.4f, z, s, s * 0.4f, s * 0.8f,
                          (Color) { 110, 108, 104, 255 });
            }
        }
    }
    /* C4/Mundo: composicion por vista (FEEDBACK admin C4 "Mundo vacio"):
     * 1) POI fotografico en la horquilla de maxima curvatura (arboles
     *    grandes + valla de madera en el exterior),
     * 2) densidad creciente cerca de la via (banda 15-30 m),
     * 3) silencio visual en crestas (sin props a <20 m de los maximos
     *    locales de altura, aplicado a TODAS las pasadas). */
    {
        int nR = s_route.count;
        /* crestas: maximos locales de altura en la ruta, top 8 */
        Vector2 crestP[8];
        float crestY[8];
        int nCrests = 0;
        for (int i = 6; i + 6 < nR; i++) {
            float y = RoadYAtS(s_route.s[i]);
            bool isMax = true;
            for (int k = 1; k <= 6 && isMax; k++) {
                if (RoadYAtS(s_route.s[i - k]) > y) isMax = false;
                if (RoadYAtS(s_route.s[i + k]) > y) isMax = false;
            }
            if (!isMax) continue;
            if (nCrests < 8) {
                crestP[nCrests].x = s_route.p[i].x;
                crestP[nCrests].y = s_route.p[i].y;
                crestY[nCrests] = y;
                nCrests++;
            } else {
                int m = 0;
                for (int k = 1; k < 8; k++) if (crestY[k] < crestY[m]) m = k;
                if (y > crestY[m]) {
                    crestP[m].x = s_route.p[i].x;
                    crestP[m].y = s_route.p[i].y;
                    crestY[m] = y;
                }
            }
        }
        /* comprobacion de crestas por prop candidato */
        #define WLD_PROP_ALLOWED(px, pz) (!IsNearCrest((px), (pz), crestP, nCrests, 20.0f))

        /* POI: apex de maxima curvatura */
        int apexI = -1;
        float bestTurn = 0.0f;
        for (int i = 8; i + 8 < nR; i++) {
            Vector3 a = WorldRoutePoint(i - 6);
            Vector3 b = WorldRoutePoint(i);
            Vector3 c = WorldRoutePoint(i + 6);
            float h1 = atan2f(b.x - a.x, b.z - a.z);
            float h2 = atan2f(c.x - b.x, c.z - b.z);
            float d = fabsf(h2 - h1);
            if (d > PI) d = 2.0f * PI - d;
            if (d > bestTurn) { bestTurn = d; apexI = i; }
        }
        if (apexI > 0) {
            int ia = apexI > 3 ? apexI - 3 : 0;
            int ib = apexI + 3 < nR ? apexI + 3 : nR - 1;
            float tvx = s_route.p[ib].x - s_route.p[ia].x;
            float tvz = s_route.p[ib].y - s_route.p[ia].y;
            float tvl = sqrtf(tvx * tvx + tvz * tvz);
            if (tvl > 1e-4f) {
                tvx /= tvl; tvz /= tvl;
                float nvx = -tvz, nvz = tvx;
                /* lado exterior: girando a izquierdas el exterior es -n */
                Vector3 a6 = WorldRoutePoint(apexI - 6);
                Vector3 b6 = WorldRoutePoint(apexI);
                Vector3 c6 = WorldRoutePoint(apexI + 6);
                float h1 = atan2f(b6.x - a6.x, b6.z - a6.z);
                float h2 = atan2f(c6.x - b6.x, c6.z - b6.z);
                float dlt = h2 - h1;
                if (dlt > PI) dlt -= 2.0f * PI;
                if (dlt < -PI) dlt += 2.0f * PI;
                float osd = (dlt > 0.0f) ? -1.0f : 1.0f;
                float ox = nvx * osd, oz = nvz * osd;
                /* valla de madera en el exterior a 7 m, s -15..+15 */
                int i0 = apexI - 3 > 0 ? apexI - 3 : 0;
                int i1 = apexI + 3 < nR ? apexI + 3 : nR - 1;
                (void)i0; (void)i1;
                for (int k = -5; k <= 5; k++) {
                    int ii = apexI + k;
                    if (ii < 0 || ii + 1 >= nR) continue;
                    float px = s_route.p[ii].x + ox * 7.0f;
                    float pz = s_route.p[ii].y + oz * 7.0f;
                    if (!WLD_PROP_ALLOWED(px, pz)) continue;
                    float py = WorldSurfaceY(px, pz);
                    MB_AddBox(&mb, px, py + 0.55f, pz, 0.09f, 0.55f, 0.09f,
                              (Color) { 122, 92, 60, 255 });
                    if (k < 5 && ii + 2 < nR) {
                        int ij = ii + 1;
                        float qx = s_route.p[ij].x + ox * 7.0f;
                        float qz = s_route.p[ij].y + oz * 7.0f;
                        float qy = WorldSurfaceY(qx, qz);
                        float mx = (px + qx) * 0.5f, mz = (pz + qz) * 0.5f;
                        float my = (py + qy) * 0.5f + 0.92f;
                        float dx2 = qx - px, dz2 = qz - pz;
                        float dl = sqrtf(dx2 * dx2 + dz2 * dz2);
                        if (dl > 0.5f) {
                            float ux = dx2 / dl, uz = dz2 / dl;
                            float hxu = ux * dl * 0.5f, hzu = uz * dl * 0.5f;
                            float hpar = fabsf(ux) * dl * 0.5f + 0.03f;
                            float hperp = fabsf(uz) * dl * 0.5f + 0.03f;
                            (void)hxu; (void)hzu;
                            MB_AddBox(&mb, mx, my, mz, hpar, 0.035f, hperp,
                                      (Color) { 134, 102, 66, 255 });
                            MB_AddBox(&mb, mx, my - 0.45f, mz, hpar, 0.035f, hperp,
                                      (Color) { 128, 97, 63, 255 });
                        }
                    }
                }
                /* 3 arboles grandes en el exterior a 13-18 m */
                float bigOff[3] = { -8.0f, 0.0f, 9.0f };
                float bigLat[3] = { 14.0f, 17.5f, 13.5f };
                for (int t = 0; t < 3; t++) {
                    int ii = apexI + (int)(bigOff[t] / 4.5f);
                    if (ii < 0 || ii >= nR) continue;
                    float px = s_route.p[ii].x + ox * bigLat[t];
                    float pz = s_route.p[ii].y + oz * bigLat[t];
                    if (!WLD_PROP_ALLOWED(px, pz)) continue;
                    float py = WorldSurfaceY(px, pz);
                    float th = 3.2f + (float)(t % 2) * 0.8f;
                    MB_AddBox(&mb, px, py + th * 0.5f, pz, 0.28f, th * 0.5f, 0.28f,
                              (Color) { 88, 68, 48, 255 });
                    MB_AddPyramid(&mb, px, py + th, pz, 2.2f + (float)t * 0.25f, 4.6f + (float)t * 0.5f,
                                  (Color) { 40, 84, 48, 255 });
                }
            }
        }

        /* banda densa 15-30 m a ambos lados de la via */
        unsigned bseed = 777u;
        for (int i = 0; i + 1 < nR; i += 2) {
            int ia = i > 0 ? i - 1 : 0;
            int ib = i < nR - 1 ? i + 1 : nR - 1;
            float tvx = s_route.p[ib].x - s_route.p[ia].x;
            float tvz = s_route.p[ib].y - s_route.p[ia].y;
            float tvl = sqrtf(tvx * tvx + tvz * tvz);
            if (tvl < 1e-4f) continue;
            tvx /= tvl; tvz /= tvl;
            float nvx = -tvz, nvz = tvx;
            for (int side = -1; side <= 1; side += 2) {
                bseed = bseed * 1664525u + 1013904223u;
                float r0 = (float)((bseed >> 8) & 0xFFFF) / 65535.0f;
                bseed = bseed * 1664525u + 1013904223u;
                float r1 = (float)((bseed >> 8) & 0xFFFF) / 65535.0f;
                bseed = bseed * 1664525u + 1013904223u;
                float r2 = (float)((bseed >> 8) & 0xFFFF) / 65535.0f;
                if (r0 > 0.38f) continue;
                float lat = 15.0f + r1 * 15.0f;
                float px = s_route.p[i].x + nvx * lat * side + tvx * (r2 - 0.5f) * 6.0f;
                float pz = s_route.p[i].y + nvz * lat * side + tvz * (r2 - 0.5f) * 6.0f;
                if (!WLD_PROP_ALLOWED(px, pz)) continue;
                float py = WorldSurfaceY(px, pz);
                if (py < 55.0f || py > 345.0f) continue;
                float sA = WorldSurfaceY(px + 3.0f, pz) - WorldSurfaceY(px - 3.0f, pz);
                float sB = WorldSurfaceY(px, pz + 3.0f) - WorldSurfaceY(px, pz - 3.0f);
                float slope = sqrtf(sA * sA + sB * sB) / 6.0f;
                if (slope > 0.6f) continue;
                float th = 2.0f + r1 * 1.8f;
                MB_AddBox(&mb, px, py + th * 0.5f, pz, 0.2f, th * 0.5f, 0.2f,
                          (Color) { 94, 74, 52, 255 });
                MB_AddPyramid(&mb, px, py + th, pz, 1.5f + r2 * 0.9f, 3.8f + r2 * 2.4f,
                              (Color) { 46, 92, 54, 255 });
            }
        }
    }
    /* C4/Mundo fase 2: pueblo del pie (patron FurnitureBuild de
     * japon.c:3504: nucleo urbano en el valle, piezas a lo largo de la
     * ruta dentro del nucleo). Casas con tejado a dos aguas horneadas
     * en vertex color; el valle es el segmento de menor altitud. */
    int pieces = 0;
    for (int k = 0; k < WTOWN_HOUSE_N; k++) {
        Vector3 hp;
        float w, dep, h, r1;
        if (!WTownHouse(k, &hp, &w, &dep, &h, &r1)) continue;
        unsigned tseed = 4242u;
        for (int j = 0; j <= k; j++) {
            tseed = tseed * 1664525u + 1013904223u;
            tseed = tseed * 1664525u + 1013904223u;
            tseed = tseed * 1664525u + 1013904223u;
        }
        Color walls[4] = {
            { 222, 214, 198, 255 }, { 208, 196, 178, 255 },
            { 196, 186, 168, 255 }, { 226, 206, 178, 255 }
        };
        MB_AddBox(&mb, hp.x, hp.y + h * 0.5f, hp.z, w * 0.5f, h * 0.5f,
                  dep * 0.5f, walls[(int)((tseed >> 5) & 3)]);
        float rw = (w > dep ? w : dep) * 0.575f;
        Color roof = ((tseed >> 9) & 1) ? (Color) { 150, 72, 58, 255 }
                                        : (Color) { 74, 70, 76, 255 };
        MB_AddPyramid(&mb, hp.x, hp.y + h, hp.z, rw, 1.6f + r1 * 1.2f, roof);
        pieces++;
    }
    if (pieces > 0)
        printf("world: pueblo del pie %d casas\n", pieces);
    /* M11: detalle menor urbano del pueblo (patron FurnitureBuild de
     * japon.c:3554: pieza cada ~8 indices de arco, 45% basura / 35%
     * aviso / 20% marquesina por hash, lat 5.9-7.2 m en la acera;
     * dims de japon.c:5908-5992 interpretados como dimensiones
     * completas apoyadas en el suelo) */
    {
        int ti2 = -1;
        float ty2 = 1e9f;
        for (int i = 4; i + 4 < s_route.count; i++) {
            float y = RoadYAtS(s_route.s[i]);
            if (y < ty2) { ty2 = y; ti2 = i; }
        }
        int extras = 0;
        Color pole = { 92, 96, 104, 255 };
        for (int k = 0; k < 8; k++) {
            int i = ti2 + 4 + k * 8;
            if (i + 2 >= s_route.count) break;
            int ia2 = i - 1, ib2 = i + 1;
            float tx2 = s_route.p[ib2].x - s_route.p[ia2].x;
            float tz2 = s_route.p[ib2].y - s_route.p[ia2].y;
            float ln2 = sqrtf(tx2 * tx2 + tz2 * tz2);
            if (ln2 < 1e-5f) continue;
            tx2 /= ln2; tz2 /= ln2;
            float nx2 = -tz2, nz2 = tx2;
            unsigned hsh = (unsigned)(s_route.s[i] * 7.91f);
            float lat2 = 5.9f + (float)((hsh >> 6) & 0xF) / 15.0f * 1.3f;
            float side2 = ((hsh >> 10) & 1) ? -1.0f : 1.0f;
            float px2 = s_route.p[i].x + nx2 * lat2 * side2;
            float pz2 = s_route.p[i].y + nz2 * lat2 * side2;
            float py2 = WorldSurfaceY(px2, pz2);
            unsigned hk = (hsh >> 18) & 0xFF;
            if (hk < 115) {
                /* basura: cubo metalico + tapa + 1-2 bolsas */
                MB_AddBox(&mb, px2, py2 + 0.45f, pz2, 0.26f, 0.45f, 0.26f,
                          (Color) { 74, 80, 88, 255 });
                MB_AddBox(&mb, px2, py2 + 0.94f, pz2, 0.29f, 0.04f, 0.29f,
                          (Color) { 62, 68, 76, 255 });
                Color bag = ((hsh >> 2) & 1) ? (Color) { 58, 62, 54, 255 }
                                             : (Color) { 70, 64, 56, 255 };
                MB_AddBox(&mb, px2 + 0.55f, py2 + 0.22f, pz2 + 0.18f,
                          0.22f, 0.22f, 0.22f, bag);
                if ((hsh >> 2) & 2)
                    MB_AddBox(&mb, px2 - 0.48f, py2 + 0.18f, pz2 - 0.30f,
                              0.18f, 0.18f, 0.18f,
                              (Color) { 64, 58, 62, 255 });
            } else if (hk < 204) {
                /* aviso: poste + panel pintado con marco */
                MB_AddBox(&mb, px2, py2 + 0.90f, pz2, 0.05f, 0.90f, 0.05f,
                          pole);
                Color panel = ((hsh >> 4) & 1)
                                  ? (Color) { 232, 228, 214, 255 }
                                  : (Color) { 208, 224, 232, 255 };
                Color marco = ((hsh >> 5) & 1)
                                  ? (Color) { 150, 52, 44, 255 }
                                  : (Color) { 44, 74, 118, 255 };
                MB_AddBox(&mb, px2, py2 + 1.55f, pz2, 0.41f, 0.31f, 0.03f,
                          marco);
                MB_AddBox(&mb, px2, py2 + 1.55f, pz2 + 0.045f, 0.35f, 0.25f,
                          0.01f, panel);
            } else {
                /* marquesina de bus: postes + techo + banco + panel */
                MB_AddBox(&mb, px2 - 1.55f, py2 + 1.10f, pz2, 0.09f, 1.10f,
                          0.09f, pole);
                MB_AddBox(&mb, px2 + 1.55f, py2 + 1.10f, pz2, 0.09f, 1.10f,
                          0.09f, pole);
                MB_AddBox(&mb, px2, py2 + 2.30f, pz2, 1.85f, 0.04f, 0.725f,
                          (Color) { 96, 104, 116, 255 });
                MB_AddBox(&mb, px2, py2 + 0.28f, pz2 + 0.40f, 1.55f, 0.07f,
                          0.21f, (Color) { 118, 96, 78, 255 });
                MB_AddBox(&mb, px2 + 1.40f, py2 + 1.45f, pz2 + 0.62f,
                          0.275f, 0.375f, 0.025f,
                          (Color) { 40, 44, 52, 255 });
            }
            extras++;
        }
        if (extras > 0)
            printf("world: detalle urbano del pueblo %d piezas\n", extras);
    }
    bool ok = MB_Build(&mb, &s_decor);
    if (ok) s_decorLoaded = true;
    return ok;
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

        float y0 = y + BankYAt(s_route.s[i], -WORLD_ROAD_HALF);
        float y1 = y + BankYAt(s_route.s[i], WORLD_ROAD_HALF);
        mesh.vertices[i * 6 + 0] = vx0;
        mesh.vertices[i * 6 + 1] = y0;
        mesh.vertices[i * 6 + 2] = vz0;
        mesh.vertices[i * 6 + 3] = vx1;
        mesh.vertices[i * 6 + 4] = y1;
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


/* ---- #23: trafico NPC en el Mundo (patron M7 de japon.c: dos sentidos,
 * velocidad por curvatura local, hueco con el de delante, reciclado cerca
 * del oyente, coches sobrantes aparcados en el borde) ---- */
#define WORLD_TRAFFIC_N 10
#define WORLD_TRAFFIC_VARIANTS 4
#define WORLD_TRAFFIC_RECYCLE 600.0f
#define WORLD_TRAFFIC_R 1.25f

typedef struct {
    float s;
    int   rev;
    float lane;
    float base;
    float spd;
    int   variant;
    Vector3 pos;
    float yaw;
    bool  parked;
} WorldTrafficCar;

static WorldTrafficCar s_wtraffic[WORLD_TRAFFIC_N];
static Model s_wtrafficModel[WORLD_TRAFFIC_VARIANTS];
static bool s_wtrafficMesh = false;
static bool s_wtrafficOn = false;
static bool s_wtrafficEnabled = true;
static float s_wtrafficDensity = -1.0f;

static void WTrafficAddBox(float *v, float *n, float *c, unsigned short *idx,
                           int *nv, int *ni,
                           float cx, float cy, float cz,
                           float sx, float sy, float sz,
                           float r, float g, float b)
{
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    static const float FACES[6][3] = {
        { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 },
        { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 }
    };
    static const float CORNERS[6][4][3] = {
        { { -1, -1, -1 }, { -1, -1, 1 }, { -1, 1, 1 }, { -1, 1, -1 } },
        { { 1, -1, 1 }, { 1, -1, -1 }, { 1, 1, -1 }, { 1, 1, 1 } },
        { { -1, -1, 1 }, { 1, -1, 1 }, { 1, -1, -1 }, { -1, -1, -1 } },
        { { -1, 1, -1 }, { 1, 1, -1 }, { 1, 1, 1 }, { -1, 1, 1 } },
        { { 1, -1, -1 }, { -1, -1, -1 }, { -1, 1, -1 }, { 1, 1, -1 } },
        { { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 } }
    };
    int base = *nv;
    for (int f = 0; f < 6; f++) {
        for (int k = 0; k < 4; k++) {
            int vi = *nv;
            v[vi * 3 + 0] = cx + CORNERS[f][k][0] * hx;
            v[vi * 3 + 1] = cy + CORNERS[f][k][1] * hy;
            v[vi * 3 + 2] = cz + CORNERS[f][k][2] * hz;
            n[vi * 3 + 0] = FACES[f][0];
            n[vi * 3 + 1] = FACES[f][1];
            n[vi * 3 + 2] = FACES[f][2];
            c[vi * 3 + 0] = r;
            c[vi * 3 + 1] = g;
            c[vi * 3 + 2] = b;
            (*nv)++;
        }
        idx[*ni] = (unsigned short)(base + f * 4 + 0);
        idx[*ni + 1] = (unsigned short)(base + f * 4 + 1);
        idx[*ni + 2] = (unsigned short)(base + f * 4 + 2);
        idx[*ni + 3] = (unsigned short)(base + f * 4 + 0);
        idx[*ni + 4] = (unsigned short)(base + f * 4 + 2);
        idx[*ni + 5] = (unsigned short)(base + f * 4 + 3);
        *ni += 6;
    }
}

static void WTrafficBuildMeshes(void)
{
    if (s_wtrafficMesh) return;
    static const unsigned char BODY[WORLD_TRAFFIC_VARIANTS][3] = {
        { 226, 226, 220 }, { 174, 178, 186 }, { 164, 42, 38 }, { 42, 70, 144 }
    };
    for (int v = 0; v < WORLD_TRAFFIC_VARIANTS; v++) {
        const int MAXV = 6 * 24;
        const int MAXI = 6 * 36;
        float *vt = (float *)malloc(sizeof(float) * 3 * MAXV);
        float *nt = (float *)malloc(sizeof(float) * 3 * MAXV);
        float *ct = (float *)malloc(sizeof(float) * 3 * MAXV);
        unsigned short *it = (unsigned short *)malloc(sizeof(unsigned short) * MAXI);
        int nv = 0, ni = 0;
        float r = (float)BODY[v][0] / 255.0f;
        float g = (float)BODY[v][1] / 255.0f;
        float b = (float)BODY[v][2] / 255.0f;
        WTrafficAddBox(vt, nt, ct, it, &nv, &ni,
                       0.0f, 0.42f, 0.0f, 1.66f, 0.52f, 3.94f, r, g, b);
        WTrafficAddBox(vt, nt, ct, it, &nv, &ni,
                       0.0f, 0.94f, 0.25f, 1.50f, 0.46f, 1.90f,
                       0.14f, 0.16f, 0.20f);
        WTrafficAddBox(vt, nt, ct, it, &nv, &ni,
                       -0.72f, 0.20f, -1.25f, 0.22f, 0.40f, 0.62f,
                       0.10f, 0.10f, 0.11f);
        WTrafficAddBox(vt, nt, ct, it, &nv, &ni,
                       0.72f, 0.20f, -1.25f, 0.22f, 0.40f, 0.62f,
                       0.10f, 0.10f, 0.11f);
        WTrafficAddBox(vt, nt, ct, it, &nv, &ni,
                       -0.72f, 0.20f, 1.25f, 0.22f, 0.40f, 0.62f,
                       0.10f, 0.10f, 0.11f);
        WTrafficAddBox(vt, nt, ct, it, &nv, &ni,
                       0.72f, 0.20f, 1.25f, 0.22f, 0.40f, 0.62f,
                       0.10f, 0.10f, 0.11f);
        Mesh m = { 0 };
        m.vertexCount = nv;
        m.triangleCount = ni / 3;
        m.vertices = vt;
        m.normals = nt;
        m.colors = (unsigned char *)malloc((size_t)nv * 4);
        Color amb = { 255, 255, 255, 255 };
        JaponSkyPalette(JaponGetTimeOfDay(), NULL, &amb, NULL);
        for (int i = 0; i < nv; i++) {
            m.colors[i * 4 + 0] =
                (unsigned char)(ct[i * 3 + 0] * 255.0f * amb.r / 255.0f + 0.5f);
            m.colors[i * 4 + 1] =
                (unsigned char)(ct[i * 3 + 1] * 255.0f * amb.g / 255.0f + 0.5f);
            m.colors[i * 4 + 2] =
                (unsigned char)(ct[i * 3 + 2] * 255.0f * amb.b / 255.0f + 0.5f);
            m.colors[i * 4 + 3] = 255;
        }
        m.indices = it;
        UploadMesh(&m, false);
        s_wtrafficModel[v] = LoadModelFromMesh(m);
        free(ct);
    }
    s_wtrafficMesh = true;
}

/* rehornedo de los coches NPC al cambiar el ambiente (unidad extra del
 * presupuesto WRebakeEnv); las posiciones/marcha NO se tocan */
static void WTrafficRebuild(void)
{
    if (s_wtrafficMesh) {
        for (int v = 0; v < WORLD_TRAFFIC_VARIANTS; v++)
            UnloadModel(s_wtrafficModel[v]);
        s_wtrafficMesh = false;
    }
    WTrafficBuildMeshes();
}

/* posicion y rumbo en la via a arco s (convencion coche: right = (-dz, dx)) */
static void WTrafficSample(float s, int rev, float lane, Vector3 *pos, float *yaw)
{
    int n = s_route.count;
    float L = s_route.length;
    if (n < 2 || L < 100.0f) return;
    while (s < 0.0f) s += L;
    while (s >= L) s -= L;
    int lo = 0, hi = n - 1;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        if (s_route.s[mid] <= s) lo = mid;
        else hi = mid;
    }
    float ds = s_route.s[hi] - s_route.s[lo];
    float t = (ds > 1e-6f) ? (s - s_route.s[lo]) / ds : 0.0f;
    float x = s_route.p[lo].x * (1.0f - t) + s_route.p[hi].x * t;
    float z = s_route.p[lo].y * (1.0f - t) + s_route.p[hi].y * t;
    float dx = s_route.p[hi].x - s_route.p[lo].x;
    float dz = s_route.p[hi].y - s_route.p[lo].y;
    float l = sqrtf(dx * dx + dz * dz);
    if (l < 1e-5f) l = 1.0f;
    if (rev) { dx = -dx; dz = -dz; }
    pos->x = x + (-dz / l) * lane;
    pos->z = z + (dx / l) * lane;
    pos->y = RoadYAtS(s) + 0.05f;
    if (yaw) *yaw = atan2f(-dx, -dz);
}

static float WTrafficDensityByHour(float h)
{
    if (h >= 18.0f && h < 20.0f) return 0.8f;
    if (h >= 20.0f && h < 22.0f) return 0.55f;
    if (h >= 5.0f && h < 7.0f) return 0.6f;
    return 0.35f;
}

static int WTrafficActiveN(void)
{
    if (!s_wtrafficEnabled) return 0;
    float d;
    if (s_wtrafficDensity >= 0.0f) {
        d = s_wtrafficDensity;
        if (d > 1.0f) d = 1.0f;
    } else {
        d = WTrafficDensityByHour(JaponGetTimeOfDay());
    }
    int n = (int)(WORLD_TRAFFIC_N * d + 0.5f);
    if (s_wtrafficDensity < 0.0f && n < 3) n = 3;
    if (n > WORLD_TRAFFIC_N) n = WORLD_TRAFFIC_N;
    return n;
}

static void WTrafficInit(void)
{
    s_wtrafficOn = false;
    if (s_route.count < 8 || s_route.length < 500.0f) return;
    for (int i = 0; i < WORLD_TRAFFIC_N; i++) {
        WorldTrafficCar *tc = &s_wtraffic[i];
        tc->s = (float)i / (float)WORLD_TRAFFIC_N * s_route.length + 137.0f;
        while (tc->s >= s_route.length) tc->s -= s_route.length;
        tc->rev = i & 1;
        tc->lane = 1.9f;
        tc->base = (tc->rev ? 8.5f : 11.0f) + 2.5f * (float)((i * 37) % 10) / 9.0f;
        tc->spd = tc->base;
        tc->variant = i % WORLD_TRAFFIC_VARIANTS;
        tc->yaw = 0.0f;
        tc->parked = false;
        WTrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
    }
    WTrafficBuildMeshes();
    s_wtrafficOn = true;
}

void WorldTrafficTick(float dt)
{
    if (!s_wtrafficOn || !s_wtrafficEnabled || s_route.count < 2 || dt <= 0.0f)
        return;
    if (dt > 0.1f) dt = 0.1f;
    float d = 0.0f;
    float uL = WorldProgressAt(s_listener.x, s_listener.z, &d);
    float ls = (d < 80.0f) ? uL * s_route.length : -1.0f;
    int actN = WTrafficActiveN();
    for (int i = 0; i < WORLD_TRAFFIC_N; i++) {
        WorldTrafficCar *tc = &s_wtraffic[i];
        if (i >= actN) {
            if (!tc->parked) {
                tc->parked = true;
                tc->spd = 0.0f;
                tc->lane = 3.1f;
                WTrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
            }
            continue;
        }
        if (tc->parked) {
            tc->parked = false;
            tc->lane = 1.9f;
            tc->spd = tc->base;
            WTrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
        }
        if (ls >= 0.0f) {
            float delta = tc->s - ls;
            float half = s_route.length * 0.5f;
            if (delta > half) delta -= s_route.length;
            if (delta < -half) delta += s_route.length;
            if (fabsf(delta) > WORLD_TRAFFIC_RECYCLE) {
                float sign = (delta > 0.0f) ? 1.0f : -1.0f;
                tc->s = ls + sign * (350.0f + 250.0f *
                        (float)((i * 53 + (int)(GetTime() * 7.0)) % 10) / 9.0f);
                while (tc->s < 0.0f) tc->s += s_route.length;
                while (tc->s >= s_route.length) tc->s -= s_route.length;
                tc->spd = tc->base;
                WTrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
            }
        }
        float sA = tc->s - 14.0f;
        float sB = tc->s + 14.0f;
        Vector3 pa, pb, pc;
        WTrafficSample(sA, tc->rev, tc->lane, &pa, NULL);
        WTrafficSample(sB, tc->rev, tc->lane, &pb, NULL);
        WTrafficSample(tc->s, tc->rev, tc->lane, &pc, NULL);
        float v1x = pc.x - pa.x, v1z = pc.z - pa.z;
        float v2x = pb.x - pc.x, v2z = pb.z - pc.z;
        float l1 = sqrtf(v1x * v1x + v1z * v1z);
        float l2 = sqrtf(v2x * v2x + v2z * v2z);
        float target = tc->base;
        if (l1 > 1e-4f && l2 > 1e-4f) {
            float dot = (v1x / l1) * (v2x / l2) + (v1z / l1) * (v2z / l2);
            if (dot < -1.0f) dot = -1.0f;
            if (dot > 1.0f) dot = 1.0f;
            float ang = acosf(dot);
            float k = (ang / 0.55f < 1.0f) ? ang / 0.55f : 1.0f;
            target = tc->base * (1.0f - 0.6f * k);
        }
        /* M7xM12: con lluvia el trafico modera la marcha (patron japon.c) */
        target *= 1.0f - 0.22f * JaponRainLevel();
        for (int k = 0; k < WORLD_TRAFFIC_N; k++) {
            if (k == i || s_wtraffic[k].rev != tc->rev || s_wtraffic[k].parked)
                continue;
            float gap = s_wtraffic[k].s - tc->s;
            if (tc->rev) gap = -gap;
            if (gap <= 0.0f) gap += s_route.length;
            if (gap < 5.5f) target = 0.0f;
            else if (gap < 14.0f && target > s_wtraffic[k].spd * 0.9f)
                target = s_wtraffic[k].spd * 0.9f;
        }
        if (tc->spd < target) {
            tc->spd += 4.5f * dt;
            if (tc->spd > target) tc->spd = target;
        } else {
            tc->spd -= 9.0f * dt;
            if (tc->spd < target) tc->spd = target;
        }
        if (tc->spd < 0.0f) tc->spd = 0.0f;
        tc->s += (tc->rev ? -1.0f : 1.0f) * tc->spd * dt;
        while (tc->s < 0.0f) tc->s += s_route.length;
        while (tc->s >= s_route.length) tc->s -= s_route.length;
        WTrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
    }
}

/* M5/M12 en el Mundo: luz ambiental por hora+lluvia (patron JaponSkyPalette
 * de japon.c) aplicada como tinte del material en el draw (colDiffuse x
 * vertexColor), sin rehornear mallas */
static Color WWorldAmbient(void)
{
    Color amb = { 255, 255, 255, 255 };
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, &amb, NULL);
    return amb;
}

/* --- M5/M12/C5: rehornedo de ambiente por presupuesto (patron japon.c:
 * s_envVersion + franja de 15 min + lluvia + movimiento >256 m del oyente;
 * presupuesto de unidades por frame para no enganchar) --- */
#define WORLD_ENV_ROAD_N 8
#define WORLD_ENV_UNITS (WORLD_CHUNK_N * WORLD_CHUNK_N + WORLD_ENV_ROAD_N + 1)
static unsigned int s_envVersion = 1u;
static unsigned int s_unitEnvVer[WORLD_ENV_UNITS];
static float s_envBakeX, s_envBakeZ;
static int s_lastEnvKey = -1;

static void WEnvBump(void)
{
    int bucket = (int)(JaponGetTimeOfDay() * 4.0f);
    int rq = (int)(JaponRainLevel() * 8.0f + 0.5f);
    int key = bucket * 16 + rq;
    if (s_lastEnvKey != key) {
        s_lastEnvKey = key;
        s_envVersion++;
        s_envBakeX = s_listener.x;
        s_envBakeZ = s_listener.z;
        return;
    }
    float dx = s_listener.x - s_envBakeX, dz = s_listener.z - s_envBakeZ;
    if (dx * dx + dz * dz > 256.0f * 256.0f) {
        s_envVersion++;
        s_envBakeX = s_listener.x;
        s_envBakeZ = s_listener.z;
    }
}

static bool WRebakeUnit(int unit)
{
    if (unit < WORLD_CHUNK_N * WORLD_CHUNK_N) {
        int slot = unit;
        int ci = slot % WORLD_CHUNK_N, cj = slot / WORLD_CHUNK_N;
        if (s_chunkLoaded[slot]) {
            UnloadModel(s_chunks[slot]);
            s_chunkLoaded[slot] = false;
        }
        return BuildTerrainChunk(ci, cj);
    }
    int road = unit - WORLD_CHUNK_N * WORLD_CHUNK_N;
    switch (road) {
        case 0:
            if (s_asphaltLoaded) { UnloadModel(s_asphalt); s_asphaltLoaded = false; }
            return BuildAsphaltMesh();
        case 1:
            if (s_linesLoaded) { UnloadModel(s_lines); s_linesLoaded = false; }
            return BuildLinesMesh();
        case 2:
            if (s_postsLoaded) { UnloadModel(s_posts); s_postsLoaded = false; }
            return BuildPostsMesh();
        case 3:
            if (s_railsLoaded) { UnloadModel(s_rails); s_railsLoaded = false; }
            return BuildRailsMesh();
        case 4:
            if (s_chevLoaded) { UnloadModel(s_chev); s_chevLoaded = false; }
            return BuildChevronsMesh();
        case 5:
            if (s_earthLoaded) { UnloadModel(s_earth); s_earthLoaded = false; }
            return BuildEarthworksMesh();
        case 6:
            if (s_hairLoaded) { UnloadModel(s_hair); s_hairLoaded = false; }
            return BuildHairpinMesh();
        case 7:
            if (s_decorLoaded) { UnloadModel(s_decor); s_decorLoaded = false; }
            return BuildDecorMesh();
        default:
            WTrafficRebuild();
            return true;
    }
}

static void WRebakeEnv(int budget)
{
    WEnvBump();
    for (int u = 0; u < WORLD_ENV_UNITS && budget > 0; u++) {
        if (s_unitEnvVer[u] == s_envVersion) continue;
        WRebakeUnit(u);
        s_unitEnvVer[u] = s_envVersion;
        budget--;
    }
}

static void WTrafficDraw(void)
{
    if (!s_wtrafficOn) return;
    Color amb = WWorldAmbient();
    /* M10: faros y pilotos traseros de noche/lluvia (patron LampGlowDraw de
     * japon.c: nightF + umbral; forward local = -z en la convencion del coche) */
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    float onF = nightF;
    if (JaponRainLevel() > 0.55f && onF < 0.55f) onF = 0.55f;
    bool luces = onF > 0.35f;
    int actN = WTrafficActiveN();
    float cullD2 = (WORLD_FOG_DIST + 100.0f) * (WORLD_FOG_DIST + 100.0f);
    for (int i = 0; i < WORLD_TRAFFIC_N; i++) {
        float dx = s_wtraffic[i].pos.x - s_listener.x;
        float dz = s_wtraffic[i].pos.z - s_listener.z;
        if (dx * dx + dz * dz > cullD2) continue;
        rlPushMatrix();
        rlTranslatef(s_wtraffic[i].pos.x, s_wtraffic[i].pos.y, s_wtraffic[i].pos.z);
        rlRotatef(s_wtraffic[i].yaw * 57.2957795f, 0.0f, 1.0f, 0.0f);
        DrawModel(s_wtrafficModel[s_wtraffic[i].variant], (Vector3) { 0, 0, 0 }, 1.0f, amb);
        if (luces && i < actN) {
            Color faro = { 255, 244, 200, 255 };
            Color piloto = { 255, 46, 32, 255 };
            DrawCube((Vector3) { -0.55f, 0.52f, -1.92f }, 0.30f, 0.16f, 0.12f, faro);
            DrawCube((Vector3) { 0.55f, 0.52f, -1.92f }, 0.30f, 0.16f, 0.12f, faro);
            DrawCube((Vector3) { -0.58f, 0.55f, 1.97f }, 0.26f, 0.14f, 0.10f, piloto);
            DrawCube((Vector3) { 0.58f, 0.55f, 1.97f }, 0.26f, 0.14f, 0.10f, piloto);
        }
        rlPopMatrix();
    }
}

void WorldTrafficSetEnabled(bool on)
{
    s_wtrafficEnabled = on;
}

bool WorldTrafficEnabled(void)
{
    return s_wtrafficEnabled;
}

void WorldTrafficSetDensity(float d)
{
    s_wtrafficDensity = d;
}

float WorldTrafficDensity(void)
{
    return s_wtrafficDensity;
}

int WorldTrafficCount(void)
{
    return s_wtrafficOn ? WORLD_TRAFFIC_N : 0;
}

int WorldTrafficActiveCount(void)
{
    return (s_wtrafficOn && s_wtrafficEnabled) ? WTrafficActiveN() : 0;
}

Vector3 WorldTrafficPos(int i)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (!s_wtrafficOn || i < 0 || i >= WORLD_TRAFFIC_N) return out;
    return s_wtraffic[i].pos;
}

/* colision jugador-trafico (patron TrafficCollide de japon.c: circulo vs
 * circulo contra los activos; aparcados fuera de via, sin colision) */
static int WTrafficCollide(float x, float z, float radius, Vector2 *normal,
                           float *pen)
{
    if (!s_wtrafficOn || !s_wtrafficEnabled) return 0;
    int actN = WTrafficActiveN();
    for (int i = 0; i < actN; i++) {
        float dx = x - s_wtraffic[i].pos.x;
        float dz = z - s_wtraffic[i].pos.z;
        float d2 = dx * dx + dz * dz;
        float rr = radius + WORLD_TRAFFIC_R;
        if (d2 < rr * rr && d2 > 1e-8f) {
            float d = sqrtf(d2);
            normal->x = dx / d;
            normal->y = dz / d;
            *pen = rr - d;
            return 1;
        }
        if (d2 <= 1e-8f) {
            normal->x = 0.0f;
            normal->y = 1.0f;
            *pen = rr;
            return 1;
        }
    }
    return 0;
}

bool WorldBuild(void)
{
    RouteBuild();
    if (s_route.count < 2) return false;

    float x0 = s_route.p[0].x, z0 = s_route.p[0].y;
    int b = s_route.count > 4 ? 4 : s_route.count - 1;
    float tx = s_route.p[b].x - x0, tz = s_route.p[b].y - z0;
    /* convencion del coche (CarForward = -sin/-cos): igual que JaponStartYaw,
       sin esto la salida mira 180 deg al reves que la marcha */
    s_startYaw = atan2f(-tx, -tz);
    s_start = (Vector3) { x0, WorldHeightAt(x0, z0) + 0.5f, z0 };
    s_progressHint = 0.0f;
    /* el oyente ANTES de hornear: la niebla es relativa al oyente */
    s_listener = s_start;
    s_envBakeX = s_start.x;
    s_envBakeZ = s_start.z;

    if (!s_terrainTexLoaded) {
        s_terrainTex = MakeTerrainTexture();
        s_terrainTexLoaded = true;
    }
    if (!s_roadTexLoaded) {
        s_roadTex = MakeRoadTexture();
        s_roadTexLoaded = true;
    }
    for (int cj = 0; cj < WORLD_CHUNK_N; cj++) {
        for (int ci = 0; ci < WORLD_CHUNK_N; ci++) {
            BuildTerrainChunk(ci, cj);
        }
    }
    BuildAsphaltMesh();
    BuildPostsMesh();
    BuildRailsMesh();
    BuildLinesMesh();
    BuildChevronsMesh();
    BuildEarthworksMesh();
    BuildHairpinMesh();
    BuildDecorMesh();

    WEnvBump();
    for (int u = 0; u < WORLD_ENV_UNITS; u++) s_unitEnvVer[u] = s_envVersion;
    WTrafficInit();
    return true;
}

static void WRainTick(float dt);
static void WRainDraw(void);
static void WStudsDraw(void);
static void WLampGlowDraw(void);
static void WTownGlowDraw(void);

void WorldSetListener(Vector3 pos)
{
    s_listener = pos;
    WorldTrafficTick(GetFrameTime());
    WRainTick(GetFrameTime());
}

/* ---- M12: lluvia ligera en el Mundo (patron RainTick/RainDraw de japon.c:
 * particulas alrededor del oyente, reciclado bajo el suelo) ---- */
#define WORLD_RAIN_N 560
typedef struct {
    float x, y, z, spd;
} WRainDrop;
static WRainDrop s_wrain[WORLD_RAIN_N];
static bool s_wrainSeeded = false;

static void WRainTick(float dt)
{
    if (JaponRainLevel() <= 0.01f || s_route.count < 2) return;
    if (!s_wrainSeeded) {
        for (int i = 0; i < WORLD_RAIN_N; i++) {
            float a = (float)(i * 47) * 0.61f;
            float r = 5.0f + (float)(i % 26);
            s_wrain[i].x = s_listener.x + cosf(a) * r;
            s_wrain[i].z = s_listener.z + sinf(a) * r;
            s_wrain[i].y = WorldHeightAt(s_wrain[i].x, s_wrain[i].z) + 3.0f +
                           (float)(i % 21);
            s_wrain[i].spd = 9.0f + (float)(i % 5);
        }
        s_wrainSeeded = true;
    }
    for (int i = 0; i < WORLD_RAIN_N; i++) {
        WRainDrop *d = &s_wrain[i];
        d->y -= d->spd * dt;
        d->x += 2.2f * dt;
        float g = WorldHeightAt(d->x, d->z);
        if (d->y < g) {
            float a = (float)((i * 131 + (int)(d->x)) & 0x7F) / 127.0f *
                      6.2831853f;
            float r = 5.0f + (float)((i * 29 + (int)(d->z)) & 0x17);
            d->x = s_listener.x + cosf(a) * r;
            d->z = s_listener.z + sinf(a) * r;
            d->y = g + 16.0f + 8.0f * (float)((i * 17) & 0xF) / 15.0f;
        }
    }
}

static void WRainDraw(void)
{
    float rl = JaponRainLevel();
    if (rl <= 0.01f || !s_wrainSeeded) return;
    unsigned char al = (unsigned char)(rl * 110.0f);
    Color rain = { 188, 205, 230, al };
    for (int i = 0; i < WORLD_RAIN_N; i++) {
        WRainDrop *d = &s_wrain[i];
        float dx = d->x - s_listener.x;
        float dz = d->z - s_listener.z;
        if (dx * dx + dz * dz > 34.0f * 34.0f) continue;
        DrawCube((Vector3) { d->x, d->y, d->z }, 0.045f, 1.3f, 0.045f, rain);
    }
}

/* M10: brillo nocturno de las farolas del Mundo (patron LampGlowDraw de
 * japon.c: bulbo horneado apagado por el ambiente; de noche/lluvia se
 * superpone un cubo calido y un charco de luz en la via). Mismas
 * posiciones deterministicas que el horneado en BuildPostsMesh. */
static void WLampGlowDraw(void)
{
    if (s_route.count < 16) return;
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    float onF = nightF;
    if (JaponRainLevel() > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    float nextLamp = 35.0f;
    int lampSide = 1;
    for (int i = 0; i < s_route.count; i++) {
        if (s_route.s[i] < nextLamp) continue;
        nextLamp = s_route.s[i] + 70.0f;
        float dx = s_route.p[i].x - s_listener.x;
        float dz = s_route.p[i].y - s_listener.z;
        if (dx * dx + dz * dz > 300.0f * 300.0f) continue;
        int a = i > 0 ? i - 1 : 0;
        int b = i < s_route.count - 1 ? i + 1 : i;
        float tx = s_route.p[b].x - s_route.p[a].x;
        float tz = s_route.p[b].y - s_route.p[a].y;
        float len = sqrtf(tx * tx + tz * tz);
        if (len < 1e-6f) continue;
        tx /= len; tz /= len;
        float nx = -tz, nz = tx;
        float off = WORLD_ROAD_HALF + WORLD_WALL_MARGIN + 0.7f;
        float px = s_route.p[i].x + nx * off * lampSide;
        float pz = s_route.p[i].y + nz * off * lampSide;
        float y = RoadYAtS(s_route.s[i]) +
                  BankYAt(s_route.s[i], off * lampSide);
        DrawCube((Vector3) { px - nx * 0.95f * lampSide, y + 5.05f,
                             pz - nz * 0.95f * lampSide },
                 0.52f, 0.22f, 0.52f, (Color) { 255, 240, 190, 255 });
        Color pool = { 255, 208, 128, (unsigned char)(88.0f * onF + 24.0f) };
        DrawCube((Vector3) { s_route.p[i].x + nx * 1.2f * lampSide,
                             y + 0.06f,
                             s_route.p[i].y + nz * 1.2f * lampSide },
                 13.0f, 0.02f, 13.0f, pool);
        lampSide = -lampSide;
    }
}

/* C4/Mundo fase 2: ventanas del pueblo iluminadas de noche/lluvia
 * (mismo onF que farolas; posiciones deterministas de WTownHouse) */
static void WTownGlowDraw(void)
{
    if (s_route.count < 16) return;
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    float onF = nightF;
    if (JaponRainLevel() > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    Color win = { 255, 214, 130, 255 };
    for (int k = 0; k < WTOWN_HOUSE_N; k++) {
        Vector3 hp;
        float w, dep, h, r1;
        if (!WTownHouse(k, &hp, &w, &dep, &h, &r1)) continue;
        float dx = hp.x - s_listener.x;
        float dz = hp.z - s_listener.z;
        if (dx * dx + dz * dz > 300.0f * 300.0f) continue;
        DrawCube((Vector3) { hp.x, hp.y + 1.35f,
                             hp.z - dep * 0.5f - 0.04f },
                 w * 0.22f, 0.5f, 0.08f, win);
        DrawCube((Vector3) { hp.x, hp.y + 1.35f,
                             hp.z + dep * 0.5f + 0.04f },
                 w * 0.22f, 0.5f, 0.08f, win);
        DrawCube((Vector3) { hp.x - w * 0.5f - 0.04f, hp.y + 1.35f, hp.z },
                 0.08f, 0.5f, dep * 0.22f, win);
        DrawCube((Vector3) { hp.x + w * 0.5f + 0.04f, hp.y + 1.35f, hp.z },
                 0.08f, 0.5f, dep * 0.22f, win);
    }
}

/* B7: reflectantes de la linea central (cat's eyes; patron StudsDraw de
 * japon.c: solo de noche/lluvia, cada 20 m de arco, cerca del oyente;
 * hacen legible el trazado a faros) */
static void WStudsDraw(void)
{
    if (s_route.count < 16) return;
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    float onF = nightF;
    if (JaponRainLevel() > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    for (int i = 1; i < s_route.count; i++) {
        if ((int)(s_route.s[i] / 20.0f) == (int)(s_route.s[i - 1] / 20.0f))
            continue;
        float dx = s_route.p[i].x - s_listener.x;
        float dz = s_route.p[i].y - s_listener.z;
        if (dx * dx + dz * dz > 250.0f * 250.0f) continue;
        float y = RoadYAtS(s_route.s[i]) + 0.03f;
        DrawCube((Vector3) { s_route.p[i].x, y, s_route.p[i].y }, 0.10f, 0.12f,
                 0.10f, (Color) { 255, 150, 60, 255 });
        DrawCube((Vector3) { s_route.p[i].x, y, s_route.p[i].y }, 0.20f, 0.20f,
                 0.20f, (Color) { 190, 110, 40, 255 });
    }
}

void WorldDraw(void)
{
    WRebakeEnv(3);
    Color amb = WWorldAmbient();
    float cullD2 = (WORLD_FOG_DIST + 200.0f) * (WORLD_FOG_DIST + 200.0f);
    for (int cj = 0; cj < WORLD_CHUNK_N; cj++) {
        for (int ci = 0; ci < WORLD_CHUNK_N; ci++) {
            int slot = cj * WORLD_CHUNK_N + ci;
            if (!s_chunkLoaded[slot]) continue;
            float ccx = -WORLD_REGION_HALF + ((float)ci + 0.5f) * WORLD_CHUNK_SIZE;
            float ccz = -WORLD_REGION_HALF + ((float)cj + 0.5f) * WORLD_CHUNK_SIZE;
            float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
            if (dx * dx + dz * dz > cullD2) continue;
            DrawModel(s_chunks[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
        }
    }
    if (s_asphaltLoaded) DrawModel(s_asphalt, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_linesLoaded) DrawModel(s_lines, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_postsLoaded) DrawModel(s_posts, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_railsLoaded) DrawModel(s_rails, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_chevLoaded) DrawModel(s_chev, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_earthLoaded) DrawModel(s_earth, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_hairLoaded) DrawModel(s_hair, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    if (s_decorLoaded) DrawModel(s_decor, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, amb);
    WTrafficDraw();
    WRainDraw();
    WStudsDraw();
    WLampGlowDraw();
    WTownGlowDraw();
}

void WorldUnload(void)
{
    for (int i = 0; i < WORLD_CHUNK_N * WORLD_CHUNK_N; i++) {
        if (s_chunkLoaded[i]) {
            UnloadModel(s_chunks[i]);
            s_chunkLoaded[i] = false;
        }
    }
    if (s_asphaltLoaded) {
        UnloadModel(s_asphalt);
        s_asphaltLoaded = false;
    }
    if (s_linesLoaded) {
        UnloadModel(s_lines);
        s_linesLoaded = false;
    }
    if (s_postsLoaded) {
        UnloadModel(s_posts);
        s_postsLoaded = false;
    }
    if (s_chevLoaded) {
        UnloadModel(s_chev);
        s_chevLoaded = false;
    }
    if (s_earthLoaded) {
        UnloadModel(s_earth);
        s_earthLoaded = false;
    }
    if (s_hairLoaded) {
        UnloadModel(s_hair);
        s_hairLoaded = false;
    }
    if (s_railsLoaded) {
        UnloadModel(s_rails);
        s_railsLoaded = false;
    }
    if (s_decorLoaded) {
        UnloadModel(s_decor);
        s_decorLoaded = false;
    }
    if (s_wtrafficMesh) {
        for (int v = 0; v < WORLD_TRAFFIC_VARIANTS; v++) UnloadModel(s_wtrafficModel[v]);
        s_wtrafficMesh = false;
    }
    s_wtrafficOn = false;
    s_wrainSeeded = false;
    if (s_terrainTexLoaded) {
        UnloadTexture(s_terrainTex);
        s_terrainTexLoaded = false;
    }
    if (s_roadTexLoaded) {
        UnloadTexture(s_roadTex);
        s_roadTexLoaded = false;
    }
    if (s_hashItems) {
        free(s_hashItems);
        s_hashItems = NULL;
    }
    s_hashItemCount = 0;
    s_route.count = 0;
    s_route.length = 0.0f;
}

float WorldHeightAt(float x, float z)
{
    if (s_route.count < 2) return 0.0f;
    return WorldSurfaceY(x, z);
}

/* QA/API: offset de altura del peralte (banco) a una coordenada de arco
 * s y distancia lateral con signo (positivo = izquierda del rumbo).
 * Permite verificar geometricamente que la guardarraya, las lineas y los
 * bordillos siguen el mismo banco que la calzada. */
float WorldBankY(float s, float lat)
{
    return BankYAt(s, lat);
}

/* QA/API: coordenada de arco s del punto i de la polilinea de trazada. */
float WorldRouteSAt(int i)
{
    if (i < 0 || i >= s_route.count) return 0.0f;
    return s_route.s[i];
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
    if (idx < 0) return false;
    float limit = WORLD_ROAD_HALF + WORLD_WALL_MARGIN;
    if (d2 > (limit + 30.0f) * (limit + 30.0f)) return false;
    float lat = SignedLateral(pos.x, pos.z, idx);
    float absLat = fabsf(lat);
    if (absLat < limit)
        return WTrafficCollide(pos.x, pos.z, radius, normal, pen) ? true
                                                                  : false;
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
    if (idx < 0) {
        if (distOut) *distOut = 1000.0f;
        s_progressHint = 0.0f;
        return 0.0f;
    }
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
    for (int i = 0; i < WORLD_CHUNK_N * WORLD_CHUNK_N; i++) {
        if (s_chunkLoaded[i]) {
            for (int m = 0; m < s_chunks[i].meshCount; m++) tris += s_chunks[i].meshes[m].triangleCount;
        }
    }
    if (s_asphaltLoaded) {
        for (int m = 0; m < s_asphalt.meshCount; m++) tris += s_asphalt.meshes[m].triangleCount;
    }
    if (s_linesLoaded) {
        for (int m = 0; m < s_lines.meshCount; m++) tris += s_lines.meshes[m].triangleCount;
    }
    if (s_postsLoaded) {
        for (int m = 0; m < s_posts.meshCount; m++) tris += s_posts.meshes[m].triangleCount;
    }
    if (s_railsLoaded) {
        for (int m = 0; m < s_rails.meshCount; m++) tris += s_rails.meshes[m].triangleCount;
    }
    if (s_chevLoaded) {
        for (int m = 0; m < s_chev.meshCount; m++) tris += s_chev.meshes[m].triangleCount;
    }
    if (s_earthLoaded) {
        for (int m = 0; m < s_earth.meshCount; m++) tris += s_earth.meshes[m].triangleCount;
    }
    if (s_hairLoaded) {
        for (int m = 0; m < s_hair.meshCount; m++) tris += s_hair.meshes[m].triangleCount;
    }
    if (s_decorLoaded) {
        for (int m = 0; m < s_decor.meshCount; m++) tris += s_decor.meshes[m].triangleCount;
    }
    return tris;
}

int WorldRouteCount(void)
{
    return s_route.count;
}

int WorldRailsTris(void)
{
    if (!s_railsLoaded) return 0;
    int tris = 0;
    for (int m = 0; m < s_rails.meshCount; m++)
        tris += s_rails.meshes[m].triangleCount;
    return tris;
}

int WorldLineTris(void)
{
    if (!s_linesLoaded) return 0;
    int tris = 0;
    for (int m = 0; m < s_lines.meshCount; m++)
        tris += s_lines.meshes[m].triangleCount;
    return tris;
}

int WorldLineVertsNear(float x, float z, float r, Vector3 *out, int maxOut)
{
    if (!s_linesLoaded || !out || maxOut <= 0) return 0;
    float r2 = r * r;
    int cnt = 0;
    for (int m = 0; m < s_lines.meshCount && cnt < maxOut; m++) {
        const Mesh *mesh = &s_lines.meshes[m];
        const float *vs = mesh->vertices;
        for (int v = 0; v < mesh->vertexCount && cnt < maxOut; v++) {
            float dx = vs[v * 3 + 0] - x;
            float dz = vs[v * 3 + 2] - z;
            if (dx * dx + dz * dz <= r2) {
                out[cnt].x = vs[v * 3 + 0];
                out[cnt].y = vs[v * 3 + 1];
                out[cnt].z = vs[v * 3 + 2];
                cnt++;
            }
        }
    }
    return cnt;
}

int WorldDecorVertsNear(float x, float z, float r, Vector3 *out, int maxOut)
{
    if (!s_decorLoaded || !out || maxOut <= 0) return 0;
    float r2 = r * r;
    int cnt = 0;
    for (int m = 0; m < s_decor.meshCount && cnt < maxOut; m++) {
        const Mesh *mesh = &s_decor.meshes[m];
        const float *vs = mesh->vertices;
        for (int v = 0; v < mesh->vertexCount && cnt < maxOut; v++) {
            float dx = vs[v * 3 + 0] - x;
            float dz = vs[v * 3 + 2] - z;
            if (dx * dx + dz * dz <= r2) {
                out[cnt].x = vs[v * 3 + 0];
                out[cnt].y = vs[v * 3 + 1];
                out[cnt].z = vs[v * 3 + 2];
                cnt++;
            }
        }
    }
    return cnt;
}

int WorldHairpinVertsNear(float x, float z, float r, Vector3 *out, int maxOut)
{
    if (!s_hairLoaded || !out || maxOut <= 0) return 0;
    float r2 = r * r;
    int cnt = 0;
    for (int m = 0; m < s_hair.meshCount && cnt < maxOut; m++) {
        const Mesh *mesh = &s_hair.meshes[m];
        const float *vs = mesh->vertices;
        for (int v = 0; v < mesh->vertexCount && cnt < maxOut; v++) {
            float dx = vs[v * 3 + 0] - x;
            float dz = vs[v * 3 + 2] - z;
            if (dx * dx + dz * dz <= r2) {
                out[cnt].x = vs[v * 3 + 0];
                out[cnt].y = vs[v * 3 + 1];
                out[cnt].z = vs[v * 3 + 2];
                cnt++;
            }
        }
    }
    return cnt;
}

int WorldEarthworkVerts(void)
{
    if (!s_earthLoaded) return 0;
    int cnt = 0;
    for (int m = 0; m < s_earth.meshCount; m++) cnt += s_earth.meshes[m].vertexCount;
    return cnt;
}

int WorldChevronVertsNear(float x, float z, float r, Vector3 *out, int maxOut)
{
    if (!s_chevLoaded || !out || maxOut <= 0) return 0;
    float r2 = r * r;
    int cnt = 0;
    for (int m = 0; m < s_chev.meshCount && cnt < maxOut; m++) {
        const Mesh *mesh = &s_chev.meshes[m];
        const float *vs = mesh->vertices;
        for (int v = 0; v < mesh->vertexCount && cnt < maxOut; v++) {
            float dx = vs[v * 3 + 0] - x;
            float dz = vs[v * 3 + 2] - z;
            if (dx * dx + dz * dz <= r2) {
                out[cnt].x = vs[v * 3 + 0];
                out[cnt].y = vs[v * 3 + 1];
                out[cnt].z = vs[v * 3 + 2];
                cnt++;
            }
        }
    }
    return cnt;
}

int WorldRailVertsNear(float x, float z, float r, Vector3 *out, int maxOut)
{
    if (!s_railsLoaded || !out || maxOut <= 0) return 0;
    float r2 = r * r;
    int cnt = 0;
    for (int m = 0; m < s_rails.meshCount && cnt < maxOut; m++) {
        const Mesh *mesh = &s_rails.meshes[m];
        const float *vs = mesh->vertices;
        for (int v = 0; v < mesh->vertexCount && cnt < maxOut; v++) {
            float dx = vs[v * 3 + 0] - x;
            float dz = vs[v * 3 + 2] - z;
            if (dx * dx + dz * dz <= r2) {
                out[cnt].x = vs[v * 3 + 0];
                out[cnt].y = vs[v * 3 + 1];
                out[cnt].z = vs[v * 3 + 2];
                cnt++;
            }
        }
    }
    return cnt;
}

Vector3 WorldRoutePoint(int i)
{
    if (i < 0 || i >= s_route.count) return (Vector3) { 0.0f, 0.0f, 0.0f };
    return (Vector3) { s_route.p[i].x, RoadYAtS(s_route.s[i]), s_route.p[i].y };
}
