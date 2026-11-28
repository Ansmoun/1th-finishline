#include "raylib.h"
#include "rlgl.h"
#include "car.h"
#include "camera.h"
#include "model.h"
#include "track.h"
#include <math.h>

static void DrawPanelBg(Rectangle r, Color fill, Color border) {
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1.0f, border);
}

static void DrawHud(const Car *car, int screenH, int curSlot, const ModelSlot *slots) {
    Rectangle ctrl = { 10, 10, 940, 32 };
    DrawPanelBg(ctrl, (Color){ 0, 0, 0, 160 }, RAYWHITE);
    DrawText("W/S A/D SPACE-f.mano SHIFT-nitro  R-reset  F1-HUD  TAB-modelo  1/2-pista  PG-UP/DN escala  HOME/END altura  INS/DEL giro",
             18, 17, 15, YELLOW);
    DrawText(TextFormat("PISTA %d/%d: %s", TrackCurrent() + 1, TrackCount(), TrackName(TrackCurrent())),
             18, 46, 16, GREEN);

    Rectangle tel = { 10, (float)screenH - 185.0f, 340, 175 };
    DrawPanelBg(tel, (Color){ 0, 0, 0, 190 }, RAYWHITE);

    int x = 18;
    int y = (int)tel.y + 8;

    DrawText(TextFormat("Vel %6.2f m/s  (%5.1f km/h)", car->t_vF, car->t_vF * 3.6f),
             x, y, 18, LIGHTGRAY);
    DrawText(TextFormat("vLat %+5.2f  Slip %+5.1f deg", car->t_vR, car->t_slipDeg),
             x, y + 22, 18, SKYBLUE);
    DrawText(TextFormat("Yaw %+5.2f  YawRate %+5.2f", car->yaw, car->yawRate),
             x, y + 44, 18, LIGHTGRAY);
    DrawText(TextFormat("Steer %+0.2f", car->steerCurrent),
             x, y + 66, 18, SKYBLUE);
    DrawText(TextFormat("Drift %s  t %+4.2fs  grip %+5.1f",
                        car->drifting ? "ON " : "off",
                        car->driftTime, car->currentGrip),
             x, y + 88, 16, car->drifting ? ORANGE : DARKGRAY);

    if (curSlot < 0) {
        DrawText("Modelo: ninguno (cubo)", x, y + 115, 16, LIGHTGRAY);
    } else if (slots[curSlot].loaded) {
        DrawText(TextFormat("Modelo %d  esc %.3f  yOff %+.2f  yawOff %+.2f",
                            curSlot, slots[curSlot].scale,
                            slots[curSlot].yOffset,
                            slots[curSlot].yawOffset),
                 x, y + 115, 16, GREEN);
    } else {
        DrawText(TextFormat("Modelo %d: %s", curSlot, ModelStatus()),
                 x, y + 115, 16, RED);
    }

    DrawText(TextFormat("FPS %d", GetFPS()), x, y + 145, 18, GREEN);

    Rectangle nb = { 10, tel.y - 34.0f, 340, 26 };
    DrawPanelBg(nb, (Color){ 0, 0, 0, 190 }, RAYWHITE);
    float frac = car->nitro / 100.0f;
    if (frac < 0.0f) frac = 0.0f;
    Color ncol = car->nitroActive ? SKYBLUE : (frac > 0.25f ? ORANGE : RED);
    Rectangle fill = { nb.x + 3, nb.y + 3, (nb.width - 6) * frac, nb.height - 6 };
    if (fill.width < 0.0f) fill.width = 0.0f;
    DrawRectangleRec(fill, ncol);
    const char *nlabel = car->nitroActive ? "  [ACTIVO]"
                       : (car->nitro <= 0.5f ? "  [VACIA]" : "");
    DrawText(TextFormat("NITRO %3.0f%%%s", car->nitro, nlabel),
             (int)nb.x + 12, (int)nb.y + 5, 16, RAYWHITE);
}

static void DrawCarSlot(const Car *car, int curSlot, const ModelSlot *slots) {
    if (curSlot < 0 || !slots[curSlot].loaded) { CarDraw(car); return; }
    const ModelSlot *s = &slots[curSlot];
    rlPushMatrix();
    rlTranslatef(car->position.x, car->position.y + s->yOffset, car->position.z);
    rlRotatef(car->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlRotatef(car->pitch * RAD2DEG, 1.0f, 0.0f, 0.0f);
    rlRotatef(car->roll * RAD2DEG, 0.0f, 0.0f, 1.0f);
    rlRotatef(s->yawOffset * RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlScalef(s->scale, s->scale, s->scale);
    DrawModel(s->model, (Vector3){ s->ox, s->oy, s->oz }, 1.0f, WHITE);
    rlPopMatrix();
}

int main(void) {
    const int W = 960, H = 540;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(W, H, "1th-finishline - arcade + modelos");
    SetTargetFPS(60);
    bool showHud = true;

    Car car; CarInit(&car);
    ChaseCam cc; ChaseCamInit(&cc); ChaseCamSnap(&cc, &car);

    ModelSlot slots[MODEL_COUNT] = {0};
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    TrackBuild();
    car.position = TrackStartPos();
    ChaseCamSnap(&cc, &car);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;

        float sX = 0.0f, sZ = 0.0f;
        TrackSlopeAt(car.position.x, car.position.z, &sX, &sZ);
        Vector3 cf = CarForward(&car);
        Vector3 cr = CarRight(&car);
        float hAxle = car.wheelBase * 0.5f;
        float hTrack = 0.9f;
        float hF = TrackHeightAt(car.position.x + cf.x * hAxle, car.position.z + cf.z * hAxle);
        float hR = TrackHeightAt(car.position.x - cf.x * hAxle, car.position.z - cf.z * hAxle);
        float hRt = TrackHeightAt(car.position.x + cr.x * hTrack, car.position.z + cr.z * hTrack);
        float hLt = TrackHeightAt(car.position.x - cr.x * hTrack, car.position.z - cr.z * hTrack);
        float gY = TrackHeightAt(car.position.x, car.position.z);
        CarSetTerrain(&car, gY, sX * cf.x + sZ * cf.z, sX * cr.x + sZ * cr.z,
                      atan2f(hF - hR, car.wheelBase), atan2f(hRt - hLt, 2.0f * hTrack),
                      TrackOnRoad(car.position.x, car.position.z));

        CarUpdate(&car, dt);
        car.position.y = TrackHeightAt(car.position.x, car.position.z) + 0.5f;
        ChaseCamUpdate(&cc, &car, dt);

        if (IsKeyPressed(KEY_F1)) showHud = !showHud;
        if (IsKeyPressed(KEY_TAB)) ModelCycle(slots, &curSlot);
        ModelHandleAdjust(slots, curSlot, dt);
        if (IsKeyPressed(KEY_ONE) && TrackCurrent() != 0) {
            TrackSelect(0);
            CarInit(&car);
            car.position = TrackStartPos();
            ChaseCamSnap(&cc, &car);
        }
        if (IsKeyPressed(KEY_TWO) && TrackCurrent() != 1) {
            TrackSelect(1);
            CarInit(&car);
            car.position = TrackStartPos();
            ChaseCamSnap(&cc, &car);
        }

        BeginDrawing();
        ClearBackground(SKYBLUE);

        BeginMode3D(cc.cam);
        DrawPlane((Vector3){ 0.0f, -0.05f, 0.0f }, (Vector2){ 1200.0f, 1200.0f },
                  (Color){ 46, 92, 46, 255 });
        TrackDraw();
        DrawCarSlot(&car, curSlot, slots);
        EndMode3D();

        if (showHud) DrawHud(&car, H, curSlot, slots);

        EndDrawing();

        if (IsKeyPressed(KEY_R)) {
            CarInit(&car);
            car.position = TrackStartPos();
            ChaseCamSnap(&cc, &car);
        }
    }

    ModelUnloadAll(slots);
    TrackUnload();
    CloseWindow();
    return 0;
}
