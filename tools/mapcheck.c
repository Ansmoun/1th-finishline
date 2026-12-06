/* mapcheck: verificacion #17 — ¿la ruta del minimapa (preview.png) coincide
   con la ruta en runtime (JaponRoutePoint) bajo la transformacion de
   japon_debug.c (WorldToMap)? Muestrea puntos de la ruta sobre la imagen y
   cuenta cuantos caen en el rojo de la ruta dibujada (220,60,50).
   usage: mapcheck [preview.png] */
#include "raylib.h"
#include "japon.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    const char *preview = (argc > 1) ? argv[1]
                        : "assets/mundo_japon/preview.png";
    if (!JaponLoadData()) {
        printf("FALLO: JaponLoadData\n");
        return 1;
    }
    Image img = LoadImage(preview);
    if (img.data == NULL) {
        printf("FALLO: no se pudo cargar %s\n", preview);
        return 1;
    }
    Color *px = LoadImageColors(img);
    int n = JaponRouteCount();
    printf("ruta: %d puntos, len=%.0f m, imagen %dx%d\n", n,
           JaponRoadLength(), img.width, img.height);
    int onRed = 0, checked = 0, total = (n < 400) ? n : 400;
    for (int i = 0; i < total; i++) {
        Vector3 p = JaponRoutePoint(i);
        int u = (int)((p.x - JPN_WIN_X0) / JPN_WIN_SIZE * img.width);
        int v = (int)((p.z - JPN_WIN_Z0) / JPN_WIN_SIZE * img.height);
        if (u < 0 || v < 0 || u >= img.width || v >= img.height) continue;
        Color c = px[v * img.width + u];
        /* PNG almacenado: R/B intercambiados por el export; el rojo de la
           ruta (220,60,50) se ve como (50,60,220). Comprobamos ambos. */
        bool redStored = (c.r < 90 && c.g < 100 && c.b > 180);
        bool redDirect = (c.r > 180 && c.g < 100 && c.b < 90);
        if (redStored || redDirect) onRed++;
        checked++;
    }
    printf("sobre ruta: %d/%d puntos (%.1f%%) caen en rojo del mapa\n",
           onRed, checked, checked ? 100.0f * onRed / checked : 0.0f);
    /* inicio: donde cae JPN_START en el mapa */
    int su = (int)((JPN_START_X - JPN_WIN_X0) / JPN_WIN_SIZE * img.width);
    int sv = (int)((JPN_START_Z - JPN_WIN_Z0) / JPN_WIN_SIZE * img.height);
    Color sc = px[sv * img.width + su];
    printf("inicio (%.0f,%.0f) -> pixel (%d,%d) color (%d,%d,%d)\n",
           JPN_START_X, JPN_START_Z, su, sv, sc.r, sc.g, sc.b);
    UnloadImageColors(px);
    UnloadImage(img);
    return 0;
}
