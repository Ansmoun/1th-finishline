/* Duelo en pista: coche rival con IA que sigue la centerline (ALFA).
   Solo consume APIs publicas: route.h (pistas de modelo), world.h (Mundo),
   japon.h (Japon), track.h y model.h. TrackSample* esta sin implementar en
   track.c (stub de BRAVO), asi que cada tipo de pista aporta su centerline. */
#include "rival_car.h"
#include "track.h"
#include "route.h"
#include "world.h"
#include "japon.h"
#include "model.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static ModelSlot s_slot;
static bool      s_slotReady = false;
static char      s_loadedPath[128] = "";
static RivalCarState s_rc;
static float     s_prevU = 0.0f;
static bool      s_lineCrossed = false;   /* el primer cruce de linea ARRANCA la vuelta 1, no la completa */
static float     s_latOff = 0.0f;         /* C2: desvio lateral suave (linea de carrera) */

#define RIVAL_VMAX      27.0f   /* m/s base; se escala con el "ritmo" del rivales.txt */

static float s_ritmo = 1.0f;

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

/* Punto mas cercano de la carretera y su rumbo (yaw con la convencion
   del coche: forward = -sin(yaw), -cos(yaw)). */
static bool CenterlineNear(Vector3 pos, Vector3 *nearP, float *nearYaw)
{
    if (TrackIsJaponTrack()) {
        float yw = 0.0f;
        Vector3 p = JaponRespawnNearest(pos.x, pos.z, &yw);
        if (p.y < -999.0f) return false;
        *nearP = p;
        *nearYaw = yw;
        return true;
    }
    if (TrackIsModelTrack()) {
        int n = RouteCount();
        if (!RouteActive() || n < 2) return false;
        float d = 0.0f;
        float u = RouteProgressAt(pos.x, pos.z, &d);
        int i = (int)(u * (float)n + 0.5f);
        i %= n;
        if (i < 0) i += n;
        Vector3 a = RoutePointAt(i);
        Vector3 b = RoutePointAt(i + 1);
        *nearP = a;
        *nearYaw = atan2f(-(b.x - a.x), -(b.z - a.z));
        return true;
    }
    int n = WorldRouteCount();
    if (n < 2) return false;
    float d = 0.0f;
    float u = WorldProgressAt(pos.x, pos.z, &d);
    int i = (int)(u * (float)n + 0.5f);
    i %= n;
    if (i < 0) i += n;
    Vector3 a = WorldRoutePoint(i);
    Vector3 b = WorldRoutePoint((i + 1) % n);
    *nearP = a;
    *nearYaw = atan2f(-(b.x - a.x), -(b.z - a.z));
    return true;
}

static float CenterlineU(Vector3 pos)
{
    float d = 0.0f;
    if (TrackIsJaponTrack()) return JaponProgressAt(pos.x, pos.z, &d);
    if (TrackIsModelTrack()) return RouteProgressAt(pos.x, pos.z, &d);
    return WorldProgressAt(pos.x, pos.z, &d);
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
    s_ritmo = (rv->ritmo > 0.2f && rv->ritmo < 2.0f) ? rv->ritmo : 1.0f;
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
    s_rc.braking = false;
    s_rc.lapTime = 0.0f;
    s_rc.lastLap = 0.0f;
    s_rc.laps = 0;
    s_prevU = CenterlineU(s_rc.pos);
    s_rc.u = s_prevU;
    s_lineCrossed = false;
}

void RivalCarUpdate(const Vector3 *playerPos, float dt)
{
    if (!s_rc.active || !s_slotReady) return;
    Vector3 nearP;
    float nearYaw = 0.0f;
    if (CenterlineNear(s_rc.pos, &nearP, &nearYaw)) {
        /* C2: lookahead con la velocidad (a mas velocidad, mas lejos) y
           curvatura ANTESEDIDA ~22 m: frena antes de la curva, no dentro. */
        float look = 10.0f + 0.9f * s_rc.speed;
        int n = 0;
        float yawAhead = nearYaw;
        if (TrackIsModelTrack() && RouteActive()) {
            n = RouteCount();
        } else if (!TrackIsJaponTrack() && !TrackIsModelTrack()) {
            n = WorldRouteCount();
        }
        if (n > 2) {
            float d = 0.0f;
            float uNow = TrackIsModelTrack()
                ? RouteProgressAt(s_rc.pos.x, s_rc.pos.z, &d)
                : WorldProgressAt(s_rc.pos.x, s_rc.pos.z, &d);
            float lapLen = TrackLapLength() > 1.0f ? TrackLapLength() : 1000.0f;
            float uAhead = uNow + 22.0f / lapLen;
            int ia = (int)(uAhead * (float)n + 0.5f) % n;
            if (ia < 0) ia += n;
            Vector3 a = TrackIsModelTrack() ? RoutePointAt(ia)
                                            : WorldRoutePoint(ia);
            Vector3 b = TrackIsModelTrack() ? RoutePointAt((ia + 1) % n)
                                            : WorldRoutePoint((ia + 1) % n);
            yawAhead = atan2f(-(b.x - a.x), -(b.z - a.z));
            float turn = WrapAngle(yawAhead - nearYaw);
            /* linea de carrera: hacia el interior de la curva venidera,
               con transicion suave (nada de zigzag) */
            float latTgt = (fabsf(turn) > 0.06f)
                ? -0.9f * (turn / fabsf(turn))
                  * fminf(1.0f, fabsf(turn) / 0.5f) * 2.2f
                : 0.0f;
            s_latOff += (latTgt - s_latOff) * (1.0f - expf(-1.8f * dt));
        }
        Vector3 rfwd = { -sinf(nearYaw), 0.0f, -cosf(nearYaw) };
        Vector3 rrgt = { -rfwd.z, 0.0f, rfwd.x };
        Vector3 tgt = { nearP.x + rfwd.x * look + rrgt.x * s_latOff,
                        nearP.y,
                        nearP.z + rfwd.z * look + rrgt.z * s_latOff };

        float desired = atan2f(-(tgt.x - s_rc.pos.x), -(tgt.z - s_rc.pos.z));
        float diff = WrapAngle(desired - s_rc.yaw);
        float maxSteer = 2.4f * dt;
        if (diff > maxSteer) diff = maxSteer;
        if (diff < -maxSteer) diff = -maxSteer;
        s_rc.yaw += diff;

        /* velocidad: curva en curso y venidera (la peor manda) */
        float roadDiff = fabsf(WrapAngle(nearYaw - s_rc.yaw));
        float aheadDiff = fabsf(WrapAngle(yawAhead - s_rc.yaw));
        float worst = (roadDiff > aheadDiff) ? roadDiff : aheadDiff;
        float vTgt = RIVAL_VMAX * s_ritmo
                   * (0.35f + 0.65f * (1.0f - fminf(1.0f, worst / 1.1f)));
        /* C2 goma sutil: si el jugador va muy lejos, el rival se acerca
           (hasta +18%); si el rival escapa, afloja (hasta -12%). El duelo
           se mantiene a la vista sin ser tramposo. */
        if (playerPos != NULL) {
            float pu = CenterlineU(*playerPos);
            float du = fmodf(pu - s_rc.u + 1.0f, 1.0f);
            if (du > 0.5f) du -= 1.0f;
            float lapLen = TrackLapLength() > 1.0f ? TrackLapLength() : 1000.0f;
            float gapM = du * lapLen;
            if (gapM > 0.0f) vTgt *= 1.0f + 0.18f * fminf(1.0f, gapM / 120.0f);
            else              vTgt *= 1.0f - 0.12f * fminf(1.0f, -gapM / 120.0f);
        }
        float k = 1.0f - expf(-2.5f * dt);
        s_rc.braking = vTgt < s_rc.speed - 0.8f;
        s_rc.speed += (vTgt - s_rc.speed) * k;
        s_rc.pos.x += -sinf(s_rc.yaw) * s_rc.speed * dt;
        s_rc.pos.z += -cosf(s_rc.yaw) * s_rc.speed * dt;
        float gY = TrackHeightAt(s_rc.pos.x, s_rc.pos.z);
        if (gY > -999.0f) s_rc.pos.y = gY + 0.5f;

        float u = CenterlineU(s_rc.pos);
        if (s_prevU > 0.9f && u < 0.1f) {
            if (s_lineCrossed) {
                s_rc.laps++;
                s_rc.lastLap = s_rc.lapTime;
            }
            s_lineCrossed = true;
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
    ModelDrawCarLights(&s_slot, s_rc.braking, false, JaponIsNight());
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
