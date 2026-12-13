/* uisnap_arranque: verificacion del feedback de arrancada en el HUD
   (queja 2026-12-12: contador de salida + feedback EN EL VELOCIMETRO de
   una buena arrancada). A/B numerico por pixeles:
   A) RETENCION vs OFF: con el coche retenido (ambar), el arbol + el
      contador "GO EN x.x s" dan muchos pixeles ambar; con ARRANQUE_OFF el
      HUD de arranque no existe (linea base).
   B) GO PERFECTA vs GO QUEMADA: la velocidad del velocimetro pulsa verde
      (perfecta) o roja (quemada); en el cuadrante del velocimetro el
      conteo verde/rojo discrimina el veredicto.
   usage: uisnap_arranque <w> <h> <out_prefix> ; exit 1 si algun A/B falla. */
#include "raylib.h"
#include "track.h"
#include "model.h"
#include "car.h"
#include "hud.h"
#include "arranque.h"
#include "ui_core.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int CountRegion(const char *path, int rx0, int ry0, int rx1, int ry1,
                       bool wantAmber, bool wantGreen, bool wantRed)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int hits = 0;
    for (int y = ry0; y < ry1; y++) {
        for (int x = rx0; x < rx1; x++) {
            Color c = px[y * img.width + x];
            if (wantAmber && c.r > 200 && c.g > 120 && c.g < 210 && c.b < 90)
                hits++;
            else if (wantGreen && c.g > 120 && c.g - c.r > 60 && c.g - c.b > 60)
                hits++;
            else if (wantRed && c.r > 200 && c.g < 120 && c.b < 120)
                hits++;
        }
    }
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

static Car s_car;

static void Shot(const char *out)
{
    BeginDrawing();
    ClearBackground((Color){ 12, 12, 18, 255 });
    DrawCarHUD(&s_car);
    DrawArranqueHud();
    EndDrawing();
    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
}

int main(int argc, char **argv)
{
    int w = (argc > 1) ? atoi(argv[1]) : 960;
    int h = (argc > 2) ? atoi(argv[2]) : 540;
    const char *prefix = (argc > 3) ? argv[3] : "/tmp/arranque";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_arranque");
    SaveInit();
    float uiS = (float)w / 960.0f;
    float uiSy = (float)h / 540.0f;
    if (uiSy < uiS) uiS = uiSy;
    if (uiS > 1.0f) uiS = 1.0f;
    if (uiS < 0.55f) uiS = 0.55f;
    UI_SetScale(uiS);
    TrackBuild();
    CarInit(&s_car);
    s_car.position = TrackStartPos();
    s_car.yaw = TrackStartYaw();
    s_car.absVel = 0.0f;
    s_car.velocityLocal.x = 0.0f;
    s_car.rpm = s_car.spec.redline * 0.70f;   /* dentro de la ventana 55-82% */
    s_car.gear = 1;

    char pathA[256], pathB[256], pathC[256];
    int fallos = 0;

    /* ---- A: OFF (linea base) vs RETENCION (arbol + contador ambar) ---- */
    snprintf(pathA, sizeof(pathA), "%s_off_%dx%d.png", prefix, w, h);
    Shot(pathA);
    int amberOff = CountRegion(pathA, 0, 0, w, h, true, false, false);

    ArranqueReset();                     /* AMBAR_1, coche retenido */
    ArranqueUpdate(0.70f, 1.0f, 0.10f);
    snprintf(pathB, sizeof(pathB), "%s_held_%dx%d.png", prefix, w, h);
    Shot(pathB);
    int amberHeld = CountRegion(pathB, 0, 0, w, h, true, false, false);
    printf("A: ambar OFF=%d vs retenido=%d\n", amberOff, amberHeld);
    if (!(amberHeld > amberOff + 40)) {
        printf("FAIL A: contador/arbol no visible (held=%d off=%d)\n",
               amberHeld, amberOff);
        fallos++;
    }

    /* ---- B: GO PERFECTA (pulso verde) vs GO QUEMADA (pulso rojo) ---- */
    /* cuadrante del velocimetro (abajo-derecha), sin el arbol superior */
    int rx0 = w / 2, ry0 = h / 2, rx1 = w, ry1 = h;
    ArranqueReset();
    for (int i = 0; i < 300; i++)
        ArranqueUpdate(0.70f, 1.0f, 0.01f);      /* ventana -> PERFECTA */
    if (ArranquePhase() != ARRANQUE_GO
        || ArranqueVerdict() != ARRANQUE_V_PERFECTA) {
        printf("FAIL setup: fase=%d veredicto=%d (esp GO/PERFECTA)\n",
               ArranquePhase(), ArranqueVerdict());
        fallos++;
    }
    snprintf(pathB, sizeof(pathB), "%s_perfecta_%dx%d.png", prefix, w, h);
    Shot(pathB);
    int greenP = CountRegion(pathB, rx0, ry0, rx1, ry1, false, true, false);
    int redP = CountRegion(pathB, rx0, ry0, rx1, ry1, false, false, true);

    ArranqueReset();
    for (int i = 0; i < 300; i++)
        ArranqueUpdate(0.96f, 1.0f, 0.01f);      /* al corte -> QUEMADA */
    if (ArranqueVerdict() != ARRANQUE_V_QUEMADA) {
        printf("FAIL setup: veredicto=%d (esp QUEMADA)\n", ArranqueVerdict());
        fallos++;
    }
    snprintf(pathC, sizeof(pathC), "%s_quemada_%dx%d.png", prefix, w, h);
    Shot(pathC);
    int greenQ = CountRegion(pathC, rx0, ry0, rx1, ry1, false, true, false);
    int redQ = CountRegion(pathC, rx0, ry0, rx1, ry1, false, false, true);
    printf("B: velocimetro PERFECTA verde=%d rojo=%d | QUEMADA verde=%d rojo=%d\n",
           greenP, redP, greenQ, redQ);
    if (!(greenP > greenQ + 40)) {
        printf("FAIL B: pulso verde de PERFECTA no visible (%d vs %d)\n",
               greenP, greenQ);
        fallos++;
    }
    if (!(redQ > redP + 40)) {
        printf("FAIL B: pulso rojo de QUEMADA no visible (%d vs %d)\n",
               redQ, redP);
        fallos++;
    }

    printf("%s\n", fallos == 0 ? "UISNAP_ARRANQUE OK" : "UISNAP_ARRANQUE FAIL");
    return fallos > 0 ? 1 : 0;
}
