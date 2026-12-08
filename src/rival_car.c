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

#define RIVAL_LOOKAHEAD 16.0f
#define RIVAL_VMAX      27.0f   /* m/s base; se escala con el "ritmo" del rivales.txt */
#define RIVAL_A_LAT     6.5f    /* aceleracion lateral asumida del rival (m/s^2) */
#define RIVAL_BRAKE_A   7.5f    /* frenada maxima del rival (m/s^2) */
#define RIVAL_ACCEL_A   5.0f    /* aceleracion maxima del rival (m/s^2) */
#define RIVAL_SCAN_M    64.0f   /* alcance de la sonda de curvatura adelante (m) */
#define RIVAL_APEX_OFF  0.9f    /* recorte maximo hacia el interior de la curva (m) */
#define RIVAL_APEX_R    45.0f   /* radio maximo al que se recorta el apex (m) */
#define RIVAL_BRAKE_MGN 0.9f    /* margen sobre la distancia de frenada teorica */
#define RIVAL_STANLEY   0.45f   /* ganancia cross-track del steering (1/m) */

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

/* Polilinea de la centerline segun el tipo de pista (APIs publicas). */
static int RouteCountOf(void)
{
    if (TrackIsJaponTrack()) return JaponRouteCount();
    if (TrackIsModelTrack()) return RouteCount();
    return WorldRouteCount();
}

static Vector3 RoutePtOf(int i)
{
    int n = RouteCountOf();
    i %= n;
    if (i < 0) i += n;
    if (TrackIsJaponTrack()) return JaponRoutePoint(i);
    if (TrackIsModelTrack()) return RoutePointAt(i);
    return WorldRoutePoint(i);
}

/* Punto mas cercano de la carretera, su rumbo (yaw con la convencion
   del coche: forward = -sin(yaw), -cos(yaw)) y su indice en la polilinea. */
static int CenterlineIndexNear(Vector3 pos, Vector3 *nearP, float *nearYaw)
{
    int n = RouteCountOf();
    if (n < 2) return -1;
    float d = 0.0f;
    float u;
    if (TrackIsJaponTrack())      u = JaponProgressAt(pos.x, pos.z, &d);
    else if (TrackIsModelTrack()) u = RouteProgressAt(pos.x, pos.z, &d);
    else                          u = WorldProgressAt(pos.x, pos.z, &d);
    int i = (int)(u * (float)n + 0.5f);
    i %= n;
    if (i < 0) i += n;
    Vector3 a = RoutePtOf(i);
    Vector3 b = RoutePtOf(i + 1);
    *nearP = a;
    *nearYaw = atan2f(-(b.x - a.x), -(b.z - a.z));
    return i;
}

/* Radio de curvatura en la muestra i (cuerda +-2: r = chL^2/(8*Dl)) y
   direccion hacia el interior de la curva (centro aproximado). */
static float SampleRadius(int i, Vector2 *inward)
{
    Vector3 a = RoutePtOf(i - 2);
    Vector3 b = RoutePtOf(i);
    Vector3 c = RoutePtOf(i + 2);
    float ax = c.x - a.x, az = c.z - a.z;
    float chL2 = ax * ax + az * az;
    float mx = 0.5f * (a.x + c.x) - b.x;
    float mz = 0.5f * (a.z + c.z) - b.z;
    float Dl = sqrtf(mx * mx + mz * mz);
    if (Dl > 1e-4f) {
        if (inward) *inward = (Vector2){ mx / Dl, mz / Dl };
        return chL2 / (8.0f * Dl);
    }
    if (inward) *inward = (Vector2){ 0.0f, 0.0f };
    return 1e9f;
}

/* Proyeccion interpolada sobre el segmento (i, i+1): offset lateral con
   signo (positivo = izquierda del rumbo, convencion world.c) y tangente.
   El steering usa este marco (Stanley) en vez del bearing a un punto
   adelante: apuntar al punto de ruta era marginalmente inestable en curvas
   largas (deriva interior sin freno, A/B en rival_telem). */
static void CenterlineFrame(Vector3 pos, int i, float *latOut, float *yawOut)
{
    Vector3 a = RoutePtOf(i);
    Vector3 b = RoutePtOf(i + 1);
    float ex = b.x - a.x, ez = b.z - a.z;
    float l2 = ex * ex + ez * ez;
    float t = 0.0f;
    if (l2 > 1e-6f) t = ((pos.x - a.x) * ex + (pos.z - a.z) * ez) / l2;
    if (t < 0.0f) {
        a = RoutePtOf(i - 1);
        b = RoutePtOf(i);
        ex = b.x - a.x; ez = b.z - a.z;
        l2 = ex * ex + ez * ez;
        t = (l2 > 1e-6f) ? ((pos.x - a.x) * ex + (pos.z - a.z) * ez) / l2 : 0.0f;
    }
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float l = sqrtf(l2);
    if (l < 1e-5f) l = 1.0f;
    float fx = a.x + t * ex, fz = a.z + t * ez;
    *latOut = (pos.x - fx) * (-ez / l) + (pos.z - fz) * (ex / l);
    *yawOut = atan2f(-ex, -ez);
}

/* Sonda de curvatura: recorre la polilinea hacia adelante desde i0 hasta
   maxDist metros y devuelve el radio minimo, su indice, su distancia y la
   direccion interior en ese punto (BACKLOG #15: frenada anticipada). */
static float CornerScan(int i0, float maxDist, int *iApexOut, float *dApexOut,
                        Vector2 *inApexOut)
{
    float rMin = 1e9f;
    int iMin = -1;
    float dMin = 0.0f;
    Vector2 inMin = { 0.0f, 0.0f };
    float acc = 0.0f;
    int i = i0;
    for (int q = 0; q < 256; q++) {
        Vector3 p0 = RoutePtOf(i);
        Vector3 p1 = RoutePtOf(i + 1);
        float dx = p1.x - p0.x, dz = p1.z - p0.z;
        acc += sqrtf(dx * dx + dz * dz);
        i++;
        if (acc >= maxDist) break;
        if (q & 1) continue;
        Vector2 in;
        float r = SampleRadius(i, &in);
        if (r < rMin) {
            rMin = r;
            iMin = i;
            dMin = acc;
            inMin = in;
        }
    }
    *iApexOut = iMin;
    *dApexOut = dMin;
    *inApexOut = inMin;
    return rMin;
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
    s_rc.lapTime = 0.0f;
    s_rc.lastLap = 0.0f;
    s_rc.laps = 0;
    s_prevU = CenterlineU(s_rc.pos);
    s_rc.u = s_prevU;
    s_lineCrossed = false;
}

void RivalCarUpdate(const Vector3 *playerPos, float dt)
{
    (void)playerPos;
    if (!s_rc.active || !s_slotReady) return;
    Vector3 nearP;
    float nearYaw = 0.0f;
    int iNear = CenterlineIndexNear(s_rc.pos, &nearP, &nearYaw);
    if (iNear >= 0) {
        /* linea de carrera: tangente local (Stanley) + recorte hacia el
           interior del apex de la sonda (#15 legibilidad) */
        float lat, yawPath;
        CenterlineFrame(s_rc.pos, iNear, &lat, &yawPath);

        int iApex = -1;
        float dApex = 0.0f;
        Vector2 inApex = { 0.0f, 0.0f };
        float rMin = CornerScan(iNear, RIVAL_SCAN_M, &iApex, &dApex, &inApex);
        float latTgt = 0.0f;
        if (rMin < RIVAL_APEX_R && iApex >= 0) {
            float off = RIVAL_APEX_OFF * (1.0f - rMin / RIVAL_APEX_R);
            Vector3 pa = RoutePtOf(iApex);
            Vector3 pb = RoutePtOf(iApex + 1);
            float lex = pb.x - pa.x, lez = pb.z - pa.z;
            float ll = sqrtf(lex * lex + lez * lez);
            if (ll > 1e-4f)
                latTgt = off * (inApex.x * (-lez / ll) + inApex.y * (lex / ll));
        }

        float corr = RIVAL_STANLEY * (lat - latTgt);
        /* fuera de +-0.6 rad la correccion apunta hacia atras (wrap) y el
           rival se pierde: clamp para reconducir desde el spawn separado */
        if (corr > 0.6f) corr = 0.6f;
        if (corr < -0.6f) corr = -0.6f;
        float desired = yawPath + corr;
        float diff = WrapAngle(desired - s_rc.yaw);
        float maxSteer = 2.4f * dt;
        if (diff > maxSteer) diff = maxSteer;
        if (diff < -maxSteer) diff = -maxSteer;
        s_rc.yaw += diff;

        /* velocidad objetivo: la reactiva (recuperacion si ya esta desalineado)
           acotada por la anticipada: v^2 en el apex + frenada hasta el */
        float roadDiff = fabsf(WrapAngle(nearYaw - s_rc.yaw));
        float vTgt = RIVAL_VMAX * s_ritmo
                   * (0.35f + 0.65f * (1.0f - fminf(1.0f, roadDiff / 1.1f)));
        if (rMin < 1e8f) {
            float aLat = RIVAL_A_LAT * (0.75f + 0.25f * s_ritmo);
            float vCorner = sqrtf(aLat * rMin);
            if (vCorner > RIVAL_VMAX * s_ritmo) vCorner = RIVAL_VMAX * s_ritmo;
            float vAllowed = sqrtf(vCorner * vCorner
                                   + 2.0f * RIVAL_BRAKE_A * RIVAL_BRAKE_MGN * dApex);
            if (vAllowed > RIVAL_VMAX * s_ritmo) vAllowed = RIVAL_VMAX * s_ritmo;
            if (vAllowed < vTgt) vTgt = vAllowed;
        }

        /* velocidad con limites de aceleracion/frenada (antes: exponencial
           k=2.5/s, frenaba dentro de la curva) */
        float dv = vTgt - s_rc.speed;
        float lim = (dv < 0.0f) ? RIVAL_BRAKE_A * dt : RIVAL_ACCEL_A * dt;
        if (dv > lim) dv = lim;
        if (dv < -lim) dv = -lim;
        s_rc.speed += dv;
        if (s_rc.speed < 0.0f) s_rc.speed = 0.0f;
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
            /* el Mundo es un tramo abierto (no cierra: 412.7 m fantasma entre
               el ultimo punto y el 0): reinicia la etapa en la salida para
               que el duelo siga vivo (A/B en rival_telem) */
            if (TrackIsWorldTrack()) {
                Vector3 sp = TrackStartPos();
                s_rc.pos.x = sp.x;
                s_rc.pos.z = sp.z;
                s_rc.pos.y = TrackHeightAt(sp.x, sp.z) + 0.5f;
                s_rc.yaw = TrackStartYaw();
                if (s_rc.speed > 10.0f) s_rc.speed = 10.0f;
                u = 0.0f;
            }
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
