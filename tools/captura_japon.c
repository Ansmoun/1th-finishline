#define _POSIX_C_SOURCE 200809L
/* Captura de QA visual del mundo japon (headless, RLSW).
 * Uso: ./captura_japon <nombre_base> <hora 0-24> [lluvia 0-1]
 * Genera build/<nombre_base>_town.png, _town2.png y _touge.png.
 * (el renderer software del sandbox intercambia R/B: leer con swap) */
#include "japon.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/car.h"
#include "../include/model.h"
#include "rlgl.h"

/* B8/#30: coche proxy del jugador para el modo faros (frenando) */
static Car s_proxyCar;
static bool s_proxyOn = false;
static ModelSlot s_slots[MODEL_ARRAY_CAP];
static int s_curSlot = -1;
static bool s_modelsLoaded = false;

/* A3: dibuja el proxy con el modelo real si esta cargado (patron
 * DrawCarSlot de main.c), si no, la caja de CarDraw */
static void ProxyDrawBody(void)
{
    if (s_modelsLoaded && s_curSlot >= 0 && s_slots[s_curSlot].loaded) {
        const ModelSlot *s = &s_slots[s_curSlot];
        rlPushMatrix();
        rlTranslatef(s_proxyCar.position.x,
                     s_proxyCar.position.y + s->yOffset, s_proxyCar.position.z);
        rlRotatef(s_proxyCar.yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlRotatef(s_proxyCar.pitch * RAD2DEG, 1.0f, 0.0f, 0.0f);
        rlRotatef(s_proxyCar.roll * RAD2DEG, 0.0f, 0.0f, 1.0f);
        rlRotatef(s->yawOffset * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(s->scale, s->scale, s->scale);
        ModelDrawBody(s, (Vector3) { s->ox, s->oy, s->oz }, WHITE);
        ModelDrawWheels((ModelSlot *)s, (Vector3) { s->ox, s->oy, s->oz },
                        s_proxyCar.steerAngle, s_proxyCar.wheelSpin,
                        -s_proxyCar.sus_deflF, -s_proxyCar.sus_deflR);
        /* Hito 2: A/B de tuning (spoiler GLB/rines) en el mismo transform */
        TuningDraw((ModelSlot *)s);
        rlPopMatrix();
        return;
    }
    CarDraw(&s_proxyCar);
}

/* Hito 6 (rec. 2): la camara activa, para los billboards de faro */
static Camera3D s_extraCam;

static void ExtraDraw(void)
{
    if (!s_proxyOn) return;
    ProxyDrawBody();
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    CarLightsDraw(&s_proxyCar, nightF);
    CarFlaresDraw(&s_proxyCar, nightF, s_extraCam);
}

static int s_forcedSlot = -1; /* -1 = ModelLoadPreferred (evo9/brz) */

static void ProxyLoadModel(void)
{
    if (s_modelsLoaded) return;
    ModelInitSlots(s_slots);
    if (s_forcedSlot >= 0 && s_forcedSlot < MODEL_COUNT
        && ModelLoadSlot(s_slots, s_forcedSlot)) {
        s_curSlot = s_forcedSlot;
    } else {
        ModelLoadPreferred(s_slots, &s_curSlot);
    }
    s_modelsLoaded = true;
    /* Hito 2: forzar tuning del proxy por entorno (A/B de capturas):
       JPN_TUNE_SPOILER=N cicla N veces desde oem (0 = sin pieza),
       JPN_TUNE_WSET=S aplica el set de ruedas S (12-16 = rines GLB). */
    {
        ModelSlot *sl = (s_curSlot >= 0) ? &s_slots[s_curSlot] : NULL;
        const char *esp = getenv("JPN_TUNE_SPOILER");
        const char *ews = getenv("JPN_TUNE_WSET");
        if (sl != NULL && sl->loaded) {
            if (esp != NULL) {
                int n = atoi(esp);
                for (int i = 0; i < n; i++) TuningCycleSpoiler(sl);
            }
            if (ews != NULL && atoi(ews) > 0) {
                int ws = atoi(ews);
                int ok = TuningApplyWheelSet(sl, ws);
                int tris = 0, meshes = 0;
                for (int k = 0; k < sl->wheelCount; k++)
                    for (int mi = 0; mi < sl->wheelM[k].meshCount; mi++) {
                        meshes++;
                        tris += sl->wheelM[k].meshes[mi].triangleCount;
                    }
                printf("TUNING WSET %d: ok=%d wheelSet=%d ruedas=%d mallas=%d tris=%d\n",
                       ws, ok, sl->tuning.wheelSet, sl->wheelCount, meshes, tris);
            }
        }
    }
}

static void Shot(const char *base, const char *suf, Camera3D cam, Vector3 lis)
{
    JaponSetListener(lis);
    /* el horneado de chunks es progresivo: calentar antes de capturar */
    int warm = 90;
    {
        const char *we = getenv("JPN_WARM");
        if (we) warm = atoi(we);
    }
    for (int w = 0; w < warm; w++) {
        BeginDrawing();
        ClearBackground(JaponGetSkyColor());
        BeginMode3D(cam);
        JaponDraw();
        EndMode3D();
        EndDrawing();
    }
    BeginDrawing();
    ClearBackground(JaponGetSkyColor());
    BeginMode3D(cam);
    s_extraCam = cam;
    JaponDraw();
    ExtraDraw();
    EndMode3D();
    EndDrawing();
    char path[256];
    snprintf(path, sizeof(path), "build/%s_%s.png", base, suf);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    printf("CAPTURA: %s\n", path);
}

static void CamAt(Camera3D *cam, Vector3 p, Vector3 q)
{
    float yaw = atan2f(q.x - p.x, q.z - p.z);
    cam->position = (Vector3) { p.x - sinf(yaw) * 13.0f, p.y + 4.6f,
                                p.z - cosf(yaw) * 13.0f };
    cam->target = (Vector3) { p.x + sinf(yaw) * 34.0f, p.y + 1.6f,
                              p.z + cosf(yaw) * 34.0f };
}

int main(int argc, char **argv)
{
    const char *base = (argc > 1) ? argv[1] : "qa";
    float hours = (argc > 2) ? (float)atof(argv[2]) : 21.5f;
    float rain = (argc > 3) ? (float)atof(argv[3]) : -1.0f;
    if (argc > 8) s_forcedSlot = atoi(argv[8]); /* slot del coche proxy (tras el sufijo del modo freno) */
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(960, 540, "captura_japon");
    SetTargetFPS(60);
    if (!JaponLoadData()) {
        printf("FAIL: JaponLoadData\n");
        CloseWindow();
        return 1;
    }
    if (!JaponBuild()) {
        printf("FAIL: JaponBuild\n");
        JaponDataUnload();
        CloseWindow();
        return 1;
    }
    float dd = (argc > 6) ? (float)atof(argv[6]) : 1400.0f;
    JaponSetDrawDistance(dd);
    JaponSetTimeOfDay(hours);
    if (rain >= 0.0f) JaponSetRain(rain);
    int n = JaponRouteCount();
    printf("ruta %.1f km | %d puntos | hora %.1f | lluvia %.2f\n",
           JaponRoadLength() / 1000.0f, n, hours, (rain >= 0.0f) ? rain : 0.0f);
    if (n < 16) {
        printf("FAIL: ruta vacia\n");
        JaponUnload();
        CloseWindow();
        return 1;
    }
    if (argc > 4 && strcmp(argv[4], "senal") == 0) {
        /* B7: encuadre de una senal vertical concreta: camara en la via,
         * 8 m antes del punto mas cercano a la senal, mirando a la placa */
        float px = (float)atof(argv[5]);
        float pz = (argc > 6) ? (float)atof(argv[6]) : px;
        float yaw = 0.0f;
        Vector3 rp = JaponRespawnNearest(px, pz, &yaw);
        float fx = sinf(yaw), fz = cosf(yaw);
        Vector3 eye = { rp.x - fx * 8.0f, rp.y + 1.6f, rp.z - fz * 8.0f };
        Vector3 t = { px, rp.y + 2.2f, pz };
        Camera3D c5 = { 0 };
        c5.fovy = 55.0f;
        c5.projection = CAMERA_PERSPECTIVE;
        c5.up = (Vector3) { 0, 1, 0 };
        c5.position = eye;
        c5.target = t;
        Shot(base, (argc > 7) ? argv[7] : "senal", c5, eye);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    if (argc > 4 && strcmp(argv[4], "punto") == 0) {
        float px = (float)atof(argv[5]);
        float pz = (argc > 6) ? (float)atof(argv[6]) : px;
        Vector3 p = JaponRespawnNearest(px, pz, NULL);
        Vector3 q = JaponRespawnNearest(p.x + 16.0f, p.z + 16.0f, NULL);
        Camera3D c2 = { 0 };
        c2.fovy = 62.0f;
        c2.projection = CAMERA_PERSPECTIVE;
        c2.up = (Vector3) { 0, 1, 0 };
        CamAt(&c2, p, q);
        Shot(base, (argc > 7) ? argv[7] : "punto", c2, p);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }

    Camera3D cam = { 0 };
    cam.fovy = 62.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.up = (Vector3) { 0, 1, 0 };
    /* modo farola: captura a pie de una farola real (QA charcos de luz) */
    if (argc > 4 && strcmp(argv[4], "lampara") == 0) {
        int li = -1;
        for (int i = 0; i < JaponFurnitureCount(); i++) {
            int k = 0;
            JaponFurniturePos(i, &k);
            if (k != 0) continue;
            li = i;
            break;
        }
        if (li < 0) {
            printf("FAIL: sin farolas\n");
            JaponUnload();
            CloseWindow();
            return 1;
        }
        int kd = 0;
        Vector3 lp = JaponFurniturePos(li, &kd);
        Vector3 q2 = JaponRespawnNearest(lp.x + 30.0f, lp.z + 30.0f, NULL);
        Camera3D c3 = { 0 };
        c3.fovy = 62.0f;
        c3.projection = CAMERA_PERSPECTIVE;
        c3.up = (Vector3) { 0, 1, 0 };
        CamAt(&c3, lp, q2);
        Shot(base, "lampara", c3, lp);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    /* modo trafico: camara trasera a un coche NPC real (QA luces C5 con
     * lluvia diurna): apunta 10 m por delante del coche porque los warm
     * frames de Shot avanzan la sim y el coche llega al punto de mira */
    if (argc > 4 && strcmp(argv[4], "trafico") == 0) {
        int nT = JaponTrafficCount();
        if (nT < 1) {
            printf("FAIL: sin trafico\n");
            JaponUnload();
            CloseWindow();
            return 1;
        }
        Vector3 tp = JaponTrafficPos(0);
        int bi = 0;
        float bd = 1e18f;
        for (int j = 0; j < n; j += 4) {
            Vector3 p = JaponRoutePoint(j);
            float dx = p.x - tp.x, dz = p.z - tp.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < bd) { bd = d2; bi = j; }
        }
        Vector3 pa = JaponRoutePoint(bi);
        Vector3 pb = JaponRoutePoint((bi + 2 < n) ? bi + 2 : 0);
        float yaw = atan2f(pb.x - pa.x, pb.z - pa.z);
        Vector3 aim = { tp.x + sinf(yaw) * 10.0f, tp.y, tp.z + cosf(yaw) * 10.0f };
        Camera3D c5 = { 0 };
        c5.fovy = 62.0f;
        c5.projection = CAMERA_PERSPECTIVE;
        c5.up = (Vector3) { 0, 1, 0 };
        c5.position = (Vector3) { aim.x - sinf(yaw) * 40.0f, aim.y + 3.0f,
                                  aim.z - cosf(yaw) * 40.0f };
        c5.target = aim;
        printf("trafico: coche0 %.1f %.1f | aim %.1f %.1f | ruta pt %d\n",
               tp.x, tp.z, aim.x, aim.z, bi);
        Shot(base, "trafico", c5, tp);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    /* modo vista: camara en la cresta mas alta mirando ~350 m adelante por
     * la trazada (QA de niebla en linea de vision larga: la bruma debe
     * manifestarse en el valle, no solo en vista corta de pueblo) */
    if (argc > 4 && strcmp(argv[4], "vista") == 0) {
        int best = 0;
        float bh = -1e9f;
        for (int ci = 0; ci < JaponCrestCount(); ci++) {
            Vector3 cp = JaponCrestPos(ci);
            if (cp.y > bh) { bh = cp.y; best = ci; }
        }
        /* punto de ruta mas cercano a la cresta */
        int ci0 = 0;
        float cd = 1e18f;
        for (int i = 0; i < n; i++) {
            Vector3 p = JaponRoutePoint(i);
            float dx = p.x - JaponCrestPos(best).x;
            float dz = p.z - JaponCrestPos(best).z;
            float d2 = dx * dx + dz * dz;
            if (d2 < cd) { cd = d2; ci0 = i; }
        }
        int ahead = (ci0 + 44 < n) ? ci0 + 44 : n - 1;
        Vector3 p = JaponRoutePoint(ci0);
        Vector3 q = JaponRoutePoint(ahead);
        Camera3D c7 = { 0 };
        c7.fovy = 55.0f;
        c7.projection = CAMERA_PERSPECTIVE;
        c7.up = (Vector3) { 0, 1, 0 };
        c7.position = (Vector3) { p.x, p.y + 1.6f, p.z };
        c7.target = (Vector3) { q.x, q.y + 1.0f, q.z };
        printf("vista: cresta %d y=%.1f | pt %d -> %d\n", best, bh, ci0,
               ahead);
        Shot(base, (argc > 7) ? argv[7] : "vista", c7, p);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    /* modo horquilla: captura en la curva de radio minimo (chevrones B5) */
    if (argc > 4 && strcmp(argv[4], "horquilla") == 0) {
        int hi = -1;
        float bestR = 1e9f;
        for (int i = 2; i + 2 < n; i++) {
            Vector3 a = JaponRoutePoint(i - 2);
            Vector3 b = JaponRoutePoint(i + 2);
            Vector3 m = JaponRoutePoint(i);
            float chL = sqrtf((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
            float Dl = sqrtf((b.x - 2.0f * m.x + a.x) * (b.x - 2.0f * m.x + a.x) +
                             (b.z - 2.0f * m.z + a.z) * (b.z - 2.0f * m.z + a.z));
            if (chL < 1e-4f || Dl < 1e-5f) continue;
            float r = chL * chL / (8.0f * Dl);
            if (r < bestR) { bestR = r; hi = i; }
        }
        if (hi < 0) {
            printf("FAIL: sin curvas\n");
            JaponUnload();
            CloseWindow();
            return 1;
        }
        printf("horquilla: r=%.1f m | corte=%.2f m\n", bestR, JaponCutDepth(hi));
        Vector3 p = JaponRoutePoint(hi);
        Vector3 q = JaponRoutePoint((hi + 3 < n) ? hi + 3 : hi);
        Camera3D c4 = { 0 };
        c4.fovy = 62.0f;
        c4.projection = CAMERA_PERSPECTIVE;
        c4.up = (Vector3) { 0, 1, 0 };
        CamAt(&c4, p, q);
        Shot(base, (argc > 7) ? argv[7] : "horquilla", c4, p);
        printf("horquilla: muros=%d chevrones=%d\n",
               JaponEarthworksCount(), JaponChevronCount());
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    /* modo muro: camara sobre la via mirando de lado al corte (QA B5) */
    if (argc > 4 && strcmp(argv[4], "muro") == 0) {
        int xi = 0;
        float xd = -1.0f;
        for (int i = 0; i < n; i++) {
            float d = JaponCutDepth(i);
            if (d > xd) { xd = d; xi = i; }
        }
        Vector3 p = JaponRoutePoint(xi);
        Vector3 p2 = JaponRoutePoint((xi + 1 < n) ? xi + 1 : xi);
        float tx = p2.x - p.x, tz = p2.z - p.z;
        float ln = sqrtf(tx * tx + tz * tz);
        tx /= ln; tz /= ln;
        for (int side = -1; side <= 1; side += 2) {
            float rx = -tz * (float)side, rz = tx * (float)side;
            Camera3D c6 = { 0 };
            c6.fovy = 62.0f;
            c6.projection = CAMERA_PERSPECTIVE;
            c6.up = (Vector3) { 0, 1, 0 };
            c6.position = (Vector3) { p.x - rx * 2.0f, p.y + 2.4f, p.z - rz * 2.0f };
            c6.target = (Vector3) { p.x + rx * 24.0f, p.y + 1.2f, p.z + rz * 24.0f };
            Shot(base, (side < 0) ? "muroA" : "muroB", c6, p);
        }
        printf("muro: corte %.2f m en i=%d | muros=%d chevrones=%d\n",
               xd, xi, JaponEarthworksCount(), JaponChevronCount());
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    /* modo chev: camara 28 m antes de la horquilla mirando al chevron (QA B5) */
    if (argc > 4 && strcmp(argv[4], "chev") == 0) {
        int hi = -1;
        float bestR = 1e9f;
        for (int i = 2; i + 2 < n; i++) {
            Vector3 a = JaponRoutePoint(i - 2);
            Vector3 b = JaponRoutePoint(i + 2);
            Vector3 m = JaponRoutePoint(i);
            float chL = sqrtf((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
            float Dl = sqrtf((b.x - 2.0f * m.x + a.x) * (b.x - 2.0f * m.x + a.x) +
                             (b.z - 2.0f * m.z + a.z) * (b.z - 2.0f * m.z + a.z));
            if (chL < 1e-4f || Dl < 1e-5f) continue;
            float r = chL * chL / (8.0f * Dl);
            if (r < bestR) { bestR = r; hi = i; }
        }
        Vector3 p = JaponRoutePoint(hi);
        Vector3 p2 = JaponRoutePoint((hi + 1 < n) ? hi + 1 : hi);
        float tx = p2.x - p.x, tz = p2.z - p.z;
        float ln = sqrtf(tx * tx + tz * tz);
        tx /= ln; tz /= ln;
        for (int side = -1; side <= 1; side += 2) {
            float rx = -tz * (float)side, rz = tx * (float)side;
            Camera3D c7 = { 0 };
            c7.fovy = 62.0f;
            c7.projection = CAMERA_PERSPECTIVE;
            c7.up = (Vector3) { 0, 1, 0 };
            c7.position = (Vector3) { p.x - tx * 12.0f - rx * 1.0f,
                                      p.y + 2.2f, p.z - tz * 12.0f - rz * 1.0f };
            c7.target = (Vector3) { p.x + rx * 8.0f, p.y + 1.3f, p.z + rz * 8.0f };
            Shot(base, (side < 0) ? "chevA" : "chevB", c7, p);
        }
        printf("chev: r=%.1f m en i=%d | muros=%d chevrones=%d\n",
               bestR, hi, JaponEarthworksCount(), JaponChevronCount());
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    /* modo corte: captura donde el terreno mas corta la via (muros B5) */
    if (argc > 4 && strcmp(argv[4], "corte") == 0) {
        int xi = 0;
        float xd = -1.0f;
        for (int i = 0; i < n; i++) {
            float d = JaponCutDepth(i);
            if (d > xd) { xd = d; xi = i; }
        }
        printf("corte: %.2f m en i=%d\n", xd, xi);
        Vector3 p = JaponRoutePoint(xi);
        Vector3 q = JaponRoutePoint((xi + 3 < n) ? xi + 3 : xi);
        Camera3D c5 = { 0 };
        c5.fovy = 62.0f;
        c5.projection = CAMERA_PERSPECTIVE;
        c5.up = (Vector3) { 0, 1, 0 };
        CamAt(&c5, p, q);
        Shot(base, (argc > 7) ? argv[7] : "corte", c5, p);
        printf("corte: muros=%d chevrones=%d\n",
               JaponEarthworksCount(), JaponChevronCount());
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }
    const float twc[2][2] = { { 4901.67f, 9626.65f }, { 479.09f, 20714.73f } };
    const char *suf[2] = { "town", "town2" };
    for (int t = 0; t < 2; t++) {
        int bi = 0;
        float bd = 1e18f;
        for (int i = 0; i < n; i += 4) {
            Vector3 p = JaponRoutePoint(i);
            float dx = p.x - twc[t][0], dz = p.z - twc[t][1];
            float d2 = dx * dx + dz * dz;
            if (d2 < bd) { bd = d2; bi = i; }
        }
        Vector3 p = JaponRoutePoint(bi);
        Vector3 q = JaponRoutePoint((bi + 2 < n) ? bi + 2 : 0);
        CamAt(&cam, p, q);
        Shot(base, suf[t], cam, p);
    }
    int ti = 0;
    float bAlt = -1e9f;
    for (int i = 0; i < n; i += 4) {
        Vector3 p = JaponRoutePoint(i);
        float dT1 = fabsf(p.x - twc[0][0]) + fabsf(p.z - twc[0][1]);
        float dT2 = fabsf(p.x - twc[1][0]) + fabsf(p.z - twc[1][1]);
        if (dT1 < 900.0f || dT2 < 1700.0f) continue;
        if (p.y > bAlt) { bAlt = p.y; ti = i; }
    }
    Vector3 p = JaponRoutePoint(ti);
    Vector3 q = JaponRoutePoint((ti + 2 < n) ? ti + 2 : 0);
    CamAt(&cam, p, q);
    printf("touge: %.1f %.1f alt %.1f m\n", p.x, p.z, p.y);
    Shot(base, "touge", cam, p);

    /* modo faros: captura nocturna con el proxy del jugador frenando y un
     * rival delante (charcos de luz + emisivos, QA B8/#30) */
    /* B4: modo freno — camara trasera al proxy frenando de noche; verifica
     * luces de freno emisivas + halo + charco rojo en el asfalto */
    if (argc > 4 && strcmp(argv[4], "freno") == 0) {
        Vector3 q = JaponStartPos();
        CarInit(&s_proxyCar);
        s_proxyCar.position = q;
        s_proxyCar.yaw = JaponStartYaw();
        CarTestSetInputs(&s_proxyCar, 0.0f, 0.0f, 1.0f, 0.0f);
        ProxyLoadModel();
        s_proxyOn = true;
        Camera3D cb = { 0 };
        cb.fovy = 62.0f;
        cb.projection = CAMERA_PERSPECTIVE;
        cb.up = (Vector3) { 0, 1, 0 };
        float fx = sinf(s_proxyCar.yaw), fz = cosf(s_proxyCar.yaw);
        /* Hito 2: distancia de camara ajustable para el A/B de piezas
           (JPN_CAM_DIST, por defecto 7.5 m) */
        float camDist = 7.5f;
        {
            const char *cd = getenv("JPN_CAM_DIST");
            if (cd != NULL && atof(cd) > 1.0f) camDist = (float)atof(cd);
        }
        /* Hito 2: desplazamiento lateral (JPN_CAM_SIDE, en metros sobre el
           eje derecho del coche) para ver las caras exteriores de los rines */
        float camSide = 0.0f;
        {
            const char *cs = getenv("JPN_CAM_SIDE");
            if (cs != NULL) camSide = (float)atof(cs);
        }
        float rx = cosf(s_proxyCar.yaw), rz = -sinf(s_proxyCar.yaw);
        cb.position = (Vector3) { q.x + fx * camDist + rx * camSide,
                                  q.y + 2.2f,
                                  q.z + fz * camDist + rz * camSide };
        cb.target = (Vector3) { q.x, q.y + 0.6f, q.z };
        Shot(base, (argc > 7) ? argv[7] : "freno", cb, q);
        s_proxyOn = false;
        printf("freno: proxy en %.1f %.1f\n", q.x, q.z);
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }

    /* A3: modo cresta — el proxy rueda sobre el crestal de la ruta y se
     * captura de lado; la suspension debe dejar el cuerpo flotando un
     * instante sobre la cresta (rel = cuerpo - suelo - 0.5 > 0) */
    if (argc > 4 && strcmp(argv[4], "cresta") == 0) {
        int ci = (argc > 5) ? atoi(argv[5]) : 2453;
        Vector3 p0 = JaponRoutePoint(ci - 1);
        Vector3 p2 = JaponRoutePoint(ci + 2);
        CarInit(&s_proxyCar);
        s_proxyCar.position = p0;
        s_proxyCar.yaw = atan2f(p2.x - p0.x, p2.z - p0.z);
        Car bestCar = s_proxyCar;
        float bestRel = 0.0f;
        for (float t = 0.0f; t < 1.9f; t += 1.0f / 60.0f) {
            Vector3 cf = CarForward(&s_proxyCar);
            Vector3 cr = CarRight(&s_proxyCar);
            float gY = JaponHeightAt(s_proxyCar.position.x, s_proxyCar.position.z);
            float hF = JaponHeightAt(s_proxyCar.position.x + cf.x * 1.31f,
                                    s_proxyCar.position.z + cf.z * 1.31f);
            float hR = JaponHeightAt(s_proxyCar.position.x - cf.x * 1.31f,
                                    s_proxyCar.position.z - cf.z * 1.31f);
            float sX, sZ;
            JaponSlopeAt(s_proxyCar.position.x, s_proxyCar.position.z, &sX, &sZ);
            CarSetTerrain(&s_proxyCar, gY, sX * cf.x + sZ * cf.z,
                          sX * cr.x + sZ * cr.z, atan2f(hF - hR, 2.62f), 0.0f,
                          true);
            CarTestSetInputs(&s_proxyCar, 0.0f, 0.25f, 0.0f, 0.0f);
            CarTestStep(&s_proxyCar, 1.0f / 60.0f);
            float gYf = JaponHeightAt(s_proxyCar.position.x, s_proxyCar.position.z);
            float relF = s_proxyCar.position.y - (gYf + 0.5f);
            if (relF > bestRel && relF < 0.45f) {
                bestRel = relF;
                bestCar = s_proxyCar;
            }
        }
        s_proxyCar = bestCar;
        ProxyLoadModel();
        float gY = JaponHeightAt(s_proxyCar.position.x, s_proxyCar.position.z);
        float rel = s_proxyCar.position.y - (gY + 0.5f);
        printf("cresta: cuerpo=%.2f suelo=%.2f rel=%+.3f m\n",
               s_proxyCar.position.y, gY, rel);
        s_proxyOn = true;
        float dx = p2.x - p0.x, dz = p2.z - p0.z;
        float dl = sqrtf(dx * dx + dz * dz);
        float sx = dz / dl, sz = -dx / dl;
        Camera3D cc = { 0 };
        cc.fovy = 55.0f;
        cc.projection = CAMERA_PERSPECTIVE;
        cc.up = (Vector3) { 0, 1, 0 };
        cc.position = (Vector3) { s_proxyCar.position.x + sx * 9.0f,
                                  s_proxyCar.position.y + 1.6f,
                                  s_proxyCar.position.z + sz * 9.0f };
        cc.target = (Vector3) { s_proxyCar.position.x,
                                s_proxyCar.position.y + 0.4f,
                                s_proxyCar.position.z };
        Shot(base, (argc > 6) ? argv[6] : "cresta", cc, s_proxyCar.position);
        s_proxyOn = false;
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }

    if (argc > 4 && strcmp(argv[4], "faros") == 0) {
        if (JaponRivalCount() < 1) {
            printf("FAIL: sin rivales\n");
        } else {
            Vector3 rp = JaponRivalPos(0);
            Vector3 behind = { rp.x + sinf(JaponRivalYaw(0)) * 10.0f,
                               rp.y,
                               rp.z + cosf(JaponRivalYaw(0)) * 10.0f };
            Vector3 q = JaponRespawnNearest(behind.x, behind.z, NULL);
            CarInit(&s_proxyCar);
            s_proxyCar.position = q;
            float yaw = atan2f(rp.x - q.x, rp.z - q.z);
            s_proxyCar.yaw = yaw;
            CarTestSetInputs(&s_proxyCar, 0.0f, 0.0f, 1.0f, 0.0f);
            s_proxyOn = true;
            Camera3D c8 = { 0 };
            c8.fovy = 62.0f;
            c8.projection = CAMERA_PERSPECTIVE;
            c8.up = (Vector3) { 0, 1, 0 };
            CamAt(&c8, q, rp);
            Shot(base, (argc > 7) ? argv[7] : "faros", c8, q);
            s_proxyOn = false;
            printf("faros: proxy en %.1f %.1f, rival en %.1f %.1f\n",
                   q.x, q.z, rp.x, rp.z);
        }
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }

    /* modo carrera: 60 s de simulacion (rivales con fisica + trafico) con
     * camara persecucion tras el rival 0; 3 capturas (QA B9 #15/#23) */
    if (argc > 4 && strcmp(argv[4], "carrera") == 0) {
        if (JaponRivalCount() < 1) {
            printf("FAIL: sin rivales\n");
        } else {
            Camera3D c9 = { 0 };
            c9.fovy = 62.0f;
            c9.projection = CAMERA_PERSPECTIVE;
            c9.up = (Vector3) { 0, 1, 0 };
            float dt = 1.0f / 60.0f;
            int shotIdx = 0;
            int brakeF = 0;
            bool brakeShot = false;
            for (int f = 0; f < 10800; f++) {
                JaponTrafficTick(dt);
                /* B9: al llegar a la horquilla de la ruta (pt 2168, R~15 m,
                 * s~17260 m), el rival frena ANTES de la curva: la 2ª captura
                 * salta al primer frenado fuerte y la 3ª pilla el centro */
                if (f == 700 && shotIdx == 1) {
                    JaponRivalTeleport(0, 17260.0f - 150.0f);
                    printf("teleport rival 0 a s=%.0f (horquilla en 17260)\n",
                           17260.0f - 150.0f);
                    /* pre-hornear chunks alrededor de la horquilla ANTES de
                     * la frenada (los warm frames de Shot tican la sim y
                     * desfasarian la captura) */
                    Vector3 cp = JaponRoutePoint(2168);
                    Camera3D cb = c9;
                    Vector3 prev = { cp.x + sinf(JaponRivalYaw(0)) * 30.0f,
                                     cp.y, cp.z + cosf(JaponRivalYaw(0)) * 30.0f };
                    CamAt(&cb, prev, cp);
                    JaponSetListener(cp);
                    setenv("JPN_WARM", "0", 1);
                    for (int w = 0; w < 90; w++) {
                        JaponTrafficTick(dt);
                        BeginDrawing();
                        ClearBackground(JaponGetSkyColor());
                        BeginMode3D(cb);
                        s_extraCam = cb;
                        JaponDraw();
                        ExtraDraw();
                        EndMode3D();
                        EndDrawing();
                    }
                    setenv("JPN_WARM", "8", 1);
                }
                if (shotIdx == 1 && !brakeShot) {
                    if (JaponRivalBrake(0) > 0.4f
                        && JaponRivalProgress(0) > 17150.0f) brakeShot = true;
                    else continue;
                }
                bool doShot = (shotIdx == 0 && f == 600)
                              || (shotIdx == 1 && brakeShot)
                              || (shotIdx == 2 && brakeShot
                                  && f == brakeF + 60);
                if (doShot) {
                    Vector3 rp = JaponRivalPos(0);
                    float chase = (shotIdx == 0) ? 30.0f : 12.0f;
                    Vector3 prev = { rp.x + sinf(JaponRivalYaw(0)) * chase,
                                     rp.y,
                                     rp.z + cosf(JaponRivalYaw(0)) * chase };
                    CamAt(&c9, prev, rp);
                    char suf[32];
                    snprintf(suf, sizeof(suf), "carrera%d", shotIdx);
                    Shot(base, suf, c9, rp);
                    if (shotIdx == 1) brakeF = f;
                    printf("carrera%d: t=%.0f s rival en %.1f %.1f v=%.1f freno=%.1f prog=%.0f\n",
                           shotIdx, f / 60.0f, rp.x, rp.z,
                           JaponRivalSpeed(0), JaponRivalBrake(0),
                           JaponRivalProgress(0));
                    shotIdx++;
                    if (shotIdx >= 3) break;
                }
            }
        }
        JaponUnload();
        CloseWindow();
        printf("captura_japon OK\n");
        return 0;
    }

    printf("arboles3d=%d\n", JaponTree3DCount());
    JaponUnload();
    CloseWindow();
    printf("captura_japon OK\n");
    return 0;
}
