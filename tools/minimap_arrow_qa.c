/* QA del minimapa de pistas modelo (Torcs), queja admin 2026-12-12:
 * "el minimapa sigue siendo inexacto". Causa medida: la flecha del jugador
 * dibujaba (cos yaw, sin yaw) cuando el forward real del coche es
 * (-sin yaw, -cos yaw) (CarForward, car.c) — la flecha salia ~90 deg
 * fuera de la marcha. Este test verifica, por pixeles y sin render previo:
 * 1) forward(yaw de salida) coincide con la direccion inicial de la .route
 *    de cada pista modelo (punto sobre producto >= 0.9);
 * 2) en el render del minimapa, el triangulo rojo del jugador es visible
 *    (antes el raster software lo cullea por su winding) y su vertice
 *    sobresale >= 2 px en la direccion del forward real.
 * Uso: ./minimap_arrow_qa -> exit 0 OK. */
#define _POSIX_C_SOURCE 200809L
#include "raylib.h"
#include "track.h"
#include "track_model.h"
#include "route.h"
#include "ui_core.h"
#include "hud.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

static int fails = 0;

/* RLSW intercambia R/B en capturas: el rojo (255,60,60) puede aparecer
 * como (60,60,255). Se aceptan ambas codificaciones. */
static int IsArrowRed(Color p)
{
    int a = abs(p.r - 255) <= 12 && abs(p.g - 60) <= 25 && abs(p.b - 60) <= 25;
    int b = abs(p.r - 60) <= 25 && abs(p.g - 60) <= 25 && abs(p.b - 255) <= 12;
    return a || b;
}

static void Check(const char *name, int ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) fails++;
}

/* Devuelve la proyeccion maxima, sobre el forward (fx,fz) en coordenadas de
 * pantalla (x->derecha, z->abajo, igual que el minimapa), de los pixeles del
 * triangulo rojo (255,60,60) respecto a su centroide. Antes del fix salia
 * ~0 o negativo; con el fix vale ~6.7 px a escala 1. */
static int ApexAlongForward(Image im, float fx, float fz, float *apexOut)
{
    Color *c = LoadImageColors(im);
    int n = 0;
    float sx = 0, sy = 0;
    for (int y = 0; y < im.height; y++)
        for (int x = 0; x < im.width; x++) {
            Color p = c[y * im.width + x];
            if (IsArrowRed(p)) {
                sx += (float)x; sy += (float)y; n++;
            }
        }
    float best = -1e9f;
    if (n > 0) {
        float cx = sx / n, cy = sy / n;
        for (int y = 0; y < im.height; y++)
            for (int x = 0; x < im.width; x++) {
                Color p = c[y * im.width + x];
                if (IsArrowRed(p)) {
                    float dx = (float)x - cx, dy = (float)y - cy;
                    float proj = dx * fx + dy * fz;
                    if (proj > best) best = proj;
                }
            }
    }
    UnloadImageColors(c);
    *apexOut = best;
    return n;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(480, 360, "minimap_arrow_qa");
    UI_SetScale(1.0f);

    /* 1) forward de salida vs direccion inicial de la ruta (4 pistas). */
    /* kTracks: alpine-1(0), alpine-2(1), mundo(2), japon(3), S1-S6(4..9),
     * aalborg(10), ole-road-1(11): las modelo son 0,1,10,11. */
    const int kIdx[4] = { 0, 1, 10, 11 };
    const char *names[4] = { "alpine-1", "alpine-2", "aalborg", "ole-road-1" };
    for (int t = 0; t < 4; t++) {
        TrackSelect(kIdx[t]);
        float yaw = TrackModelStartYaw();
        float fx = -sinf(yaw), fz = -cosf(yaw);
        Vector3 a = RoutePointAt(0), b = RoutePointAt(4);
        float dx = b.x - a.x, dz = b.z - a.z;
        float len = sqrtf(dx * dx + dz * dz);
        if (len < 1e-4f) len = 1.0f;
        float dot = (fx * dx + fz * dz) / len;
        printf("  %s: yaw=%.1f forward=(%.2f,%.2f) ruta=(%.2f,%.2f) dot=%.3f\n",
               names[t], yaw, fx, fz, dx / len, dz / len, dot);
        char msg[96];
        snprintf(msg, sizeof(msg),
                 "%s: forward de salida sigue la ruta (dot >= 0.9)", names[t]);
        Check(msg, dot >= 0.9f);
    }

    /* 2) pixel-real: triangulo rojo apuntando al forward, 2 pistas. */
    for (int t = 0; t < 4; t += 3) {   /* alpine-1 y ole-road-1 */
        TrackSelect(kIdx[t]);
        float yaw = TrackModelStartYaw();
        float fx = -sinf(yaw), fz = -cosf(yaw);
        Vector3 pos = TrackStartPos();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawMinimap(&pos, yaw);
        EndDrawing();
        TakeScreenshot("/tmp/minimap_arrow_qa.png");
        Image im = LoadImage("/tmp/minimap_arrow_qa.png");
        ImageFlipVertical(&im);
        float apex = -1e9f;
        int nPx = ApexAlongForward(im, fx, fz, &apex);
        UnloadImage(im);
        printf("  %s: flecha %d px, vertice a %.2f px del centroide (forward)\n",
               names[t], nPx, apex);
        char msg[96];
        snprintf(msg, sizeof(msg), "%s: la flecha del jugador se dibuja", names[t]);
        Check(msg, nPx >= 8);
        snprintf(msg, sizeof(msg),
                 "%s: flecha apunta al forward real (>= 2 px)", names[t]);
        Check(msg, apex >= 2.0f);
    }

    CloseWindow();
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
