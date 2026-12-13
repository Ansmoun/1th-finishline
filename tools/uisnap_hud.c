/* uisnap_hud: verificacion U13/U2 del stack completo de HUD en carrera
   (strip, lap panel, money, minimapa, rival, SP, resultados, speedo) a una
   resolucion dada, con el escalado de UI activo. usage:
   uisnap_hud <w> <h> <out_prefix> */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "world.h"
#include "model.h"
#include "car.h"
#include "camera.h"
#include "rival.h"
#include "rival_car.h"
#include "hud.h"
#include "eventos.h"
#include "select.h"
#include "ui_core.h"
#include "save.h"
#include "options.h"
#include "economy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out_prefix>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]);
    int h = atoi(argv[2]);
    const char *prefix = argv[3];
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_hud");
    SaveInit();
    /* D3: respetar cluster_style persistido (como main.c:735) y permitir
       forzarlo por argv[5] para capturar los 3 estilos del cluster. */
    if (argc > 5)
        SaveSetOptionInt("cluster_style", atoi(argv[5]));
    OptionsApplyPersisted();

    /* mismo calculo que main.c (U13) */
    float uiS = (float)w / 960.0f;
    float uiSy = (float)h / 540.0f;
    if (uiSy < uiS) uiS = uiSy;
    if (uiS > 1.0f) uiS = 1.0f;
    if (uiS < 0.55f) uiS = 0.55f;
    UI_SetScale(uiS);

    /* modo japon: pista Akagi con el minimapa enriquecido (A9) */
    const bool japonMode = (argc > 4 && !strcmp(argv[4], "japon"));
    const bool mundoMode = (argc > 4 && !strcmp(argv[4], "mundo"));
    if (japonMode) TrackSelect(3);
    else if (mundoMode) TrackSelect(2);
    else TrackBuild();
    Car car;
    CarInit(&car);
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();
    /* verificacion de la barra de progreso C7: argv[6] = fraccion de
       ruta 0..1; teleporta el coche al punto correspondiente. */
    if ((japonMode || mundoMode) && argc > 6) {
        float frac = (float)atof(argv[6]);
        if (frac < 0.0f) frac = 0.0f;
        if (frac > 1.0f) frac = 1.0f;
        int n = japonMode ? JaponRouteCount() : WorldRouteCount();
        int idx = (int)(frac * (n - 1));
        car.position = japonMode ? JaponRoutePoint(idx)
                                 : WorldRoutePoint(idx);
        printf("progreso forzado %g -> punto %d/%d (%.1f, %.1f)\n", frac,
               idx, n, car.position.x, car.position.z);
    }
    car.absVel = 33.0f;
    car.velocityLocal.x = 33.0f;
    car.rpm = 5200.0f;
    car.gear = 4;

    ModelSlot slots[MODEL_ARRAY_CAP] = { 0 };
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    const RivalDef *rv = RivalForTrack(TrackName(TrackCurrent()));
    RivalCarStart(rv);
    RivalCarReset();
    ChaseCam cc;
    ChaseCamInit(&cc);
    ChaseCamSnap(&cc, &car);
    for (int i = 0; i < 240; i++)
        RivalCarUpdate(&car.position, 1.0f / 60.0f);
    HudSetSp(72.0f, 55.0f);

    /* panel de resultados con datos de duelo (el caso mas alto) */
    static ResultsInfo res;
    memset(&res, 0, sizeof(res));
    res.time = 83.45f;
    res.best = 79.90f;
    res.deltaBest = 3.55f;
    res.isRecord = false;
    res.pay.total = 650;
    res.pay.base = 100;
    res.pay.positionPayout = 500;
    res.pay.clean = 50;
    res.clean = true;
    res.driftPoints = 120.0f;
    res.clock = 5.0f;
    res.beatRival = true;
    if (rv) {
        snprintf(res.rivalName, sizeof(res.rivalName), "%s", rv->nombre);
        snprintf(res.rivalFrase, sizeof(res.rivalFrase), "%s", rv->reto);
        snprintf(res.rivalRetrato, sizeof(res.rivalRetrato), "%s", rv->retrato);
        res.rivalTime = 84.10f;
    }

    const bool sprintMode = (argc > 4 && !strcmp(argv[4], "sprint"));
    if (sprintMode) {
        EventosLoad();
        EventosArm("sprint_alpina1_mitad");
    }
    /* A7: modo drift - coche derrapando para capturar el panel J5 */
    const bool driftMode = (argc > 4 && !strcmp(argv[4], "drift"));
    if (driftMode) {
        car.drifting = true;
        car.driftAmount = 0.85f;
        car.t_slipDeg = 27.0f;
        for (int i = 0; i < 30; i++)
            Economy_DriftTick(true, 0.1f, 220.0f);
    }

    printf("diag: pista=%s idx=%d worldLen=%.1f\n", TrackName(TrackCurrent()),
           TrackCurrent(), WorldRoadLength());
    BeginDrawing();
    ClearBackground((Color){ 12, 12, 18, 255 });
    BeginMode3D(cc.cam);
    TrackDraw();
    RivalCarDraw();
    EndMode3D();
    DrawCarHUD(&car);
    DrawLapHud(&(LapHudInfo){
        .cur = 41.2f, .last = 83.45f, .best = 79.90f, .laps = 2,
        .cp = { true, true, false },
    });
    DrawMoneyHud(12500);
    if (sprintMode) {
        DrawEventGoalHud(&car.position);
        DrawSpFlashHud(true, 3.0f);
        res.sprint = true;
        res.objetivo = 95.0f;
        res.evWon = true;
        res.evReward = 400;
        DrawResultsHud(&res);
    } else if (japonMode) {
        /* sin panel de resultados: interesa ver el minimapa de Japon
           (ruta + POIs + mobiliario) en el contexto de carrera */
        DrawMinimap(&car.position, car.yaw);
        DrawRivalHud(&car.position);
        DrawDuelSpHud();
    } else {
        DrawMinimap(&car.position, car.yaw);
        DrawRivalHud(&car.position);
        DrawDuelSpHud();
        DrawResultsHud(&res);
    }
    EndDrawing();

    char path[256];
    snprintf(path, sizeof(path), "%s_hud_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    CloseWindow();
    printf("ok %s {%d,%d} rival=%s\n", path, w, h, rv ? rv->nombre : "(n/d)");
    return 0;
}
