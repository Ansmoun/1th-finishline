#define _POSIX_C_SOURCE 200809L

#include "route.h"
#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define ROUTE_SEARCH_WIN 40
#define ROUTE_TELEPORT_DIST 60.0f

typedef struct {
    float x, y, z;
} RoutePt;

static RoutePt *s_pts = NULL;
static int s_n = 0;
static int s_hint = -1;
static float s_len = -1.0f;

static bool ResolveRel(const char *rel, char *out, size_t cap)
{
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(out, cap, "%s/%s", exeDir, rel);
        if (FileExists(out)) return true;
        snprintf(out, cap, "%s/../%s", exeDir, rel);
        if (FileExists(out)) return true;
    }
    snprintf(out, cap, "%s", rel);
    return FileExists(out);
}

bool RouteLoad(const char *rel)
{
    RouteUnload();
    char path[PATH_MAX + 64];
    if (!ResolveRel(rel, path, sizeof(path))) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;
    int n = 0, closed = 0;
    if (fscanf(f, "%d %d", &n, &closed) != 2 || n < 4) { fclose(f); return false; }
    RoutePt *pts = (RoutePt *)RL_MALLOC(sizeof(RoutePt) * (size_t)n);
    for (int i = 0; i < n; i++) {
        if (fscanf(f, "%f %f %f", &pts[i].x, &pts[i].y, &pts[i].z) != 3) {
            RL_FREE(pts);
            fclose(f);
            return false;
        }
    }
    fclose(f);
    s_pts = pts;
    s_n = n;
    s_hint = -1;
    s_len = -1.0f;
    TRACELOG(LOG_INFO, "ROUTE: %s cargada (%d puntos)", rel, n);
    return true;
}

void RouteUnload(void)
{
    if (s_pts) RL_FREE(s_pts);
    s_pts = NULL;
    s_n = 0;
    s_hint = -1;
    s_len = -1.0f;
}

bool RouteActive(void)
{
    return s_pts != NULL;
}

int RouteCount(void)
{
    return s_n;
}

float RouteLength(void)
{
    if (!s_pts) return 0.0f;
    if (s_len >= 0.0f) return s_len;
    float total = 0.0f;
    for (int i = 0; i < s_n; i++) {
        Vector3 a = { s_pts[i].x, s_pts[i].y, s_pts[i].z };
        Vector3 b = { s_pts[(i + 1) % s_n].x, s_pts[(i + 1) % s_n].y,
                      s_pts[(i + 1) % s_n].z };
        total += sqrtf((b.x - a.x) * (b.x - a.x) +
                       (b.z - a.z) * (b.z - a.z));
    }
    s_len = total;
    return s_len;
}

Vector3 RoutePointAt(int i)
{
    if (!s_pts || s_n <= 0) return (Vector3){ 0.0f, 0.0f, 0.0f };
    i %= s_n;
    if (i < 0) i += s_n;
    return (Vector3){ s_pts[i].x, s_pts[i].y, s_pts[i].z };
}

void RouteResetHint(void)
{
    s_hint = -1;
}

static float SegProject(int i, float x, float z, float *distOut)
{
    Vector3 a = { s_pts[i].x, s_pts[i].y, s_pts[i].z };
    Vector3 b = { s_pts[(i + 1) % s_n].x, s_pts[(i + 1) % s_n].y,
                  s_pts[(i + 1) % s_n].z };
    float dx = b.x - a.x, dz = b.z - a.z;
    float len2 = dx * dx + dz * dz;
    float t = 0.0f;
    if (len2 > 1e-9f)
        t = ((x - a.x) * dx + (z - a.z) * dz) / len2;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float px = a.x + t * dx, pz = a.z + t * dz;
    *distOut = sqrtf((x - px) * (x - px) + (z - pz) * (z - pz));
    return ((float)i + t) / (float)s_n;
}

float RouteProgressAt(float x, float z, float *distOut)
{
    if (!s_pts || s_n < 2) {
        if (distOut) *distOut = 1e9f;
        return 0.0f;
    }
    float bestD = -1.0f, bestU = 0.0f;
    int bestI = -1;

    if (s_hint >= 0) {
        for (int k = -ROUTE_SEARCH_WIN; k <= ROUTE_SEARCH_WIN; k++) {
            int i = s_hint + k;
            i %= s_n;
            if (i < 0) i += s_n;
            float d;
            float u = SegProject(i, x, z, &d);
            if (bestI < 0 || d < bestD) { bestD = d; bestU = u; bestI = i; }
        }
    }

    if (bestI < 0 || bestD > ROUTE_TELEPORT_DIST) {
        bestD = -1.0f;
        for (int i = 0; i < s_n; i++) {
            float d;
            float u = SegProject(i, x, z, &d);
            if (bestI < 0 || d < bestD) { bestD = d; bestU = u; bestI = i; }
        }
    }

    s_hint = bestI;
    if (distOut) *distOut = bestD;
    return bestU - floorf(bestU);
}
