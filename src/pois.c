#include "pois.h"
#include "track.h"
#include "ui_core.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static PoiDef s_pois[POI_MAX];
static int s_count = 0;
static bool s_loaded = false;
static Camera3D *s_cam = NULL;

static void TrimSpace(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n'))
        s[--n] = '\0';
    size_t off = 0;
    while (s[off] == ' ' || s[off] == '\t') off++;
    if (off > 0) memmove(s, s + off, strlen(s + off) + 1);
}

void PoisLoad(void)
{
    if (s_loaded) return;
    s_loaded = true;
    FILE *f = fopen("assets/data/pois.txt", "r");
    if (!f) return;
    char line[256];
    PoiDef *cur = NULL;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (!end || s_count >= POI_MAX) continue;
            *end = '\0';
            cur = &s_pois[s_count++];
            memset(cur, 0, sizeof(*cur));
            snprintf(cur->nombre, sizeof(cur->nombre), "%.47s", line + 1);
            TrimSpace(cur->nombre);
            cur->radio = 4.0f;
        } else if (cur) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char key[32], val[192];
            snprintf(key, sizeof(key), "%.31s", line);
            snprintf(val, sizeof(val), "%.191s", eq + 1);
            TrimSpace(key);
            TrimSpace(val);
            if (!strcmp(key, "pista"))
                snprintf(cur->pista, sizeof(cur->pista), "%.63s", val);
            else if (!strcmp(key, "tipo"))
                snprintf(cur->tipo, sizeof(cur->tipo), "%.15s", val);
            else if (!strcmp(key, "nombre"))
                snprintf(cur->nombre, sizeof(cur->nombre), "%.47s", val);
            else if (!strcmp(key, "dx")) cur->dx = (float)atof(val);
            else if (!strcmp(key, "dz")) cur->dz = (float)atof(val);
            else if (!strcmp(key, "radio")) cur->radio = (float)atof(val);
        }
    }
    fclose(f);
}

int PoisCount(void) { PoisLoad(); return s_count; }

const PoiDef *PoisGet(int i)
{
    PoisLoad();
    return (i >= 0 && i < s_count) ? &s_pois[i] : NULL;
}

void PoisSetCamera(void *cam)
{
    s_cam = (Camera3D *)cam;
}

static bool PoiOnCurrentTrack(const PoiDef *p, Vector3 *outPos)
{
    /* valido en cualquier tipo de pista (Japon, modelo y Mundo): la posicion
       es relativa a TrackStartPos(), que existe en todas. */
    const char *cur = TrackName(TrackCurrent());
    if (strcmp(p->pista, cur) != 0) return false;
    Vector3 st = TrackStartPos();
    outPos->x = st.x + p->dx;
    outPos->y = st.y;
    outPos->z = st.z + p->dz;
    return true;
}

void PoisDraw3D(void)
{
    PoisLoad();
    float time = (float)GetTime();
    for (int i = 0; i < s_count; i++) {
        Vector3 pos;
        if (!PoiOnCurrentTrack(&s_pois[i], &pos)) continue;
        float h = 2.6f + 0.25f * sinf(time * 2.0f + i);
        float ground = TrackHeightAt(pos.x, pos.z);
        Color c = !strcmp(s_pois[i].tipo, "taller") ? (Color){ 240, 170, 60, 90 }
                : !strcmp(s_pois[i].tipo, "reunion") ? (Color){ 90, 200, 240, 90 }
                : (Color){ 200, 80, 80, 90 };
        DrawCylinder((Vector3){ pos.x, ground + h * 0.5f, pos.z }, 0.9f, 0.9f,
                     h, 10, c);
        DrawCylinderWires((Vector3){ pos.x, ground + h * 0.5f, pos.z }, 0.9f, 0.9f,
                          h, 10, Fade(WHITE, 0.35f));
        DrawSphere((Vector3){ pos.x, ground + h + 0.15f, pos.z }, 0.22f,
                   Fade(WHITE, 0.6f));
    }
}

const PoiDef *PoisDrawOverlay(float px, float pz)
{
    PoisLoad();
    const PoiDef *near = NULL;
    float s = UIHudS();
    for (int i = 0; i < s_count; i++) {
        Vector3 pos;
        if (!PoiOnCurrentTrack(&s_pois[i], &pos)) continue;
        float ground = TrackHeightAt(pos.x, pos.z);
        float dist = sqrtf((px - pos.x) * (px - pos.x) + (pz - pos.z) * (pz - pos.z));
        if (dist < s_pois[i].radio) near = &s_pois[i];
        if (s_cam) {
            Vector2 sp = GetWorldToScreen((Vector3){ pos.x, ground + 3.4f, pos.z }, *s_cam);
            if (sp.x > 0 && sp.x < GetScreenWidth() && sp.y > 0 && sp.y < GetScreenHeight()) {
                const char *txt = s_pois[i].nombre;
                int fs = (int)(14 * s);
                DrawRectangle((int)sp.x - UIMeasureText(txt, fs) / 2 - (int)(6 * s),
                              (int)sp.y, UIMeasureText(txt, fs) + (int)(12 * s),
                              (int)(20 * s), Fade(BLACK, 0.6f));
                UIText(txt, (int)(sp.x - UIMeasureText(txt, fs) / 2), (int)(sp.y + 3 * s),
                       fs, UI_ACCENT);
            }
        }
    }
    return near;
}
