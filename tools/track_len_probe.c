/* track_len_probe: mide la longitud jugable real de vuelta de cada pista
   (U8, ficha de seleccion). Construye cada pista e imprime TrackLapLength().
   usage: track_len_probe */
#include "raylib.h"
#include "track.h"
#include <stdio.h>

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "track_len_probe");
    for (int i = 0; i < TrackCount(); i++) {
        TrackSelect(i);
        TrackBuild();
        float len = TrackLapLength();
        printf("%s\t%s\t%.1f m\t%.3f km\n", TrackName(i),
               TrackIsJaponTrack() ? "japon" : "modelo", len, len / 1000.0f);
        fflush(stdout);
    }
    CloseWindow();
    return 0;
}
