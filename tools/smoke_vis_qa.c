/* Guardian CI de la queja admin 2026-12-12 "el humo es imperceptible".
 * El humo vive en DrawBillboard sobre el raster software (RLSW); una
 * regresion en el camino de billboards lo dejaria en 0 px sin que ni un
 * test de logica lo note. Renderiza una nube canonica (8 pufos del tamaño
 * real de derrape crecidos, ~6 m de la camara) A/B contra fondo limpio y
 * exige >=1200 px cambiados (medido: la nube canonica da 1561 px; una
 * regresion de tamaño mitad daria ~400 y humo ausente, 0).
 * Uso: ./smoke_vis_qa ; exit 1 si el humo no se percibe. */
#include "raylib.h"
#include "drift_fx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(640, 480, "smoke_vis_qa");
    int fails = 0;

    DriftFxReset();
    Camera3D cam = { 0 };
    cam.position = (Vector3){ 0.0f, 1.2f, -6.0f };
    cam.target = (Vector3){ 0.0f, 0.9f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 50.0f;

    for (int i = 0; i < 8; i++)
        DriftFxSpawn((Vector3){ -1.2f + 0.3f * i, 0.5f + 0.18f * i,
                                0.8f + 0.25f * i },
                     (Vector3){ 0.4f, 0.5f, 0.2f }, 0.9f, 1.1f);

    BeginDrawing();
    ClearBackground((Color){ 90, 140, 200, 255 });
    BeginMode3D(cam);
    EndMode3D();
    EndDrawing();
    TakeScreenshot("/tmp/smoke_qa_base.png");

    BeginDrawing();
    ClearBackground((Color){ 90, 140, 200, 255 });
    BeginMode3D(cam);
    DriftFxDraw(cam);
    EndMode3D();
    EndDrawing();
    TakeScreenshot("/tmp/smoke_qa_con.png");

    Image a = LoadImage("/tmp/smoke_qa_base.png");
    Image b = LoadImage("/tmp/smoke_qa_con.png");
    ImageFlipVertical(&a);
    ImageFlipVertical(&b);
    Color *pa = LoadImageColors(a);
    Color *pb = LoadImageColors(b);
    int diff = 0;
    for (int i = 0; i < a.width * a.height; i++) {
        Color x = pa[i], y = pb[i];
        if (abs(x.r - y.r) + abs(x.g - y.g) + abs(x.b - y.b) > 24) diff++;
    }
    UnloadImageColors(pa);
    UnloadImageColors(pb);
    UnloadImage(a);
    UnloadImage(b);
    remove("/tmp/smoke_qa_base.png");
    remove("/tmp/smoke_qa_con.png");

    printf("%s: humo cambia %d px (umbral 1200)\n",
           diff >= 1200 ? "OK  " : "FAIL", diff);
    if (diff < 1200) fails++;

    CloseWindow();
    return fails ? 1 : 0;
}
