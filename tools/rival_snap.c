/* rival_snap: captura de verificacion del duelo contra el rival (criterio 1).
   usage: rival_snap <out.png> [pistaIdx] [segSim]
   Con segSim > 0 simula ese tiempo y captura con camara persecucion tras el
   RIVAL (QA #15 legibilidad: trazada, frenada anticipada, recorte de apex). */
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
#include <math.h>

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "rival_snap.png";
    int pista = (argc > 2) ? atoi(argv[2]) : -1;
    float segSim = (argc > 3) ? (float)atof(argv[3]) : 0.0f;
    InitWindow(960, 540, "rival_snap");

    if (pista >= 0 && pista < TrackCount())
        TrackSelect(pista);
    TrackBuild();
    Car car;
    CarInit(&car);
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();

    ModelSlot slots[MODEL_ARRAY_CAP] = {0};
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    printf("ruta: active=%d n=%d len=%.1f m\n", RouteActive(), RouteCount(), RouteLength());
    const RivalDef *rv = RivalForTrack(TrackName(TrackCurrent()));
    printf("rival de pista '%s': %s\n", TrackName(TrackCurrent()),
           rv ? rv->nombre : "(ninguno)");
    RivalCarStart(rv);
    RivalCarReset();

    ChaseCam cc;
    ChaseCamInit(&cc);
    ChaseCamSnap(&cc, &car);

    int frames = (segSim > 0.0f) ? (int)(segSim * 60.0f) : 240;
    for (int i = 0; i < frames; i++)
        RivalCarUpdate(&car.position, 1.0f / 60.0f);
    const RivalCarState *rc = RivalCarGet();
    printf("rival tras %.1f s: speed=%.1f m/s laps=%d u=%.3f pos=(%.1f,%.1f)\n",
           frames / 60.0f, rc->speed, rc->laps, rc->u, rc->pos.x, rc->pos.z);
    printf("jugador pos=(%.1f,%.1f) active=%d\n", car.position.x, car.position.z,
           RivalCarActive());

    /* camara persecucion tras el rival (patron captura_japon modo carrera);
       el listener sigue al rival para que el cull de chunks no vacie la toma */
    if (segSim > 0.0f) {
        TrackSetListener(rc->pos);
        Vector3 prev = { rc->pos.x + sinf(rc->yaw) * 14.0f, rc->pos.y + 4.0f,
                         rc->pos.z + cosf(rc->yaw) * 14.0f };
        cc.cam.position = prev;
        cc.cam.target = rc->pos;
    }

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
        ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f, 0.0f, 0.0f);
        rlPopMatrix();
    }
    RivalCarDraw();
    EndMode3D();
    DrawMinimap(&car.position, car.yaw);
    DrawRivalHud(&car.position);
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
