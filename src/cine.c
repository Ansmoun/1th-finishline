#include "cine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define CINE_KEYS_MAX 32
#define CINE_LINE_MAX 192

static CineKey s_keys[CINE_KEYS_MAX];
static int     s_keyCount = 0;
static char    s_id[CINE_ID_MAX] = "";
static bool    s_loadedOk = false;

static bool    s_active = false;
static float   s_clock = 0.0f;
static float   s_dur = 0.0f;
static Vector3 s_anchor = { 0 };
static float   s_anchorYaw = 0.0f;
static int     s_lastKey = -1;

bool CineLoad(const char *id)
{
    s_loadedOk = false;
    s_keyCount = 0;
    s_id[0] = '\0';
    if (id == NULL || !id[0] || strlen(id) >= CINE_ID_MAX) return false;
    char path[128];
    snprintf(path, sizeof(path), "assets/data/cine_%s.txt", id);
    FILE *f = fopen(path, "r");
    if (f == NULL) return false;
    char line[CINE_LINE_MAX];
    while (fgets(line, sizeof(line), f) != NULL
           && s_keyCount < CINE_KEYS_MAX) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        CineKey k;
        if (sscanf(line, "%f %f %f %f %f %f %f %f",
                   &k.t, &k.pos.x, &k.pos.y, &k.pos.z,
                   &k.target.x, &k.target.y, &k.target.z, &k.fov) != 8)
            continue;
        s_keys[s_keyCount++] = k;
    }
    fclose(f);
    if (s_keyCount < 2) { s_keyCount = 0; return false; }
    /* ordenado por tiempo y duracion positiva */
    for (int i = 1; i < s_keyCount; i++)
        if (s_keys[i].t <= s_keys[i - 1].t) { s_keyCount = 0; return false; }
    s_dur = s_keys[s_keyCount - 1].t;
    snprintf(s_id, sizeof(s_id), "%s", id);
    s_loadedOk = true;
    return true;
}

static Vector3 RotY(Vector3 v, float yaw)
{
    float c = cosf(yaw), s = sinf(yaw);
    return (Vector3){ c * v.x - s * v.z, v.y, s * v.x + c * v.z };
}

void CinePlay(const char *id, Vector3 carPos, float carYaw)
{
    if (id == NULL || !id[0]) return;
    if (strcmp(id, s_id) != 0 && !CineLoad(id)) return;
    s_active = true;
    s_clock = 0.0f;
    s_lastKey = -1;
    s_anchor = carPos;
    s_anchorYaw = carYaw;
}

static CineKey InterpKey(float t)
{
    int i = 0;
    while (i < s_keyCount - 2 && s_keys[i + 1].t <= t) i++;
    const CineKey *a = &s_keys[i];
    const CineKey *b = &s_keys[i + 1];
    float u = (t - a->t) / (b->t - a->t);
    if (u < 0.0f) u = 0.0f;
    if (u > 1.0f) u = 1.0f;
    float e = u * u * (3.0f - 2.0f * u); /* smoothstep */
    CineKey out;
    out.t = t;
    out.pos = (Vector3){ a->pos.x + (b->pos.x - a->pos.x) * e,
                         a->pos.y + (b->pos.y - a->pos.y) * e,
                         a->pos.z + (b->pos.z - a->pos.z) * e };
    out.target = (Vector3){ a->target.x + (b->target.x - a->target.x) * e,
                            a->target.y + (b->target.y - a->target.y) * e,
                            a->target.z + (b->target.z - a->target.z) * e };
    out.fov = a->fov + (b->fov - a->fov) * e;
    return out;
}

bool CineUpdate(float dt)
{
    if (!s_active) return false;
    s_clock += dt;
    for (int i = 0; i < s_keyCount; i++) {
        if (s_keys[i].t <= s_clock && i > s_lastKey) s_lastKey = i;
    }
    if (s_clock >= s_dur) { s_active = false; return false; }
    return true;
}

void CineSkip(void)
{
    s_active = false;
    s_clock = s_dur;
}

bool CineActive(void) { return s_active; }
const char *CineCurrentId(void) { return s_id; }

Camera3D CinePose(void)
{
    CineKey k = InterpKey(s_active ? s_clock : s_dur);
    Vector3 wp = (Vector3){ s_anchor.x + RotY(k.pos, s_anchorYaw).x,
                            s_anchor.y + k.pos.y,
                            s_anchor.z + RotY(k.pos, s_anchorYaw).z };
    Vector3 wt = (Vector3){ s_anchor.x + RotY(k.target, s_anchorYaw).x,
                            s_anchor.y + k.target.y,
                            s_anchor.z + RotY(k.target, s_anchorYaw).z };
    Camera3D cam = { 0 };
    cam.position = wp;
    cam.target = wt;
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = k.fov;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

float CineDuration(void) { return s_dur; }
float CineClock(void) { return s_clock; }
int   CineKeyCount(void) { return s_keyCount; }
int   CineLastKeyIdx(void) { return s_lastKey; }
