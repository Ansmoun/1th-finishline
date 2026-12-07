/* Test J4 (A8): la meta del sprint armado en Japon sale de caminar la
   carretera hasta ev->meta (fraccion de la ruta completa). Verifica que la
   meta existe, esta en el tramo esperado (~u=0.5) y con rumbo valido. */
#include "eventos.h"
#include <string.h>
#include "japon.h"
#include "track.h"
#include <math.h>
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, int ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void) {
    /* JaponLoadData/JaponBuild (via TrackSelect) carga texturas: contexto GL
       antes en PLATFORM_DESKTOP (CI con Xvfb; en PLATFORM_MEMORY tambien). */
    InitWindow(320, 240, "sprint_meta_test");
    EventosLoad();
    TrackSelect(3);
    Check("pista Akagi activa", TrackIsJaponTrack());

    const EventoDef *ev = NULL;
    for (int i = 0; i < EventosCount(); i++) {
        const EventoDef *e = EventosGet(i);
        if (strcmp(e->id, "sprint_akagi_mitad") == 0) { ev = e; break; }
    }
    if (ev == NULL) {
        printf("FAIL: evento sprint_akagi_mitad no esta en el catalogo\n");
        CloseWindow();
        return 1;
    }
    Check("evento sprint en Japon (Akagi)", strcmp(ev->pista, TrackName(TrackCurrent())) == 0);
    EventosArm(ev->id);
    Check("evento armado", EventosArmada() != NULL);

    Vector3 mp;
    float myYaw = 999.0f;
    bool ok = EventosSprintMeta(&mp, &myYaw);
    Check("meta del sprint calculada", ok);
    if (ok) {
        float d = 0.0f;
        float u = JaponProgressAt(mp.x, mp.z, &d);
        printf("meta u=%.3f (objetivo %.2f) yaw=%.2f\n", u, ev->meta, myYaw);
        Check("meta en el tramo objetivo (±2% de la ruta)",
              fabsf(u - ev->meta) < 0.02f);
        Check("rumbo valido (yaw finito)", fabsf(myYaw) < 6.3f);
        Check("meta sobre la carretera (d < 30 m)", d < 30.0f);
    }

    CloseWindow();
    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
