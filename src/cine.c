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
static float   s_shakeAmp = 0.0f;   /* T5: toma en mano (m) */
static float   s_shakeFreq = 0.0f;  /* T5: Hz de la micro-vibracion */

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
    s_shakeAmp = 0.0f;
    s_shakeFreq = 0.0f;
    while (fgets(line, sizeof(line), f) != NULL
           && s_keyCount < CINE_KEYS_MAX) {
        if (line[0] == '#') {
            /* T5: header opcional "#shake <amp> <freq>" (toma en mano). */
            float amp = 0.0f, freq = 0.0f;
            if (sscanf(line, "#shake %f %f", &amp, &freq) == 2
                && amp > 0.0f && freq > 0.0f) {
                s_shakeAmp = amp;
                s_shakeFreq = freq;
            }
            continue;
        }
        if (line[0] == '\n' || line[0] == '\r') continue;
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
    /* T5: micro-vibracion handheld determinista (2 senos desafinados por
       eje, sin Math.random para que las sondas E2E sean reproducibles). */
    Vector3 sh = { 0, 0, 0 };
    Vector3 shT = { 0, 0, 0 };
    if (s_active && s_shakeAmp > 0.0f && s_shakeFreq > 0.0f) {
        float ph = s_clock * s_shakeFreq * 2.0f * 3.14159265f;
        sh.x = s_shakeAmp * 0.60f * sinf(ph);
        sh.y = s_shakeAmp * 0.40f * sinf(ph * 1.73f + 1.1f);
        sh.z = s_shakeAmp * 0.25f * sinf(ph * 0.61f + 2.3f);
        shT.x = s_shakeAmp * 0.50f * sinf(ph * 0.83f + 0.4f);
        shT.y = s_shakeAmp * 0.30f * sinf(ph * 1.31f + 2.9f);
    }
    Vector3 wp = (Vector3){ s_anchor.x + RotY(k.pos, s_anchorYaw).x + sh.x,
                            s_anchor.y + k.pos.y + sh.y,
                            s_anchor.z + RotY(k.pos, s_anchorYaw).z + sh.z };
    Vector3 wt = (Vector3){ s_anchor.x + RotY(k.target, s_anchorYaw).x + shT.x,
                            s_anchor.y + k.target.y + shT.y,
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
float CineShakeAmp(void) { return s_shakeAmp; }

const char *CineSalidaPick(void)
{
    /* T5: salidas de carrera (una distinta cada carrera). La lista es
       fija; solo cuentan las que tienen datos en assets/data. */
    static const char *kSalidas[] = {
        "salida_a", "salida_b", "salida_c", "salida_d", "salida_e",
    };
    const char *disponibles[5];
    int n = 0;
    for (int i = 0; i < (int)(sizeof(kSalidas) / sizeof(kSalidas[0])); i++) {
        char path[128];
        snprintf(path, sizeof(path), "assets/data/cine_%s.txt", kSalidas[i]);
        FILE *f = fopen(path, "r");
        if (f == NULL) continue;
        fclose(f);
        disponibles[n++] = kSalidas[i];
    }
    if (n == 0) return "intro";
    int pick = GetRandomValue(0, n - 1);
    return disponibles[pick];
}
