#include "drift_fx.h"
#include "rlgl.h"
#include <string.h>
#include <math.h>

typedef struct {
    Vector3 pos;
    Vector3 vel;
    float   age;
    float   life;
    float   size0;
    bool    alive;
} DriftPuff;

static DriftPuff s_p[DRIFT_FX_MAX];
static int       s_cursor = 0;
static Texture2D s_tex;
static bool      s_texReady = false;

/* ---- marcas de derrape (pool fijo, batch en 1 draw call rlgl) ---- */
typedef struct {
    Vector3 pos;
    float   yaw;
    float   strength;
    float   age;
    float   life;
    bool    alive;
} DriftMark;

static DriftMark s_m[DRIFT_MARK_MAX];
static int       s_mCur = 0;

void DriftMarkAdd(Vector3 pos, float yaw, float strength)
{
    if (strength < 0.05f) return;
    if (strength > 1.0f) strength = 1.0f;
    DriftMark *m = &s_m[s_mCur];
    s_mCur = (s_mCur + 1) % DRIFT_MARK_MAX;
    m->pos = pos;
    m->yaw = yaw;
    m->strength = strength;
    m->age = 0.0f;
    m->life = 25.0f;
    m->alive = true;
}

int DriftMarkAlive(void)
{
    int n = 0;
    for (int i = 0; i < DRIFT_MARK_MAX; i++)
        if (s_m[i].alive) n++;
    return n;
}

void DriftFxReset(void)
{
    memset(s_p, 0, sizeof(s_p));
    s_cursor = 0;
    memset(s_m, 0, sizeof(s_m));
    s_mCur = 0;
}

static Texture2D DriftSmokeTex(void)
{
    if (s_texReady) return s_tex;
    Image img = GenImageColor(32, 32, BLANK);
    /* disco radial: alpha 255 en el centro -> 0 en el borde */
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            float dx = (float)x - 15.5f, dy = (float)y - 15.5f;
            float d = sqrtf(dx * dx + dy * dy) / 15.5f;
            if (d > 1.0f) continue;
            unsigned char a = (unsigned char)(255.0f * (1.0f - d) * (1.0f - d));
            ImageDrawPixel(&img, x, y, (Color){ 200, 200, 200, a });
        }
    s_tex = LoadTextureFromImage(img);
    UnloadImage(img);
    s_texReady = true;
    return s_tex;
}

void DriftFxSpawn(Vector3 pos, Vector3 vel, float size0, float life)
{
    DriftPuff *p = &s_p[s_cursor];
    s_cursor = (s_cursor + 1) % DRIFT_FX_MAX;
    p->pos = pos;
    p->vel = vel;
    p->age = 0.0f;
    p->life = life > 0.05f ? life : 0.5f;
    p->size0 = size0 > 0.05f ? size0 : 0.5f;
    p->alive = true;
}

void DriftFxUpdate(float dt)
{
    for (int i = 0; i < DRIFT_FX_MAX; i++) {
        DriftPuff *p = &s_p[i];
        if (!p->alive) continue;
        p->age += dt;
        if (p->age >= p->life) { p->alive = false; continue; }
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
        p->pos.z += p->vel.z * dt;
        /* el humo frena en el aire y sube */
        p->vel.x *= (1.0f - 1.6f * dt);
        p->vel.z *= (1.0f - 1.6f * dt);
    }
    for (int i = 0; i < DRIFT_MARK_MAX; i++) {
        DriftMark *m = &s_m[i];
        if (!m->alive) continue;
        m->age += dt;
        if (m->age >= m->life) m->alive = false;
    }
}

void DriftFxDraw(Camera3D cam)
{
    Texture2D tex = DriftSmokeTex();
    for (int i = 0; i < DRIFT_FX_MAX; i++) {
        const DriftPuff *p = &s_p[i];
        if (!p->alive) continue;
        float t = p->age / p->life;
        /* queja admin 2026-12-12 (humo imperceptible): nube mas grande y
           mas densa, con fade mas gordo (antes alpha 150*(1-t)^2 moria a
           la mitad de vida) */
        float size = p->size0 * (1.0f + 3.2f * t);
        unsigned char a = (unsigned char)(190.0f * (1.0f - t)
                                          * (1.0f - 0.70f * t));
        DrawBillboard(cam, tex, p->pos, size, (Color){ 225, 225, 230, a });
    }
}

int DriftFxAlive(void)
{
    int n = 0;
    for (int i = 0; i < DRIFT_FX_MAX; i++)
        if (s_p[i].alive) n++;
    return n;
}

void DriftMarkDraw(void)
{
    rlSetTexture(0);
    rlBegin(RL_QUADS);
    for (int i = 0; i < DRIFT_MARK_MAX; i++) {
        const DriftMark *m = &s_m[i];
        if (!m->alive) continue;
        float t = m->age / m->life;
        unsigned char a = (unsigned char)(95.0f * m->strength
                                          * (1.0f - t) * (1.0f - t));
        if (a == 0) continue;
        Color c = { 20, 20, 22, a };
        float c1 = cosf(m->yaw), s1 = sinf(m->yaw);
        float hw = 0.16f, hl = 0.30f;
        /* quad orientado por yaw (largo a lo largo de la rodada) */
        float rx = c1 * hw, rz = -s1 * hw;
        float fx = s1 * hl, fz = -c1 * hl;
        rlColor4ub(c.r, c.g, c.b, c.a);
        rlVertex3f(m->pos.x - fx - rx, m->pos.y, m->pos.z - fz - rz);
        rlVertex3f(m->pos.x + fx - rx, m->pos.y, m->pos.z + fz - rz);
        rlVertex3f(m->pos.x + fx + rx, m->pos.y, m->pos.z + fz + rz);
        rlVertex3f(m->pos.x - fx + rx, m->pos.y, m->pos.z - fz + rz);
    }
    rlEnd();
}
