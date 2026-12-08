/* world_traffic_qa: QA del trafico NPC del Mundo (#23, patron M7 de japon.c).
   Verifica flota, modos via SelectApplyRaceAmbience (OFF/AUTO/DENSO), presencia
   en via (distancia a la trazada), movimiento temporal, reciclado cerca del
   oyente y valores finitos. usage: world_traffic_qa */
#include "raylib.h"
#include "track.h"
#include "world.h"
#include "japon.h"
#include "select.h"
#include "save.h"
#include <math.h>
#include <stdio.h>

static int fails = 0;

static void Check(const char *nombre, bool ok, const char *detalle)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", nombre, detalle);
    if (!ok) fails++;
}

static float DistNearestSample(Vector3 p, int *idxOut)
{
    int n = WorldRouteCount();
    float best = 1e9f;
    int bi = 0;
    for (int i = 0; i < n; i++) {
        Vector3 q = WorldRoutePoint(i);
        float dx = q.x - p.x, dz = q.z - p.z;
        float d = sqrtf(dx * dx + dz * dz);
        if (d < best) { best = d; bi = i; }
    }
    if (idxOut) *idxOut = bi;
    return best;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "world_traffic_qa");
    SetTargetFPS(60);
    SaveInit();

    TrackSelect(2); /* Mundo (prototipo) */
    char buf[160];

    /* flota construida con el mundo */
    int n = WorldTrafficCount();
    snprintf(buf, sizeof(buf), "flota=%d", n);
    Check("flota NPC del Mundo construida (10)", n == 10, buf);

    /* OFF: puente select.c -> sin activos */
    SaveSetOptionInt("trafico_sel", 1);
    SelectApplyRaceAmbience();
    snprintf(buf, sizeof(buf), "enabled=%d activos=%d",
             (int)WorldTrafficEnabled(), WorldTrafficActiveCount());
    Check("OFF desactiva la flota del Mundo",
          !WorldTrafficEnabled() && WorldTrafficActiveCount() == 0, buf);

    /* AUTO: activos por hora (piso 3) */
    SaveSetOptionInt("trafico_sel", 0);
    SelectApplyRaceAmbience();
    int a = WorldTrafficActiveCount();
    snprintf(buf, sizeof(buf), "activos=%d densidad=%.2f", a,
             WorldTrafficDensity());
    Check("AUTO -> activos en [3,10] con densidad auto (d<0)",
          a >= 3 && a <= 10 && WorldTrafficDensity() < 0.0f, buf);

    /* DENSO: flota completa */
    SaveSetOptionInt("trafico_sel", 3);
    SelectApplyRaceAmbience();
    int d = WorldTrafficActiveCount();
    snprintf(buf, sizeof(buf), "activos=%d densidad=%.2f", d,
             WorldTrafficDensity());
    Check("DENSO -> 10 activos", d == 10, buf);

    /* movimiento vivo + en via + finito */
    Vector3 carPos = WorldRoutePoint(0);
    TrackSetListener(carPos);
    Vector3 p0[10];
    for (int i = 0; i < 10; i++) p0[i] = WorldTrafficPos(i);
    for (int f = 0; f < 120; f++) WorldTrafficTick(1.0f / 60.0f);

    int enVia = 0, seMueven = 0, finitos = 0;
    float maxD = 0.0f;
    for (int i = 0; i < 10; i++) {
        Vector3 p1 = WorldTrafficPos(i);
        bool fin = isfinite(p1.x) && isfinite(p1.y) && isfinite(p1.z);
        if (fin) finitos++;
        float ds = sqrtf((p1.x - p0[i].x) * (p1.x - p0[i].x) +
                         (p1.z - p0[i].z) * (p1.z - p0[i].z));
        if (ds > 0.5f) seMueven++;
        int idx = -1;
        float dd = DistNearestSample(p1, &idx);
        if (dd > maxD) maxD = dd;
        if (dd <= 3.4f) enVia++;
    }
    snprintf(buf, sizeof(buf), "enVia=%d/10 maxDist=%.2f m", enVia, maxD);
    Check("todos los activos en via (<=3.4 m de la trazada)", enVia == 10, buf);
    snprintf(buf, sizeof(buf), "seMueven=%d/10 tras 120 ticks", seMueven);
    Check("trafico se mueve con WorldTrafficTick (>=4 coches)", seMueven >= 4,
          buf);
    snprintf(buf, sizeof(buf), "finitos=%d/10", finitos);
    Check("posiciones finitas (sin NaN)", finitos == 10, buf);

    /* colision jugador-trafico: circulo contra activo si, punto libre no,
     * OFF no */
    Vector3 hitPos = WorldTrafficPos(0);
    hitPos.x += 1.0f; /* offset 1 m: rama real (no degenerada) */
    Vector2 nrm;
    float pen = 0.0f;
    bool hitActivo = WorldWallHit(hitPos, 1.0f, &nrm, &pen);
    snprintf(buf, sizeof(buf), "hit=%d pen=%.2f n=(%.2f,%.2f)",
             (int)hitActivo, pen, nrm.x, nrm.y);
    Check("colision contra coche activo (radio 1.0)",
          hitActivo && pen > 0.0f && pen < 2.3f && isfinite(nrm.x) &&
              isfinite(nrm.y),
          buf);

    int nR = WorldRouteCount();
    Vector3 libre = { 0 };
    bool libreEncontrado = false;
    for (int i = 0; i < nR && !libreEncontrado; i++) {
        Vector3 q = WorldRoutePoint(i);
        bool cerca = false;
        for (int j = 0; j < 10; j++) {
            Vector3 c = WorldTrafficPos(j);
            float dd = sqrtf((q.x - c.x) * (q.x - c.x) +
                             (q.z - c.z) * (q.z - c.z));
            if (dd < 6.0f) { cerca = true; break; }
        }
        if (!cerca) {
            libre = q;
            libreEncontrado = true;
        }
    }
    bool libreOK = libreEncontrado &&
                   !WorldWallHit(libre, 1.0f, &nrm, &pen);
    snprintf(buf, sizeof(buf), "punto libre=%d", (int)libreOK);
    Check("sin colision en punto de via libre", libreOK, buf);

    WorldTrafficSetEnabled(false);
    bool offOK = !WorldWallHit(hitPos, 1.0f, &nrm, &pen);
    Check("OFF sin colision", offOK, "");
    WorldTrafficSetEnabled(true);
    WorldTrafficSetDensity(1.0f);

    /* reciclado: oyente al final de la etapa, activos cerca de el */
    int nS = WorldRouteCount();
    Vector3 fin = WorldRoutePoint(nS - 1);
    fin.y += 1.0f;
    TrackSetListener(fin);
    for (int f = 0; f < 30; f++) WorldTrafficTick(1.0f / 60.0f);
    int cerca = 0;
    float maxL = 0.0f;
    for (int i = 0; i < 10; i++) {
        Vector3 p1 = WorldTrafficPos(i);
        float dl = sqrtf((p1.x - fin.x) * (p1.x - fin.x) +
                         (p1.z - fin.z) * (p1.z - fin.z));
        if (dl <= 700.0f) cerca++;
        if (dl > maxL) maxL = dl;
    }
    snprintf(buf, sizeof(buf), "cerca=%d/10 maxDistOyente=%.1f m", cerca, maxL);
    Check("reciclado: activos a <=700 m del oyente tras avanzar", cerca >= 6,
          buf);

    /* M7xM12: prudencia con lluvia (moderacion de marcha, patron japon.c) */
    /* M7xM12: prudencia con lluvia (moderacion de marcha, patron japon.c).
     * Los ticks con teletransporte (reciclado, salto >3 m) se descartan:
     * el reciclado resetea spd=base y contaminaria la media. */
    TrackSetListener(fin);
    JaponSetRain(0.0f);
    for (int f = 0; f < 120; f++) WorldTrafficTick(1.0f / 60.0f);
    float distSeco = 0.0f;
    int ticksSeco = 0;
    for (int f = 0; f < 240; f++) {
        Vector3 pa[10], pb[10];
        for (int i = 0; i < 10; i++) pa[i] = WorldTrafficPos(i);
        WorldTrafficTick(1.0f / 60.0f);
        float salto = 0.0f, sum = 0.0f;
        for (int i = 0; i < 10; i++) {
            pb[i] = WorldTrafficPos(i);
            float d = sqrtf((pb[i].x - pa[i].x) * (pb[i].x - pa[i].x) +
                            (pb[i].z - pa[i].z) * (pb[i].z - pa[i].z));
            if (d > salto) salto = d;
            sum += d;
        }
        if (salto <= 3.0f) { distSeco += sum; ticksSeco++; }
    }
    JaponSetRain(1.0f);
    for (int f = 0; f < 120; f++) WorldTrafficTick(1.0f / 60.0f);
    float distLluvia = 0.0f;
    int ticksLluvia = 0;
    for (int f = 0; f < 240; f++) {
        Vector3 pa[10], pb[10];
        for (int i = 0; i < 10; i++) pa[i] = WorldTrafficPos(i);
        WorldTrafficTick(1.0f / 60.0f);
        float salto = 0.0f, sum = 0.0f;
        for (int i = 0; i < 10; i++) {
            pb[i] = WorldTrafficPos(i);
            float d = sqrtf((pb[i].x - pa[i].x) * (pb[i].x - pa[i].x) +
                            (pb[i].z - pa[i].z) * (pb[i].z - pa[i].z));
            if (d > salto) salto = d;
            sum += d;
        }
        if (salto <= 3.0f) { distLluvia += sum; ticksLluvia++; }
    }
    JaponSetRain(0.0f);
    float vSeco = distSeco / (ticksSeco > 0 ? ticksSeco : 1);
    float vLluvia = distLluvia / (ticksLluvia > 0 ? ticksLluvia : 1);
    snprintf(buf, sizeof(buf), "vSeco=%.2f m/tick vLluvia=%.2f m/tick "
             "ratio=%.2f", vSeco, vLluvia, vLluvia / (vSeco + 1e-6f));
    Check("lluvia modera la marcha del trafico (vLluvia < 0.9*vSeco)",
          vLluvia < 0.9f * vSeco, buf);

    CloseWindow();
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
