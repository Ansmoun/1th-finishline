/* sectores_probe: verificacion J1-en-vivo — DrawLapHud tine los cuadros de
   sector por delta (LIME = mas rapido, ORANGE = mas lento). Camina la linea
   central de Alpina 1 (TrackSamplePoint) a velocidades distintas por vuelta
   para generar deltas reales del sistema de sectores (TrackSetListener ->
   SectorUpdate) y captura cuando cada tinte aparece.
   usage: sectores_probe <outLento.png> <outRapido.png> */
#include "raylib.h"
#include "track.h"
#include "route.h"
#include "hud.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void Shot(const char *path)
{
    TakeScreenshot(path);
    Image img = LoadImage(path);
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);
    printf("captura %s\n", path);
}

int main(int argc, char **argv)
{
    const char *outSlow = (argc > 1) ? argv[1] : "sectores_lento.png";
    const char *outFast = (argc > 2) ? argv[2] : "sectores_rapido.png";
    InitWindow(960, 540, "sectores_probe");
    TrackSelect(0);
    TrackBuild();
    printf("ruta activa=%d puntos=%d longitud=%.1f\n", RouteActive(),
           RouteCount(), RouteLength());
    if (!RouteActive() || RouteCount() < 2) {
        printf("FALLO: ruta no disponible\n");
        return 1;
    }

    int n = RouteCount();
    int i = 0;
    int lap = 0;
    const int steps[3] = { 3, 1, 6 };
    bool cp[3] = { false, false, false };
    float prevU = -1.0f;
    bool shotSlow = false, shotFast = false;

    while (!shotSlow || !shotFast) {
        if (lap >= 3) {
            printf("FALLO: 3 vueltas sin capturar ambos tintes "
                   "(slow=%d fast=%d)\n", shotSlow, shotFast);
            break;
        }
        BeginDrawing();
        ClearBackground(BLACK);

        i = (i + steps[lap]) % n;
        Vector3 p = RoutePointAt(i);
        TrackSetListener(p);

        float u = TrackProgressAt(p.x, p.z, NULL);
        if (prevU >= 0.0f) {
            float d = fmodf(u - prevU + 1.0f, 1.0f);
            if (d < 0.5f) {
                static const float kCp[3] = { 0.25f, 0.50f, 0.75f };
                for (int k = 0; k < 3; k++) {
                    float rel = fmodf(kCp[k] - prevU + 1.0f, 1.0f);
                    if (rel > 0.0f && rel <= d) cp[k] = true;
                }
            }
            if (u < prevU) {
                lap++;
                memset(cp, 0, sizeof(cp));
                printf("vuelta %d completada\n", lap);
            }
        }
        prevU = u;

        LapHudInfo info = { 0 };
        info.cur = TrackLastLapTime() > 0.0f ? 0.0f : 0.0f;
        info.cur = 43.21f;
        info.last = TrackLastLapTime();
        info.best = TrackBestLapTime();
        info.laps = lap;
        memcpy(info.cp, cp, sizeof(cp));
        DrawLapHud(&info);

        if (!shotSlow && lap >= 1 && cp[0]
            && TrackSectorDelta(0) > 0.05f) {
            printf("delta S0 = %+.2f (lento) lap=%d\n", TrackSectorDelta(0), lap);
            Shot(outSlow);
            shotSlow = true;
        }
        if (!shotFast && lap >= 2 && cp[0]
            && TrackSectorLast(0) > 0.0f
            && TrackSectorLast(0) <= TrackSectorBest(0)) {
            printf("S0 nuevo mejor %.2f (rapido, previo %.2f) lap=%d\n",
                   TrackSectorLast(0), TrackSectorBest(0), lap);
            Shot(outFast);
            shotFast = true;
        }
        EndDrawing();
    }

    TrackUnload();
    CloseWindow();
    printf("ok slow=%d fast=%d\n", shotSlow, shotFast);
    return (shotSlow && shotFast) ? 0 : 1;
}
