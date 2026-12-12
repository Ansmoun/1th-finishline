/* Sonda de carga raylib de las piezas nuevas de tuning/decor (BRAVO).
   Verifica que cada GLB carga con LoadModel y tiene geometria. */
#include "raylib.h"
#include <stdio.h>

int main(void)
{
    static const char *paths[] = {
        "assets/tuning/escapes/escape-tg001.glb",
        "assets/tuning/escapes/escape-drift.glb",
        "assets/tuning/escapes/escape-muffler.glb",
        "assets/tuning/capos/capo-scoop-a.glb",
        "assets/tuning/capos/capo-scoop-b.glb",
        "assets/tuning/capos/capo-scoop-c.glb",
        "assets/tuning/alerones/aleron-jolly.glb",
        "assets/tuning/alerones/aleron-uni1.glb",
        "assets/tuning/alerones/aleron-uni2.glb",
        "assets/tuning/alerones/aleron-gt3rs.glb",
        "assets/tuning/bumpers/bumper-front-frear.glb",
        "assets/tuning/bumpers/bumper-rear-frear.glb",
        "assets/decor/clutter/pila-llantas.glb",
        "assets/decor/clutter/bidon-rustido.glb",
        "assets/decor/clutter/caja-herramientas.glb",
        "assets/decor/clutter/basura-01.glb",
        "assets/decor/clutter/basura-02.glb",
        "assets/decor/clutter/basura-03.glb",
        "assets/decor/clutter/letrero-neon.glb",
        "assets/decor/calle/poste-electrico.glb",
        "assets/decor/calle/semaforo-jp.glb",
        "assets/decor/calle/buzon-jp.glb",
        "assets/decor/calle/calle-crosswalk.glb",
        "assets/decor/calle/calle-fork.glb",
        "assets/decor/calle/calle-fusebox.glb",
        "assets/decor/calle/calle-lamp-full.glb",
        "assets/decor/calle/calle-lamp-half.glb",
        "assets/decor/calle/calle-parking.glb",
        "assets/decor/calle/calle-pedestrian-light.glb",
        "assets/decor/calle/calle-pole.glb",
        "assets/decor/calle/calle-school-zone.glb",
        "assets/decor/calle/calle-sign-pole.glb",
        "assets/decor/calle/calle-stop.glb",
        "assets/decor/calle/calle-store-sign.glb",
        "assets/decor/calle/calle-thick-wire.glb",
        "assets/decor/calle/calle-traffic-light.glb",
        "assets/decor/calle/calle-transformer.glb",
        "assets/decor/calle/calle-wires.glb",
        "assets/decor/calle/calle-wires-free.glb",
        "assets/decor/vias/guardarraya-parapet.glb",
        "assets/decor/vias/guardarraya-wbeam.glb",
        "assets/decor/vias/guardarraya-terminal.glb",
        "assets/decor/rocas/acantilado-a.glb",
        "assets/decor/rocas/acantilado-b.glb",
        "assets/decor/rocas/acantilado-c01.glb",
        "assets/decor/rocas/acantilado-c02.glb",
        "assets/decor/rocas/acantilado-c03.glb",
        "assets/decor/rocas/acantilado-c04.glb",
        "assets/decor/rocas/acantilado-c05.glb",
        "assets/decor/rocas/acantilado-c06.glb",
        "assets/tuning/rines/rin-devpoly-f.glb",
        "assets/tuning/rines/rin-devpoly-g.glb",
        "assets/tuning/rines/rin-devpoly-h.glb",
        "assets/tuning/rines/rin-devpoly-i.glb",
        "assets/tuning/rines/rin-devpoly-j.glb",
    };
    int n = (int)(sizeof(paths) / sizeof(paths[0]));
    int ok = 0;
    InitWindow(64, 64, "glbprobe");
    for (int i = 0; i < n; i++) {
        Model m = LoadModel(paths[i]);
        bool good = m.meshCount > 0 && m.meshes[0].vertexCount > 0;
        if (good) ok++;
        else printf("FALLO %s (meshCount=%d)\n", paths[i], m.meshCount);
        UnloadModel(m);
    }
    CloseWindow();
    printf("RESUMEN: ok=%d fallos=%d de %d piezas\n", ok, n - ok, n);
    return (ok == n) ? 0 : 1;
}
