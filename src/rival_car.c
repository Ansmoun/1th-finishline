/* Duelo en pista: coche rival con IA que sigue la centerline (ALFA).
   Solo consume APIs publicas de track.h/model.h/rival.h. */
#include "rival_car.h"
#include "track.h"
#include "model.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static ModelSlot s_slot;
static bool      s_slotReady = false;
static char      s_loadedPath[128] = "";
static RivalCarState s_rc;
static int       s_nearIdx = 0;
static float     s_prevU = 0.0f;

static float MaxDim3(float a, float b, float c)
{
    float m = (a > b) ? a : b;
    return (m > c) ? m : c;
}

static float WrapAngle(float a)
{
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}

bool RivalCarStart(const RivalDef *rv)
{
    s_rc.active = false;
    if (rv == NULL || rv->coche[0] == '\0') return false;
    if (s_slotReady && strcmp(s_loadedPath, rv->coche) == 0) {
        s_rc.active = true;
        return true;
    }
    if (s_slotReady) {
        UnloadModel(s_slot.model);
        s_slotReady = false;
    }
    memset(&s_slot, 0, sizeof(s_slot));
    if (!ModelTryLoadRel(rv->coche, &s_slot.model)) {
        TRACELOG(LOG_WARNING, "RIVAL: modelo no encontrado (%s)", rv->coche);
        return false;
    }
    ModelApplyCarShader(&s_slot.model);
    BoundingBox bb = GetModelBoundingBox(s_slot.model);
    float dim = MaxDim3(bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z);
    s_slot.scale = (dim > 0.001f) ? 4.4f / dim : 1.5f;
    s_slot.ox = -0.5f * (bb.min.x + bb.max.x);
    s_slot.oz = -0.5f * (bb.min.z + bb.max.z);
    s_slot.oy = -bb.min.y - 0.5f / s_slot.scale;
    s_slot.loaded = true;
    snprintf(s_loadedPath, sizeof(s_loadedPath), "%s", rv->coche);
    snprintf(s_rc.nombre, sizeof(s_rc.nombre), "%.47s", rv->nombre);
    s_slotReady = true;
    s_rc.active = true;
    TRACELOG(LOG_INFO, "RIVAL: %s listo (%s)", s_rc.nombre, rv->coche);
    return true;
}

void RivalCarReset(void)
{
    if (!s_rc.active) return;
    Vector3 p = TrackStartPos();
    float yaw = TrackStartYaw();
    Vector3 fwd = { -sinf(yaw), 0.0f, -cosf(yaw) };
    Vector3 rgt = {  cosf(yaw), 0.0f, -sinf(yaw) };
    s_rc.pos.x = p.x - fwd.x * 7.0f + rgt.x * 2.2f;
    s_rc.pos.z = p.z - fwd.z * 7.0f + rgt.z * 2.2f;
    s_rc.pos.y = TrackHeightAt(s_rc.pos.x, s_rc.pos.z) + 0.5f;
    s_rc.yaw = yaw;
    s_rc.speed = 0.0f;
    s_rc.lapTime = 0.0f;
    s_rc.lastLap = 0.0f;
    s_rc.laps = 0;
    s_prevU = TrackProgressAt(s_rc.pos.x, s_rc.pos.z, NULL);
    s_rc.u = s_prevU;

    int n = TrackSampleCount();
    s_nearIdx = 0;
    if (n > 4) {
        float best = 1e30f;
        for (int i = 0; i < n; i += 4) {
            Vector3 sp = TrackSamplePoint(i);
            float dx = sp.x - s_rc.pos.x, dz = sp.z - s_rc.pos.z;
            float d = dx * dx + dz * dz;
            if (d < best) { best = d; s_nearIdx = i; }
        }
    }
}

void RivalCarUpdate(const Vector3 *playerPos, float dt)
{
    (void)playerPos;
    if (!s_rc.active || !s_slotReady) return;
    int n = TrackSampleCount();
    if (n > 8) {
        float best = 1e30f;
        int bestIdx = s_nearIdx;
        for (int k = -48; k <= 48; k++) {
            int i = (s_nearIdx + k + n) % n;
            Vector3 sp = TrackSamplePoint(i);
            float dx = sp.x - s_rc.pos.x, dz = sp.z - s_rc.pos.z;
            float d = dx * dx + dz * dz;
            if (d < best) { best = d; bestIdx = i; }
        }
        s_nearIdx = bestIdx;

        float spacing = (TrackLapLength() > 1.0f) ? TrackLapLength() / (float)n : 5.0f;
        int lead = (int)(16.0f / spacing) + 1;
        if (lead < 2) lead = 2;
        if (lead > n / 4) lead = n / 4;
        Vector3 tp = TrackSamplePoint((s_nearIdx + lead) % n);
        float desired = atan2f(-(tp.x - s_rc.pos.x), -(tp.z - s_rc.pos.z));
        float diff = WrapAngle(desired - s_rc.yaw);
        float maxSteer = 2.4f * dt;
        if (diff > maxSteer) diff = maxSteer;
        if (diff < -maxSteer) diff = -maxSteer;
        s_rc.yaw += diff;

        float vMax = 27.0f;
        float tgt = vMax * (0.35f + 0.65f * (1.0f - fminf(1.0f, fabsf(diff) / 1.1f)));
        float k = 1.0f - expf(-2.5f * dt);
        s_rc.speed += (tgt - s_rc.speed) * k;
        s_rc.pos.x += -sinf(s_rc.yaw) * s_rc.speed * dt;
        s_rc.pos.z += -cosf(s_rc.yaw) * s_rc.speed * dt;
        float gY = TrackHeightAt(s_rc.pos.x, s_rc.pos.z);
        if (gY > -999.0f) s_rc.pos.y = gY + 0.5f;

        float u = TrackProgressAt(s_rc.pos.x, s_rc.pos.z, NULL);
        if (s_prevU > 0.9f && u < 0.1f) {
            s_rc.laps++;
            s_rc.lastLap = s_rc.lapTime;
            s_rc.lapTime = 0.0f;
        }
        s_prevU = u;
        s_rc.u = u;
    }
    s_rc.lapTime += dt;
}

void RivalCarDraw(void)
{
    if (!s_rc.active || !s_slotReady) return;
    rlPushMatrix();
    rlTranslatef(s_rc.pos.x, s_rc.pos.y, s_rc.pos.z);
    rlRotatef(s_rc.yaw * 57.2957795f, 0.0f, 1.0f, 0.0f);
    rlScalef(s_slot.scale, s_slot.scale, s_slot.scale);
    ModelDrawBody(&s_slot, (Vector3){ s_slot.ox, s_slot.oy, s_slot.oz }, WHITE);
    rlPopMatrix();
}

void RivalCarUnload(void)
{
    if (s_slotReady) {
        UnloadModel(s_slot.model);
        s_slotReady = false;
    }
    s_loadedPath[0] = '\0';
    s_rc.active = false;
}

bool RivalCarActive(void) { return s_rc.active && s_slotReady; }

const RivalCarState *RivalCarGet(void) { return &s_rc; }
