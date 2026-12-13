#include "track.h"
#include "track_model.h"
#include "world.h"
#include "japon.h"
#include "car.h"
#include "ghost_fx.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rlgl.h"

/* C3: ghost del record (modulo definido mas abajo) */
static void GhostDraw(void);
static void GhostReset(void);
static void GhostPlayLoad(void);
static void SectorReset(void);

typedef struct {
    const char *name;
    int glbIdx;
    float sFrac;
} TrackDef;

/* sFrac: fraccion del bucle japon donde arranca la seccion (-1 = bucle
 * completo, salida por defecto). Las secciones comparten el mismo mundo;
 * solo mueven la salida para depurar tramos aislados. */
static const TrackDef kTracks[] = {
    { "Alpina 1 (TORCS)", 1, -1.0f },
    { "Alpina 2 (TORCS)", 2, -1.0f },
    { "Mundo (prototipo)", 0, -1.0f },
    { "Japon (Akagi)", -1, -1.0f },
    { "Japon S1 salida", -1, 0.0f },
    { "Japon S2 subida", -1, 1.0f / 6.0f },
    { "Japon S3 cima", -1, 2.0f / 6.0f },
    { "Japon S4 bajada", -1, 3.0f / 6.0f },
    { "Japon S5 Onuma", -1, 4.0f / 6.0f },
    { "Japon S6 regreso", -1, 5.0f / 6.0f },
    /* Hito 6: indices 10/11 AL FINAL — select.c mapea kCards[i]↔kTracks[i]
     * por posicion y SELECT_TRACK_N sigue en 10; la tarjeta del menu llega
     * como patch sugerido (select.c es de ALFA). */
    { "Aalborg (TORCS)", 3, -1.0f },
    { "Ole Road (TORCS)", 4, -1.0f },
    { "Ruudskogen (TORCS)", 5, -1.0f },
    { "E-Track 4 (TORCS)", 6, -1.0f },
};
#define TRACK_N ((int)(sizeof(kTracks) / sizeof(kTracks[0])))

static int s_cur = 0;
static int s_buildSerial = 0;

static bool IsWorldTrack(void)
{
    return kTracks[s_cur].glbIdx == 0;
}

static bool IsJaponTrack(void)
{
    return kTracks[s_cur].glbIdx < 0;
}

bool TrackIsModelTrack(void)
{
    return kTracks[s_cur].glbIdx > 0;
}

float TrackStartYaw(void)
{
    if (IsWorldTrack()) return WorldStartYaw();
    if (IsJaponTrack()) return JaponStartYaw();
    return TrackModelStartYaw();
}

void TrackBuild(void)
{
    TrackUnload();
    if (IsWorldTrack()) {
        if (WorldBuild()) s_buildSerial++;
        return;
    }
    if (IsJaponTrack()) {
        if (JaponBuild()) s_buildSerial++;
        return;
    }
    if (TrackModelBuild(kTracks[s_cur].glbIdx - 1))
        s_buildSerial++;
}

void TrackDraw(void)
{
    if (IsWorldTrack()) {
        WorldDraw();
        GhostDraw();
        return;
    }
    if (IsJaponTrack()) {
        JaponDraw();
        GhostDraw();
        return;
    }
    TrackModelDraw();
    GhostDraw();
}

void TrackUnload(void)
{
    if (IsWorldTrack()) WorldUnload();
    if (IsJaponTrack()) JaponUnload();
    TrackModelUnload();
    GhostReset();
    SectorReset();
}

float TrackHeightAt(float x, float z)
{
    if (IsWorldTrack()) return WorldHeightAt(x, z);
    if (IsJaponTrack()) return JaponHeightAt(x, z);
    return TrackModelHeightAt(x, z);
}

/* H1-3 (queja 2026-12-13): altura/slope con seleccion de capa por cercania
 * a yRef. En pistas modelo con geometrias solapadas (pórticos, puentes,
 * dobles capas) el maximo de HeightFromGrid hacia saltar al coche de capa:
 * pitch de hasta 49 deg y SusSnap de 3 m bajo el pórtico de aalborg. */
static Vector3 s_listenerPos = { 0.0f, 0.5f, 0.0f };

static float ProviderHeightRef(float x, float z)
{
    return TrackHeightNear(x, z, s_listenerPos.y);
}

float TrackHeightNear(float x, float z, float yRef)
{
    if (IsWorldTrack()) return WorldHeightAt(x, z);
    if (IsJaponTrack()) return JaponHeightAt(x, z);
    return TrackModelHeightAtRef(x, z, yRef);
}

void TrackSlopeNear(float x, float z, float yRef, float *sX, float *sZ)
{
    if (IsWorldTrack()) {
        WorldSlopeAt(x, z, sX, sZ);
        return;
    }
    if (IsJaponTrack()) {
        JaponSlopeAt(x, z, sX, sZ);
        return;
    }
    TrackModelSlopeAtRef(x, z, yRef, sX, sZ);
}

void TrackSlopeAt(float x, float z, float *sX, float *sZ)
{
    if (IsWorldTrack()) {
        WorldSlopeAt(x, z, sX, sZ);
        return;
    }
    if (IsJaponTrack()) {
        JaponSlopeAt(x, z, sX, sZ);
        return;
    }
    TrackModelSlopeAt(x, z, sX, sZ);
}

bool TrackWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (IsWorldTrack()) return WorldWallHit(pos, radius, normal, pen);
    if (IsJaponTrack()) return JaponWallHit(pos, radius, normal, pen);
    return TrackModelWallHit(pos, radius, normal, pen);
}

void TrackSkidMark(float x, float z, float strength)
{
    if (IsJaponTrack()) JaponSkidAdd(x, z, strength);
}

void TrackDustPuff(float x, float z)
{
    if (IsJaponTrack()) JaponDustAdd(x, z);
}

/* ---- C3: ghost del record (autocontenido, sin cambios en main.c) ----
 *
 * Grabacion: TrackSetListener recibe la posicion del coche cada frame
 * (main.c llama TrackSetListener(car->position)); de ahi muestreamos a
 * 10 Hz y derivamos el yaw del desplazamiento. La vuelta se detecta por
 * el progreso u (TrackProgressAt): se arma al pisar la linea de salida
 * y se cierra cuando u da la vuelta. Si la vuelta mejora el mejor tiempo
 * guardado en build/ghost_<track>.bin, la traza se sobreescribe.
 * Reproduccion: TrackDraw carga la traza y dibuja el coche fantasma
 * translucido en bucle. Por defecto la traza es la mejor vuelta del
 * circuito independientemente del coche; si ALFA llama a
 * TrackSetGhostCar(id) al elegir coche, cada coche tiene su record
 * (build/ghost_<track>_<car>.bin).
 */
#define GHOST_MAGIC "JPGHOST1"
#define GHOST_VERSION 1
#define GHOST_DT 0.10f
#define GHOST_MAX_SAMPLES 200000
#define GHOST_ON_ROUTE_MAX 25.0f

typedef struct {
    float t, x, y, z, yaw;
} GhostSmp;

static GhostSmp *s_gRec = NULL;
static int s_gRecN = 0;
static int s_gRecCap = 0;
static bool s_gLapActive = false;
static float s_gClock = 0.0f;
static float s_gAcc = 0.0f;
static float s_gPrevU = -1.0f;
static Vector3 s_gLastPos = { 0 };
static bool s_gLastValid = false;
static GhostSmp *s_gPlay = NULL;
static int s_gPlayN = 0;
static float s_gPlayT = 0.0f;
static int s_gPlayTrack = -1;
/* gancho coord #18: delta del jugador contra el record, medido en el MISMO
 * punto de la ruta (u): delta = reloj de vuelta del jugador - t del record
 * al pasar por ese u. El u por muestra se precomputa al cargar la traza y
 * el delta se refresca cada frame en GhostDeltaUpdate (direcciones mixtas
 * validas: u es progreso de ruta, no direccion). + = jugador por detras. */
static float *s_gPlayU = NULL;
static float s_gDelta = 0.0f;
static bool s_gDeltaValid = false;

static void GhostReset(void)
{
    free(s_gRec);
    s_gRec = NULL;
    s_gRecN = 0;
    s_gRecCap = 0;
    s_gLapActive = false;
    s_gPrevU = -1.0f;
    s_gLastValid = false;
    free(s_gPlay);
    s_gPlay = NULL;
    s_gPlayN = 0;
    s_gPlayTrack = -1;
    free(s_gPlayU);
    s_gPlayU = NULL;
    s_gDeltaValid = false;
}

/* coche activo para el ghost (0 = legado, un solo record por circuito).
 * TrackSetGhostCar lo fija ALFA al elegir coche (gancho en track.h) y las
 * trazas pasan a build/ghost_<track>_<car>.bin */
static int s_gCarId = 0;

void TrackSetGhostCar(int carId)
{
    if (carId < 0) carId = 0;
    if (carId == s_gCarId) return;
    s_gCarId = carId;
    s_gPlayTrack = -1;
}

static void GhostPath(char *out, int cap)
{
    if (s_gCarId > 0) {
        snprintf(out, cap, "build/ghost_%d_%d.bin", TrackCurrent(), s_gCarId);
    } else {
        snprintf(out, cap, "build/ghost_%d.bin", TrackCurrent());
    }
}

static void GhostSampleAdd(float t, Vector3 pos, float yaw)
{
    if (s_gRecN >= GHOST_MAX_SAMPLES) return;
    if (s_gRecN == s_gRecCap) {
        int nc = s_gRecCap ? s_gRecCap * 2 : 1024;
        GhostSmp *nt = (GhostSmp *)realloc(s_gRec, sizeof(GhostSmp) * (size_t)nc);
        if (!nt) return;
        s_gRec = nt;
        s_gRecCap = nc;
    }
    s_gRec[s_gRecN].t = t;
    s_gRec[s_gRecN].x = pos.x;
    s_gRec[s_gRecN].y = pos.y;
    s_gRec[s_gRecN].z = pos.z;
    s_gRec[s_gRecN].yaw = yaw;
    s_gRecN++;
}

static void GhostLapCommit(float lapTime)
{
    if (!s_gRec || s_gRecN < 16 || lapTime < 20.0f) return;
    char path[160];
    GhostPath(path, sizeof(path));
    float best = 0.0f;
    FILE *fr = fopen(path, "rb");
    if (fr) {
        char magic[8];
        int ver = 0;
        int cnt = 0;
        if (fread(magic, 1, 8, fr) == 8 && memcmp(magic, GHOST_MAGIC, 8) == 0 &&
            fread(&ver, sizeof(int), 1, fr) == 1 && ver == GHOST_VERSION &&
            fread(&best, sizeof(float), 1, fr) == 1 &&
            fread(&cnt, sizeof(int), 1, fr) == 1) {
            /* ok: cabecera leida */
        } else {
            best = 0.0f;
        }
        fclose(fr);
    }
    if (best > 0.0f && lapTime >= best) return;
    FILE *fw = fopen(path, "wb");
    if (!fw) return;
    fwrite(GHOST_MAGIC, 1, 8, fw);
    int ver = GHOST_VERSION;
    fwrite(&ver, sizeof(int), 1, fw);
    fwrite(&lapTime, sizeof(float), 1, fw);
    fwrite(&s_gRecN, sizeof(int), 1, fw);
    fwrite(s_gRec, sizeof(GhostSmp), (size_t)s_gRecN, fw);
    fclose(fw);
    s_gPlayTrack = -1; /* recarga la traza en el proximo frame */
}

static void GhostRecordUpdate(Vector3 pos)
{
    if (s_gPlayTrack != TrackCurrent()) GhostPlayLoad();
    float dt = GetFrameTime();
    if (dt <= 0.0f || dt < 0.001f) dt = 1.0f / 60.0f;
    s_gClock += dt;
    s_gAcc += dt;
    if (s_gAcc < GHOST_DT) return;
    s_gAcc = 0.0f;

    float dist = 0.0f;
    float u = TrackProgressAt(pos.x, pos.z, &dist);
    bool onRoute = dist < GHOST_ON_ROUTE_MAX;

    /* yaw derivado del desplazamiento (forward = (-sin yaw, -cos yaw));
     * tras cruzar la meta s_gRecN==0 con s_gLastValid aun true: sin muestras
     * previas el yaw arranca en 0 hasta el siguiente desplazamiento medible */
    float yaw = (s_gLastValid && s_gRecN > 0) ? s_gRec[s_gRecN - 1].yaw : 0.0f;
    if (s_gLastValid) {
        float dx = pos.x - s_gLastPos.x;
        float dz = pos.z - s_gLastPos.z;
        if (dx * dx + dz * dz > 0.16f) yaw = atan2f(-dx, -dz);
    }

    /* cruce de la meta en cualquier sentido (la ruta puede recorrerse en
     * direccion creciente o decreciente de s) */
    bool wrap = (s_gPrevU > 0.85f && u < 0.15f) ||
                (s_gPrevU < 0.15f && u > 0.85f);
    if (onRoute && wrap) {
        if (s_gLapActive) GhostLapCommit(s_gClock);
        s_gLapActive = true;
        s_gClock = 0.0f;
        s_gRecN = 0;
    } else if (!s_gLapActive && onRoute && u < 0.05f) {
        s_gLapActive = true;
        s_gClock = 0.0f;
        s_gRecN = 0;
    }
    if (s_gLapActive) GhostSampleAdd(s_gClock, pos, yaw);

    s_gPrevU = u;
    s_gLastPos = pos;
    s_gLastValid = true;
}

static void GhostPlayLoad(void)
{
    free(s_gPlay);
    s_gPlay = NULL;
    s_gPlayN = 0;
    s_gPlayTrack = TrackCurrent();
    char path[160];
    GhostPath(path, sizeof(path));
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char magic[8];
    int ver = 0;
    float best = 0.0f;
    int cnt = 0;
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, GHOST_MAGIC, 8) != 0 ||
        fread(&ver, sizeof(int), 1, f) != 1 || ver != GHOST_VERSION ||
        fread(&best, sizeof(float), 1, f) != 1 ||
        fread(&cnt, sizeof(int), 1, f) != 1 || cnt <= 1 ||
        cnt > GHOST_MAX_SAMPLES) {
        fclose(f);
        return;
    }
    s_gPlay = (GhostSmp *)malloc(sizeof(GhostSmp) * (size_t)cnt);
    if (!s_gPlay) {
        fclose(f);
        return;
    }
    if (fread(s_gPlay, sizeof(GhostSmp), (size_t)cnt, f) != (size_t)cnt) {
        free(s_gPlay);
        s_gPlay = NULL;
        fclose(f);
        return;
    }
    s_gPlayN = cnt;
    s_gPlayT = 0.0f;
    fclose(f);

    /* precompute del progreso u por muestra (una sola vez por carga;
     * 10 Hz x vuelta -> ~1-2k consultas, coste despreciable) */
    free(s_gPlayU);
    s_gPlayU = (float *)malloc(sizeof(float) * (size_t)s_gPlayN);
    if (!s_gPlayU) return;
    float dDummy = 0.0f;
    for (int i = 0; i < s_gPlayN; i++) {
        s_gPlayU[i] = TrackProgressAt(s_gPlay[i].x, s_gPlay[i].z, &dDummy);
    }
}

/* coord #18: refresco del delta en el punto actual del jugador. Busca en la
 * traza las muestras que pasan por el mismo u (DISTANCIA CIRCULAR: en la
 * meta u=0 y u=1 son el mismo punto; sin esto, al cruzar la linea el match
 * salta al otro extremo del trace y el delta se infla una vuelta entera) y
 * entre ellas elige la de tiempo mas cercano al reloj del jugador. Dos
 * pasadas: ventana estrecha (0.002 = 0.2% de la vuelta, suficiente para
 * cubrir el espaciado de 10 Hz) y, si no hay match, una amplia (0.02) con
 * compuerta temporal de 15 s que excluye el paso equivocado por la otra
 * rama en los cruces de la ruta. Sin vuelta en curso o sin traza el delta
 * es invalido. */
static void GhostDeltaUpdate(Vector3 pos)
{
    s_gDeltaValid = false;
    if (!s_gPlay || !s_gPlayU || s_gPlayN < 2 || !s_gLapActive) return;
    float dist = 0.0f;
    float u = TrackProgressAt(pos.x, pos.z, &dist);
    if (dist >= 25.0f) return;
    static const float wins[2] = { 0.002f, 0.02f };
    static const float dtGate[2] = { 1e9f, 15.0f };
    for (int pass = 0; pass < 2 && !s_gDeltaValid; pass++) {
        int bestI = -1;
        float bestD = 1e9f;
        float bestDt = 1e9f;
        for (int i = 0; i < s_gPlayN; i++) {
            float d = fabsf(s_gPlayU[i] - u);
            if (d > 0.5f) d = 1.0f - d;
            if (d > wins[pass]) continue;
            float dt = fabsf(s_gPlay[i].t - s_gClock);
            if (dt > dtGate[pass]) continue;
            if (dt < bestDt || (dt <= bestDt && d < bestD)) {
                bestDt = dt;
                bestD = d;
                bestI = i;
            }
        }
        if (bestI >= 0) {
            s_gDelta = s_gClock - s_gPlay[bestI].t;
            s_gDeltaValid = true;
        }
    }
}

bool TrackGhostDeltaValid(void)
{
    return s_gDeltaValid;
}

float TrackGhostDelta(void)
{
    return s_gDeltaValid ? s_gDelta : 0.0f;
}

/* ---- J1: tiempos por sectores (autocontenido, sin cambios en main.c) ----
 *
 * 3 sectores en u = 0.25/0.50/0.75 (los mismos checkpoints que usa el HUD de
 * main.c) y meta en u = 0. Cada frame TrackSetListener consulta el progreso,
 * acumula el reloj y corta el sector al cruzarlo en cualquier direccion.
 * Para el HUD (ALFA, opcional): TrackSectorLast/Best/Delta por sector y
 * TrackLastLapTime/TrackBestLapTime para la pantalla de resultados.
 */
#define SECT_N 3
/* los 3 sectores PARTICIONAN la vuelta: cortes en u = 0.25 y 0.50, y la meta
 * cierra el sector 3 (0.50 -> meta). La suma de los 3 = tiempo de vuelta */
static const float SECT_U[SECT_N - 1] = { 0.25f, 0.50f };
static float s_secClock = 0.0f;      /* reloj de la vuelta en curso */
static float s_secAcc = 0.0f;        /* acumulado del sector en curso */
static bool  s_secLapActive = false;
static int   s_secNext = 0;          /* proximo sector esperado (0..2) */
static float s_secLast[SECT_N];
static float s_secBest[SECT_N];
static float s_secLapLast = 0.0f;
static float s_secLapBest = 0.0f;
static float s_secPrevU = 0.0f;

static void SectorReset(void)
{
    s_secClock = 0.0f;
    s_secAcc = 0.0f;
    s_secLapActive = false;
    s_secNext = 0;
    s_secPrevU = 0.0f;
    for (int k = 0; k < SECT_N; k++) {
        s_secLast[k] = 0.0f;
        s_secBest[k] = 0.0f;
    }
    s_secLapLast = 0.0f;
    s_secLapBest = 0.0f;
}

static void SectorUpdate(Vector3 pos)
{
    float dt = GetFrameTime();
    if (dt <= 0.0f || dt < 0.001f) dt = 1.0f / 60.0f;
    s_secClock += dt;
    s_secAcc += dt;

    float dist = 0.0f;
    float u = TrackProgressAt(pos.x, pos.z, &dist);
    if (dist >= 25.0f) {
        s_secPrevU = u;
        return;
    }
    if (!s_secLapActive) {
        if (u < 0.05f || u > 0.95f) {
            s_secLapActive = true;
            s_secClock = 0.0f;
            s_secAcc = 0.0f;
            s_secNext = 0;
        }
        s_secPrevU = u;
        return;
    }

    /* cruce de un punto de interes (sector o meta) en cualquier direccion */
    bool crossedMeta = (s_secPrevU > 0.85f && u < 0.15f) ||
                       (s_secPrevU < 0.15f && u > 0.85f);
    bool crossedSector = false;
    if (!crossedMeta && s_secNext < SECT_N - 1) {
        float cu = SECT_U[s_secNext];
        float prev = s_secPrevU;
        if ((prev < cu && u >= cu && u - prev < 0.5f) ||
            (prev > cu && u <= cu && prev - u < 0.5f)) {
            crossedSector = true;
        }
    }

    if (crossedSector) {
        s_secLast[s_secNext] = s_secAcc;
        if (s_secBest[s_secNext] <= 0.0f || s_secAcc < s_secBest[s_secNext]) {
            s_secBest[s_secNext] = s_secAcc;
        }
        s_secAcc = 0.0f;
        s_secNext++;
    } else if (crossedMeta) {
        if (s_secNext >= SECT_N - 1 && s_secClock >= 20.0f) {
            s_secLast[SECT_N - 1] = s_secAcc;
            if (s_secBest[SECT_N - 1] <= 0.0f || s_secAcc < s_secBest[SECT_N - 1]) {
                s_secBest[SECT_N - 1] = s_secAcc;
            }
            s_secLapLast = s_secClock;
            if (s_secLapBest <= 0.0f || s_secClock < s_secLapBest) {
                s_secLapBest = s_secClock;
            }
        }
        s_secLapActive = true;
        s_secClock = 0.0f;
        s_secAcc = 0.0f;
        s_secNext = 0;
    }
    s_secPrevU = u;
}

int TrackSectorCount(void)
{
    return SECT_N;
}

float TrackSectorLast(int k)
{
    if (k < 0 || k >= SECT_N) return 0.0f;
    return s_secLast[k];
}

float TrackSectorBest(int k)
{
    if (k < 0 || k >= SECT_N) return 0.0f;
    return s_secBest[k];
}

float TrackSectorDelta(int k)
{
    if (k < 0 || k >= SECT_N) return 0.0f;
    if (s_secLast[k] <= 0.0f || s_secBest[k] <= 0.0f) return 0.0f;
    return s_secLast[k] - s_secBest[k];
}

float TrackLastLapTime(void)
{
    return s_secLapLast;
}

float TrackBestLapTime(void)
{
    return s_secLapBest;
}

bool TrackGhostActive(void)
{
    return s_gPlay && s_gPlayN > 1 && s_gPlayTrack == TrackCurrent();
}

float TrackGhostBestTime(void)
{
    if (!s_gPlay || s_gPlayN < 1) return 0.0f;
    return s_gPlay[s_gPlayN - 1].t;
}

static void GhostDraw(void)
{
    if (!s_gPlay || s_gPlayN < 2) return;
    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f;
    s_gPlayT += dt;
    float tEnd = s_gPlay[s_gPlayN - 1].t;
    if (s_gPlayT > tEnd) s_gPlayT = 0.0f;

    int i = 0;
    while (i < s_gPlayN - 2 && s_gPlay[i + 1].t < s_gPlayT) i++;
    GhostSmp *a = &s_gPlay[i];
    GhostSmp *b = &s_gPlay[i + 1];
    float span = b->t - a->t;
    float k = span > 1e-4f ? (s_gPlayT - a->t) / span : 0.0f;
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    Vector3 p = {
        a->x + (b->x - a->x) * k,
        a->y + (b->y - a->y) * k,
        a->z + (b->z - a->z) * k,
    };
    float yaw = a->yaw;
    float dy = b->yaw - a->yaw;
    while (dy > PI) dy -= 2.0f * PI;
    while (dy < -PI) dy += 2.0f * PI;
    yaw = a->yaw + dy * k;

    Color body = { 120, 200, 255, 90 };
    Color glass = { 200, 240, 255, 60 };
    /* Queja admin 2026-12-12 (ghost = 2 bloques transparentes): aqui se
     * dibujaban los cubos de fallback SIEMPRE; GhostFxDraw (silueta real
     * con el slot del coche y alpha por proximidad) nunca llegaba a
     * llamarse. Los cubos solo deben salir si el slot no esta listo
     * (eso ya lo decide GhostFxDraw). */
    (void)body;
    (void)glass;
    GhostFxDraw(p, yaw);
}

void TrackSetListener(Vector3 pos)
{
    s_listenerPos = pos;
    /* A3: la suspension consulta la altura por eje a traves del track
     * activo (idempotente; main.c llama TrackSetListener cada frame).
     * H1-3: el provider usa la altura del coche como referencia de capa */
    CarSetTerrainProvider(ProviderHeightRef);
    if (IsWorldTrack()) WorldSetListener(pos);
    if (IsJaponTrack()) JaponSetListener(pos);
    TrackModelSetListener(pos);
    GhostRecordUpdate(pos);
    GhostDeltaUpdate(pos);
    SectorUpdate(pos);
}

bool TrackOnRoad(float x, float z)
{
    if (IsWorldTrack()) return WorldOnRoad(x, z);
    if (IsJaponTrack()) return JaponOnRoad(x, z);
    return TrackModelOnRoad(x, z);
}

Vector3 TrackStartPos(void)
{
    if (IsWorldTrack()) return WorldStartPos();
    if (IsJaponTrack()) return JaponStartPos();
    return TrackModelStartPos();
}

bool TrackIsJaponTrack(void)
{
    return IsJaponTrack();
}

bool TrackIsWorldTrack(void)
{
    return IsWorldTrack();
}

Vector3 TrackRespawnNearest(float x, float z, float *yawOut)
{
    if (IsJaponTrack()) return JaponRespawnNearest(x, z, yawOut);
    if (yawOut) *yawOut = TrackStartYaw();
    return TrackStartPos();
}

int TrackCount(void)
{
    return TRACK_N;
}

int TrackCurrent(void)
{
    return s_cur;
}

const char *TrackName(int idx)
{
    if (idx < 0 || idx >= TRACK_N) return "?";
    return kTracks[idx].name;
}

void TrackSelect(int idx)
{
    if (idx < 0) idx = 0;
    if (idx >= TRACK_N) idx = TRACK_N - 1;
    if (idx == s_cur && TrackModelActive()) return;
    s_cur = idx;
    if (IsJaponTrack()) JaponSetSectionFrac(kTracks[idx].sFrac);
    TrackBuild();
}

int TrackBuildSerial(void)
{
    return s_buildSerial;
}

int TrackSampleCount(void)
{
    return 0;
}

Vector3 TrackSamplePoint(int i)
{
    (void)i;
    return (Vector3){ 0.0f, 0.0f, 0.0f };
}

float TrackHalfWidth(void)
{
    return 0.0f;
}

float TrackProgressAt(float x, float z, float *distOut)
{
    if (IsJaponTrack()) return JaponProgressAt(x, z, distOut);
    return TrackModelProgressAt(x, z, distOut);
}

void TrackProgressReset(void)
{
    if (IsJaponTrack()) {
        JaponProgressReset();
        return;
    }
    TrackModelProgressReset();
}

float TrackLapLength(void)
{
    if (IsJaponTrack()) return JaponRoadLength();
    return TrackModelLapLength();
}
