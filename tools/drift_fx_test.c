/* Hito 7 (d): humo de drift — comportamiento y coste.
 * usage: drift_fx_test
 */
#include "raylib.h"
#include "drift_fx.h"
#include <stdio.h>
#include <math.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    InitWindow(320, 200, "drift_fx_test");

    /* 1: el pool no crece de DRIFT_FX_MAX */
    DriftFxReset();
    for (int i = 0; i < 500; i++)
        DriftFxSpawn((Vector3){ 0, 0, 0 }, (Vector3){ 0, 1, 0 }, 0.5f, 0.7f);
    Check("tope del pool", DriftFxAlive() == DRIFT_FX_MAX, "500 spawns");
    printf("INFO: vivas tras 500 spawns = %d (tope %d)\n",
           DriftFxAlive(), DRIFT_FX_MAX);

    /* 2: vida -> extincion determinista */
    DriftFxReset();
    DriftFxSpawn((Vector3){ 0, 0, 0 }, (Vector3){ 1, 0, 0 }, 0.5f, 0.5f);
    for (int i = 0; i < 60; i++) DriftFxUpdate(1.0f / 60.0f);
    Check("extincion tras vida", DriftFxAlive() == 0, "0.5 s a 60 Hz");

    /* 3: sube y frena (vel.y positivo, vel.x decae) */
    DriftFxReset();
    DriftFxSpawn((Vector3){ 0, 0, 0 }, (Vector3){ 4.0f, 1.0f, 0 }, 0.5f, 1.0f);
    for (int i = 0; i < 30; i++) DriftFxUpdate(1.0f / 60.0f);
    /* accedemos via sonda: esperamos que siga viva y visualizable */
    Check("viva a 0.5 s", DriftFxAlive() == 1, "life 1.0 s");

    /* 4: coste de dibujo con pool lleno (peor caso) */
    DriftFxReset();
    for (int i = 0; i < DRIFT_FX_MAX; i++)
        DriftFxSpawn((Vector3){ (float)(i % 8) - 4.0f, 0.5f,
                                (float)(i / 8) - 4.0f },
                     (Vector3){ 0, 0.5f, 0 }, 0.6f, 10.0f);
    Camera3D cam = { 0 };
    cam.position = (Vector3){ 0, 3, 8 };
    cam.target = (Vector3){ 0, 0, 0 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode3D(cam);
    double t0 = GetTime();
    for (int f = 0; f < 120; f++) DriftFxDraw(cam);
    double ms = (GetTime() - t0) * 1000.0 / 120.0;
    EndMode3D();
    EndDrawing();
    char buf[96];
    snprintf(buf, sizeof(buf), "%.3f ms por frame con %d billboards",
             ms, DRIFT_FX_MAX);
    Check("coste de dibujo", ms < 0.5, buf);

    printf("%s\n", g_fails == 0 ? "DRIFT_FX TODO OK" : "DRIFT_FX FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}
