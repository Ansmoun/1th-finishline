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

    /* 3b: marcas de derrape — tope, fade y coste */
    DriftFxReset();
    for (int i = 0; i < 300; i++)
        DriftMarkAdd((Vector3){ (float)i * 0.1f, 0.5f, 0.0f }, 0.3f, 1.0f);
    Check("tope de marcas", DriftMarkAlive() == DRIFT_MARK_MAX,
          "300 adds");
    for (int i = 0; i < 60; i++) DriftFxUpdate(1.0f / 60.0f);
    Check("marcas siguen vivas a 1 s", DriftMarkAlive() == DRIFT_MARK_MAX,
          "vida 25 s");
    for (int i = 0; i < 60 * 30; i++) DriftFxUpdate(1.0f / 60.0f);
    Check("marcas extintas a >25 s", DriftMarkAlive() == 0, "fade total");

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

    /* 4b: coste del batch de marcas con pool lleno */
    DriftFxReset();
    for (int i = 0; i < DRIFT_MARK_MAX; i++)
        DriftMarkAdd((Vector3){ (float)(i % 12) * 0.5f, 0.5f,
                                (float)(i / 12) * 0.5f },
                     0.2f * (float)i, 1.0f);
    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode3D(cam);
    t0 = GetTime();
    for (int f = 0; f < 120; f++) DriftMarkDraw();
    ms = (GetTime() - t0) * 1000.0 / 120.0;
    EndMode3D();
    EndDrawing();
    snprintf(buf, sizeof(buf), "%.3f ms por frame con %d marcas (1 draw call)",
             ms, DRIFT_MARK_MAX);
    Check("coste de marcas", ms < 0.2, buf);

    /* 5: queja admin 2026-12-12 (humo imperceptible): A/B por pixeles.
       Una nube fresca (t~0.1) frente a la camara debe encender muchos
       pixeles claros; la misma nube casi extinguida (t~0.85) deja
       bastante menos (el fade sigue existiendo). */
    {
        int W = GetScreenWidth(), H = GetScreenHeight();
        Camera3D c2 = { 0 };
        c2.position = (Vector3){ 0, 0.5f, 1.8f };
        c2.target = (Vector3){ 0, 0.5f, 0.0f };
        c2.up = (Vector3){ 0, 1, 0 };
        c2.fovy = 60.0f;
        c2.projection = CAMERA_PERSPECTIVE;
        DriftFxReset();
        DriftFxSpawn((Vector3){ 0, 0.5f, 0.0f }, (Vector3){ 0, 0.2f, 0 },
                     0.55f, 1.1f);
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(c2);
        DriftFxDraw(c2);
        EndMode3D();
        EndDrawing();
        TakeScreenshot("/tmp/drift_fresh.png");
        Image shot = LoadImage("/tmp/drift_fresh.png");
        ImageFlipVertical(&shot);
        ExportImage(shot, "/tmp/drift_fresh.png");
        UnloadImage(shot);

        DriftFxReset();
        DriftFxSpawn((Vector3){ 0, 0.5f, 0.0f }, (Vector3){ 0, 0.2f, 0 },
                     0.55f, 1.1f);
        for (int i = 0; i < 56; i++) DriftFxUpdate(1.0f / 60.0f);
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(c2);
        DriftFxDraw(c2);
        EndMode3D();
        EndDrawing();
        TakeScreenshot("/tmp/drift_old.png");
        shot = LoadImage("/tmp/drift_old.png");
        ImageFlipVertical(&shot);
        ExportImage(shot, "/tmp/drift_old.png");
        UnloadImage(shot);

        Image a = LoadImage("/tmp/drift_fresh.png");
        Image b = LoadImage("/tmp/drift_old.png");
        Color *pa = LoadImageColors(a);
        Color *pb = LoadImageColors(b);
        int litA = 0, litB = 0;
        for (int i = 0; i < W * H; i++) {
            if (pa[i].r > 60 && pa[i].g > 60) litA++;
            if (pb[i].r > 60 && pb[i].g > 60) litB++;
        }
        UnloadImageColors(pa);
        UnloadImageColors(pb);
        UnloadImage(a);
        UnloadImage(b);
        snprintf(buf, sizeof(buf), "pixeles claros fresca=%d vs vieja=%d",
                 litA, litB);
        Check("P-humo: la nube fresca es visible (>= 40 px claros)",
              litA >= 40, buf);
        Check("P-humo: el fade existe (fresca ~3x la extinguida)",
              litA > litB * 3 && litB < litA, buf);
    }

    printf("%s\n", g_fails == 0 ? "DRIFT_FX TODO OK" : "DRIFT_FX FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}
