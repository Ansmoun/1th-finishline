/* rival_snap: captura de verificacion del duelo contra el rival (criterio 1).
   usage: rival_snap <out.png> [pistaIdx] */
#include "raylib.h"
#include "rlgl.h"
#include "track.h"
#include "model.h"
#include "car.h"
#include "camera.h"
#include "rival.h"
#include "route.h"
#include "rival_car.h"
#include "hud.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "rival_snap.png";
    int pista = (argc > 2) ? atoi(argv[2]) : -1;
    int w = (argc > 4) ? atoi(argv[3]) : 960;
    int h = (argc > 4) ? atoi(argv[4]) : 540;
    InitWindow(w, h, "rival_snap");
    if (w != 960 || h != 540) {
        /* U13: misma formula de escalado que main.c */
        float sx = (float)w / 960.0f, sy = (float)h / 540.0f;
        if (sy < sx) sx = sy;
        if (sx > 1.0f) sx = 1.0f;
        if (sx < 0.55f) sx = 0.55f;
        extern void UI_SetScale(float s);
        UI_SetScale(sx);
    }

    if (pista >= 0 && pista < TrackCount())
        TrackSelect(pista);
    TrackBuild();
    Car car;
    CarInit(&car);
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();

    ModelSlot slots[MODEL_COUNT] = {0};
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    printf("ruta: active=%d n=%d len=%.1f m\n", RouteActive(), RouteCount(), RouteLength());
    const RivalDef *rv = RivalForTrack(TrackName(TrackCurrent()));
    printf("rival de pista '%s': %s\n", TrackName(TrackCurrent()),
           rv ? rv->nombre : "(ninguno)");
    RivalCarStart(rv);
    RivalCarReset();
    if (rv != NULL) HudRivalBanner(rv->nombre, rv->reto);

    ChaseCam cc;
    ChaseCamInit(&cc);
    ChaseCamSnap(&cc, &car);

    for (int i = 0; i < 240; i++)
        RivalCarUpdate(&car.position, 1.0f / 60.0f);
    const RivalCarState *rc = RivalCarGet();
    printf("rival tras 4 s: speed=%.1f m/s laps=%d u=%.3f pos=(%.1f,%.1f)\n",
           rc->speed, rc->laps, rc->u, rc->pos.x, rc->pos.z);
    printf("jugador pos=(%.1f,%.1f) active=%d\n", car.position.x, car.position.z,
           RivalCarActive());

    BeginDrawing();
    ClearBackground((Color){ 12, 12, 18, 255 });
    BeginMode3D(cc.cam);
    TrackDraw();
    if (curSlot >= 0 && slots[curSlot].loaded) {
        const ModelSlot *sl = &slots[curSlot];
        rlPushMatrix();
        rlTranslatef(car.position.x, car.position.y + sl->yOffset, car.position.z);
        rlRotatef(car.yaw * 57.2957795f, 0.0f, 1.0f, 0.0f);
        rlScalef(sl->scale, sl->scale, sl->scale);
        ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
        ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f);
        rlPopMatrix();
    }
    RivalCarDraw();
    EndMode3D();
    DrawMinimap(&car.position, car.yaw);
    DrawRivalHud(&car.position);
    DrawRivalBanner(1.0f);
    EndDrawing();

    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
    RivalCarUnload();
    ModelUnloadAll(slots);
    TrackUnload();
    CloseWindow();
    printf("ok %s\n", out);
    return 0;
}
