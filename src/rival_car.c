/* Duelo en pista: coche rival con IA que sigue la centerline (ALFA).
   Solo consume APIs publicas: route.h (pistas de modelo), world.h (Mundo),
   japon.h (Japon), track.h y model.h. TrackSample* esta sin implementar en
   track.c (stub de BRAVO), asi que cada tipo de pista aporta su centerline. */
#include "rival_car.h"
#include "car.h"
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
#define RIVAL_VMAX      32.0f   /* m/s base; se escala con el "ritmo" del rivales.txt */
#define RIVAL_A_LAT     9.0f    /* aceleracion lateral asumida del rival (m/s^2) */
#define RIVAL_BRAKE_A   9.0f    /* frenada maxima del rival (m/s^2) */
#define RIVAL_ACCEL_A   5.0f    /* aceleracion maxima del rival (m/s^2) */
#define RIVAL_SCAN_M    64.0f   /* alcance de la sonda de curvatura adelante (m) */
#define RIVAL_APEX_OFF  0.9f    /* recorte maximo hacia el interior de la curva (m) */
#define RIVAL_APEX_R    45.0f   /* radio maximo al que se recorta el apex (m) */
#define RIVAL_BRAKE_MGN 0.9f    /* margen sobre la distancia de frenada teorica */
#define RIVAL_STANLEY   0.45f   /* ganancia cross-track del steering (1/m) */
#define RIVAL_SEG_MAX   40.0f   /* segmento de ruta mas largo que esto = salto
                                   (cierre fantasma del tramo abierto del Mundo:
                                   P[1072]->P[0] mide 412.7 m), no navegable */
#define RIVAL_CATCHUP_MAX 0.12f /* goma: +12% de vMax maximo (solo si va detras) */
#define RIVAL_ERR_SCALE  0.10f  /* errores/seg a ritmo 0 (ritmo alto = 0) */

static float s_ritmo = 1.0f;
static float s_catch = 0.0f;        /* boost de goma en curso (sonda) */
static int   s_errCount = 0;        /* errores disparados (sonda) */
static float s_errT = 0.0f, s_errLat = 0.0f;
static unsigned int s_rng = 0x9E3779B9u;

void RivalCarTestSeed(unsigned int seed) { s_rng = seed ? seed : 1u; }
float RivalCarCatchBoost(void) { return s_catch; }
int   RivalCarErrCount(void) { return s_errCount; }

static float Rng01(void)
{
    s_rng = s_rng * 1664525u + 1013904223u;
    return (float)(s_rng >> 8) / 16777216.0f;
}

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
   del coche: forward = -sin(yaw), -cos(yaw)) y su indice en la polilinea.
   Busqueda LOCAL con continuidad (+-60 muestras del ultimo indice): la
   proyeccion global u puede saltar al cierre fantasma del tramo abierto
   del Mundo cuando el rival se aleja unos metros de la via (en el A/B la
   u saltaba a ~0.99x con el rival a 500 m de meta y arruinaba el frame). */
static int s_lastNear = -1;

static int CenterlineIndexNear(Vector3 pos, Vector3 *nearP, float *nearYaw)
{
    int n = RouteCountOf();
    if (n < 2) return -1;
    int iBest = -1;
    float dBest = 1e9f;
    if (s_lastNear >= 0) {
        for (int k = -60; k <= 60; k++) {
            int i = (s_lastNear + k) % n;
            if (i < 0) i += n;
            Vector3 p = RoutePtOf(i);
            float dx = pos.x - p.x, dz = pos.z - p.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < dBest) { dBest = d2; iBest = i; }
        }
    }
    if (iBest < 0 || dBest > 900.0f) {
        float d = 0.0f;
        float u;
        if (TrackIsJaponTrack())      u = JaponProgressAt(pos.x, pos.z, &d);
        else if (TrackIsModelTrack()) u = RouteProgressAt(pos.x, pos.z, &d);
        else                          u = WorldProgressAt(pos.x, pos.z, &d);
        iBest = (int)(u * (float)n + 0.5f);
        iBest %= n;
        if (iBest < 0) iBest += n;
    }
    Vector3 a = RoutePtOf(iBest);
    Vector3 b = RoutePtOf(iBest + 1);
    float ex = b.x - a.x, ez = b.z - a.z;
    if (sqrtf(ex * ex + ez * ez) > RIVAL_SEG_MAX) {
        a = RoutePtOf(iBest - 1);
        b = RoutePtOf(iBest);
        ex = b.x - a.x; ez = b.z - a.z;
    }
    *nearP = a;
    *nearYaw = atan2f(-ex, -ez);
    s_lastNear = iBest;
    return iBest;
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
    bool jump = sqrtf(l2) > RIVAL_SEG_MAX;
    float t = 0.0f;
    if (l2 > 1e-6f) t = ((pos.x - a.x) * ex + (pos.z - a.z) * ez) / l2;
    if (t < 0.0f && !jump) {
        Vector3 a2 = RoutePtOf(i - 1);
        Vector3 b2 = RoutePtOf(i);
        float ex2 = b2.x - a2.x, ez2 = b2.z - a2.z;
        float l22 = ex2 * ex2 + ez2 * ez2;
        if (sqrtf(l22) <= RIVAL_SEG_MAX) {
            a = a2; b = b2;
            ex = ex2; ez = ez2;
            l2 = l22;
            t = (l2 > 1e-6f) ? ((pos.x - a.x) * ex + (pos.z - a.z) * ez) / l2 : 0.0f;
        } else {
            t = 0.0f;
        }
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

#ifdef RIVAL_DEBUG
static int s_dbgTick = 0;
#include <stdio.h>
#endif

bool RivalCarStart(const RivalDef *rv)
{
    s_rc.active = false;
    if (rv == NULL || rv->coche[0] == '\0') return false;
    /* Hito 5 (bug de la sonda): el ritmo del rival NUEVO vale aunque el
       modelo este cacheado (dos rivales comparten coche: sin esto el
       segundo heredaba el ritmo del primero). */
    snprintf(s_rc.nombre, sizeof(s_rc.nombre), "%.47s", rv->nombre);
    s_ritmo = (rv->ritmo > 0.2f && rv->ritmo < 2.0f) ? rv->ritmo : 1.0f;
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
    /* Queja admin 2026-12-12 (rival invisible salvo el cuadro luminoso):
     * el memset dejaba slot->tint a {0,0,0,0} y ModelDrawBody usa ese
     * tinte para la carroceria (el llamador pasa WHITE = "manda el
     * slot"): alpha 0 = invisible. WHITE = neutro (color del material). */
    s_slot.tint = (Color){ 255, 255, 255, 255 };
    ModelApplyCarShader(&s_slot.model);
    BoundingBox bb = GetModelBoundingBox(s_slot.model);
    float dim = MaxDim3(bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z);
    s_slot.scale = (dim > 0.001f) ? 4.4f / dim : 1.5f;
    s_slot.ox = -0.5f * (bb.min.x + bb.max.x);
    s_slot.oz = -0.5f * (bb.min.z + bb.max.z);
    s_slot.oy = -bb.min.y - 0.5f / s_slot.scale;
    s_slot.loaded = true;
    snprintf(s_loadedPath, sizeof(s_loadedPath), "%s", rv->coche);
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
    s_lastNear = -1;
    s_prevU = CenterlineU(s_rc.pos);
    s_rc.u = s_prevU;
    s_lineCrossed = false;
    s_catch = 0.0f;
    s_errT = 0.0f;
    s_errLat = 0.0f;
    s_errCount = 0;
    s_rng = 0x9E3779B9u;
}

void RivalCarUpdate(const Vector3 *playerPos, float dt)
{
    (void)playerPos;
    if (!s_rc.active || !s_slotReady) return;
    /* Hito 5: catch-up justo (goma de UNA direccion): el rival recupera
       solo cuando va DETRAS del jugador y el jugador esta en la via.
       Zona muerta (no se nota en la meta) y tope moderado. */
    s_catch = 0.0f;
    float uPlayer = -1.0f;
    float dPlayer = 0.0f;
    if (playerPos != NULL) {
        if (TrackIsJaponTrack())
            uPlayer = JaponProgressAt(playerPos->x, playerPos->z, &dPlayer);
        else if (TrackIsModelTrack())
            uPlayer = RouteProgressAt(playerPos->x, playerPos->z, &dPlayer);
        else
            uPlayer = WorldProgressAt(playerPos->x, playerPos->z, &dPlayer);
    }
    if (uPlayer >= 0.0f && dPlayer <= 60.0f) {
        float du = uPlayer - s_rc.u;
        while (du > 0.5f) du -= 1.0f;
        while (du < -0.5f) du += 1.0f;
        if (du > 0.02f) {
            float k = du / 0.10f;
            if (k > 1.0f) k = 1.0f;
            s_catch = RIVAL_CATCHUP_MAX * k;
        }
    }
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

#ifdef RIVAL_DEBUG
        if (s_dbgTick % 60 == 0)
            printf("DBG t=%6.1f i=%4d lat=%7.2f yawPath=%7.3f yaw=%7.3f rMin=%7.1f dApex=%5.1f vCorner=%5.2f vAllow=%5.2f v=%5.2f latTgt=%6.2f\n",
                   s_rc.lapTime, iNear, lat, yawPath, s_rc.yaw, rMin, dApex,
                   (rMin < 1e8f) ? sqrtf(RIVAL_A_LAT * 0.943f * rMin) : -1.0f,
                   (rMin < 1e8f) ? sqrtf(RIVAL_A_LAT * 0.943f * rMin + 2.0f * RIVAL_BRAKE_A * RIVAL_BRAKE_MGN * dApex) : -1.0f,
                   s_rc.speed, latTgt);
        s_dbgTick++;
#endif
        /* Stanley clasico: la correccion cross-track se escala con 1/v
           (atan(k*e/v)); el A/B mostro que k*e a pelo a 20 m/s satura el
           clamp y teje (oscilacion de +-0.5 rad en yaw, lat hasta 5 m) */
        float vRef = (s_rc.speed > 3.0f) ? s_rc.speed : 3.0f;
        float corr = atanf(RIVAL_STANLEY * (lat - latTgt) / vRef);
        float desired = yawPath + corr;
        float diff = WrapAngle(desired - s_rc.yaw);
        float maxSteer = 2.4f * dt;
        if (diff > maxSteer) diff = maxSteer;
        if (diff < -maxSteer) diff = -maxSteer;
        s_rc.yaw += diff;

        /* velocidad objetivo: la reactiva (recuperacion si ya esta desalineado)
           acotada por la anticipada: v^2 en el apex + frenada hasta el.
           Hito 5: el techo sube con el catch-up (solo si va detras). */
        float vCap = RIVAL_VMAX * s_ritmo * (1.0f + s_catch);
        float roadDiff = fabsf(WrapAngle(nearYaw - s_rc.yaw));
        float vTgt = vCap
                   * (0.35f + 0.65f * (1.0f - fminf(1.0f, roadDiff / 1.1f)));
        if (rMin < 1e8f) {
            float aLat = RIVAL_A_LAT * (0.75f + 0.25f * s_ritmo);
            float vCorner = sqrtf(aLat * rMin);
            if (vCorner > vCap) vCorner = vCap;
            float vAllowed = sqrtf(vCorner * vCorner
                                   + 2.0f * RIVAL_BRAKE_A * RIVAL_BRAKE_MGN * dApex);
            if (vAllowed > vCap) vAllowed = vCap;
            if (vAllowed < vTgt) vTgt = vAllowed;
        }
        /* Hito 5: errores por nivel — el ritmo alto casi no falla; el
           error manda al rival al exterior y le corta gas un momento
           (percibible, no determinista). Se evalua tras la frenada
           anticipada para que el error sea VISIBLE, no absorbido. */
        float errProb = RIVAL_ERR_SCALE * (1.05f - s_ritmo);
        if (errProb < 0.0f) errProb = 0.0f;
        if (s_errT <= 0.0f && errProb > 0.0f && Rng01() < errProb * dt) {
            s_errT = 0.8f + 0.6f * Rng01();
            s_errLat = (1.5f + 1.5f * Rng01()) * (Rng01() < 0.5f ? -1.0f : 1.0f);
            s_errCount++;
        }
        float vErrK = 1.0f;
        if (s_errT > 0.0f) {
            s_errT -= dt;
            latTgt -= s_errLat;
            vErrK = 0.85f;
            vTgt *= vErrK;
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
        /* tramo abierto: u se clava en 1.0 al llegar al final (no hay wrap
           real), asi que la etapa termina tambien por u alto; evitar u>0.9986
           (iNear=1072) donde el frame caeria en el cierre fantasma */
        bool finEtapa = (u > 0.995f) && TrackIsWorldTrack();
        Vector3 rp = RoutePtOf(iNear);
        float dRuta = sqrtf((s_rc.pos.x - rp.x) * (s_rc.pos.x - rp.x)
                          + (s_rc.pos.z - rp.z) * (s_rc.pos.z - rp.z));
        if (s_prevU > 0.9f && dRuta < 15.0f && (u < 0.1f || finEtapa)) {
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
                s_lastNear = 0;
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
    /* B8/#30: pilotos y faros del rival de noche/lluvia (mismo trato que
     * el jugador; sin ellos el duelo nocturno deja al rival en negro) */
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    Car lc;
    memset(&lc, 0, sizeof(lc));
    lc.position = s_rc.pos;
    lc.yaw = s_rc.yaw;
    CarLightsDraw(&lc, nightF);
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
