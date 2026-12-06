/* portrait_preload_probe: verificacion #14 — PortraitsPreload encola y
   PortraitsUpdate carga UN VRM por frame (~0.6 s cada uno), repartiendo el
   coste. Patron esperado de tiempos: frame1 grande, frame2 grande, frame3
   pequeno (cola vacia).
   usage: portrait_preload_probe <vrmA> <vrmB> */
#include "raylib.h"
#include "portrait.h"
#include "model.h"

#include <stdio.h>
#include <time.h>

int main(int argc, char **argv)
{
    const char *vrmA = (argc > 1) ? argv[1] : "1017081504982463872.vrm";
    const char *vrmB = (argc > 2) ? argv[2] : "1483167862239011394.vrm";
    InitWindow(320, 240, "portrait_preload_probe");

    PortraitsSetAnimated(true);
    const char *q[2] = { vrmA, vrmB };
    PortraitsPreload(q, 2);

    for (int f = 0; f < 4; f++) {
        clock_t t0 = clock();
        PortraitsUpdate(1.0f / 30.0f);
        double ms = 1000.0 * (clock() - t0) / CLOCKS_PER_SEC;
        printf("frame %d: %.0f ms %s\n", f, ms,
               ms > 200.0 ? "(carga VRM)" : "(libre)");
    }

    RenderTexture ta;
    bool okA = LoadPortraitVrm(vrmA, &ta);
    printf("cache al terminar: A=%d\n", okA);
    PortraitsUnloadAll();
    CloseWindow();
    return 0;
}
