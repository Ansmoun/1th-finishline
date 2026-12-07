/* Verificacion del acople minimapa<->mundo (backlog P4 #17).
 * preview.png lleva la ruta pintada en ROJO (220,60,50) por build_japon.py
 * en coordenadas de pixel ((x-JPN_WIN_X0)/HM_PX). Si la transform usada por
 * el minimapa (WorldToMap: (x-JPN_WIN_X0)/JPN_WIN_SIZE) esta bien acoplada,
 * muestrear la textura en la posicion proyectada de JaponRoutePoint(i) debe
 * caer sobre la linea roja. Uso: ./minimap_align  ->  exit 0 OK, exit 1 FAIL.
 * (RLSW intercambia R/B en capturas; aqui se lee el PNG directamente, sin
 * render, por lo que la comparacion de color es exacta.) */
#include "japon.h"
#include "raylib.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <stdio.h>

#define MARGIN_PX 2
#define SAMPLES 96

static int IsRouteRed(Color c)
{
    return c.r > 140 && c.g < 120 && c.b < 120;
}

int main(void)
{
    /* JaponLoadData carga texturas: en PLATFORM_DESKTOP hace falta contexto
       GL antes (CI corre con Xvfb; en PLATFORM_MEMORY tambien funciona). */
    InitWindow(320, 240, "minimap_align");
    if (!JaponLoadData()) {
        CloseWindow();
        printf("FAIL: JaponLoadData\n");
        return 1;
    }
    Image im = LoadImage("assets/mundo_japon/preview.png");
    if (im.width == 0) {
        printf("FAIL: no se pudo leer assets/mundo_japon/preview.png\n");
        return 1;
    }
    Color *c = LoadImageColors(im);
    int n = JaponRouteCount();
    if (n < 32) {
        printf("FAIL: ruta vacia (%d pts)\n", n);
        CloseWindow();
        return 1;
    }
    int onRoute = 0, total = 0;
    for (int k = 1; k < SAMPLES; k++) {
        int i = (n / SAMPLES) * k;
        Vector3 p = JaponRoutePoint(i);
        int px = (int)((p.x - JPN_WIN_X0) / JPN_WIN_SIZE * (float)im.width);
        int py = (int)((p.z - JPN_WIN_Z0) / JPN_WIN_SIZE * (float)im.height);
        int hit = 0;
        for (int dy = -MARGIN_PX; dy <= MARGIN_PX && !hit; dy++) {
            for (int dx = -MARGIN_PX; dx <= MARGIN_PX && !hit; dx++) {
                int qx = px + dx, qy = py + dy;
                if (qx < 0 || qy < 0 || qx >= im.width || qy >= im.height) continue;
                if (IsRouteRed(c[qy * im.width + qx])) hit = 1;
            }
        }
        onRoute += hit;
        total++;
        if (!hit)
            printf("nota: muestra k=%d i=%d world=(%.0f,%.0f) px=(%d,%d) sin linea roja\n",
                   k, i, p.x, p.z, px, py);
    }
    UnloadImageColors(c);
    UnloadImage(im);
    CloseWindow();
    float pct = 100.0f * (float)onRoute / (float)total;
    printf("acople minimapa: %d/%d muestras sobre la ruta pintada (%.1f%%, margen %d px)\n",
           onRoute, total, pct, MARGIN_PX);
    if (pct < 80.0f) {
        printf("FAIL: desacople minimapa<->mundo (se esperaba >=80%%)\n");
        return 1;
    }
    printf("OK: transform JPN_WIN alineada con preview.png\n");
    return 0;
}
