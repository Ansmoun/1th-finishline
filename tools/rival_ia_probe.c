/* rival_ia_probe: verificacion #15 (rework C2) — IA del rival de pista.
   Recorre la ruta real con el jugador quieto y reporta: velocidad en recta
   vs en curva (debe variar: frenada anticipada), distancia al jugador a lo
   largo del tiempo (goma: si escapa, afloja) y ausencia de NaN.
   usage: rival_ia_probe [segundos] */
#include "raylib.h"
#include "track.h"
#include "rival.h"
#include "rival_car.h"

#include <math.h>
#include <stdlib.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    float secs = (argc > 1) ? (float)atof(argv[1]) : 25.0f;
    InitWindow(320, 240, "rival_ia_probe");
    TrackSelect(0);
    TrackBuild();
    RivalCarStart(RivalForTrack(TrackName(TrackCurrent())));
    RivalCarReset();
    printf("rival activo=%d pista=%s\n", RivalCarActive(), TrackName(TrackCurrent()));

    Vector3 player = TrackStartPos();
    float dt = 1.0f / 60.0f;
    int frames = (int)(secs / dt);
    float vmin = 1e9f, vmax = 0.0f;
    float gap0 = 0.0f, gapEnd = 0.0f;
    int nanSeen = 0;
    for (int f = 0; f < frames; f++) {
        RivalCarUpdate(&player, dt);
        const RivalCarState *r = RivalCarGet();
        if (isnan(r->pos.x) || isnan(r->speed) || isnan(r->u)) nanSeen++;
        if (r->speed < vmin) vmin = r->speed;
        if (r->speed > vmax) vmax = r->speed;
        if (f == 60 * 10) {
            float du = fmodf(r->u - 0.0f + 1.0f, 1.0f);
            if (du > 0.5f) du -= 1.0f;
            gap0 = du * TrackLapLength();
        }
        if (f == frames - 1) {
            float du = fmodf(r->u - 0.0f + 1.0f, 1.0f);
            if (du > 0.5f) du -= 1.0f;
            gapEnd = du * TrackLapLength();
        }
        BeginDrawing();
        EndDrawing();
    }
    const RivalCarState *r = RivalCarGet();
    printf("vueltas=%d  vel min=%.1f max=%.1f m/s  NaN=%d\n",
           r->laps, vmin, vmax, nanSeen);
    printf("gap a los 10 s: %.0f m   al final: %.0f m (jugador quieto)\n",
           gap0, gapEnd);
    bool ok = nanSeen == 0 && vmax > 18.0f && vmin < vmax - 4.0f
              && gapEnd > 300.0f;
    printf("ok=%d\n", ok);
    RivalCarUnload();
    CloseWindow();
    return ok ? 0 : 1;
}
