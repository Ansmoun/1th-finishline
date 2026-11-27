#include "raylib.h"
#include "car.h"
#include "camera.h"
#include <math.h>

#define MODEL_COUNT 4

static const char *g_modelPaths[MODEL_COUNT] = {
    "assets/14a0cc3e-b881-460b-8ebb-ea35f6032622.glb",
    "assets/22ac6528-94f6-4abd-b928-46161976a3eb.glb",
    "assets/3D-model-of-a-1976-Datsun-140Z-coupe-strictly-lo.glb",
    "assets/white_mesh.glb",
};

typedef struct {
    Model model;
    bool  loaded;
    bool  attempted;
    float scale;
    float yOffset;
    float yawOffset;
} ModelSlot;

static void DrawPanelBg(Rectangle r, Color fill, Color border) {
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1.0f, border);
}

static void DrawHud(const Car *car, int screenH, int curSlot, const ModelSlot *slots) {
    Rectangle ctrl = { 10, 10, 660, 32 };
    DrawPanelBg(ctrl, (Color){ 0, 0, 0, 160 }, RAYWHITE);
    DrawText("W/S A/D SPACE-RM  R-reset  F1-HUD  TAB-modelo  PG-UP/DN escala  HOME/END altura  INS/DEL giro",
             18, 17, 15, YELLOW);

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
        DrawText(TextFormat("Modelo %d: fallo de carga (cubo)", curSlot),
                 x, y + 115, 16, RED);
    }

    DrawText(TextFormat("FPS %d", GetFPS()), x, y + 145, 18, GREEN);
}

static void DrawCarSlot(const Car *car, int curSlot, const ModelSlot *slots) {
    if (curSlot < 0 || !slots[curSlot].loaded) { CarDraw(car); return; }
    const ModelSlot *s = &slots[curSlot];
    DrawModelEx(s->model,
                (Vector3){ car->position.x, car->position.y + s->yOffset, car->position.z },
                (Vector3){ 0.0f, 1.0f, 0.0f },
                (car->yaw + s->yawOffset) * RAD2DEG,
                (Vector3){ s->scale, s->scale, s->scale },
                WHITE);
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
    int curSlot = -1;

    for (int i = 0; i < MODEL_COUNT; i++) {
        slots[i].scale     = 6.2f;
        slots[i].yOffset   = 0.0f;
        slots[i].yawOffset = PI;
    }

    static const int prefs[MODEL_COUNT] = { 2, 1, 0, 3 };
    for (int k = 0; k < MODEL_COUNT; k++) {
        int i = prefs[k];
        if (FileExists(g_modelPaths[i])) {
            slots[i].attempted = true;
            slots[i].model = LoadModel(g_modelPaths[i]);
            slots[i].loaded = slots[i].model.meshCount > 0;
            if (slots[i].loaded) { curSlot = i; break; }
        }
    }
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;

        CarUpdate(&car, dt);
        ChaseCamUpdate(&cc, &car, dt);

        if (IsKeyPressed(KEY_F1)) showHud = !showHud;

        if (IsKeyPressed(KEY_TAB)) {
            curSlot++;
            if (curSlot >= MODEL_COUNT) curSlot = -1;
            if (curSlot >= 0 && !slots[curSlot].attempted) {
                slots[curSlot].attempted = true;
                if (FileExists(g_modelPaths[curSlot])) {
                    slots[curSlot].model = LoadModel(g_modelPaths[curSlot]);
                    slots[curSlot].loaded = slots[curSlot].model.meshCount > 0;
                    slots[curSlot].scale = 6.2f;
                }
            }
        }

        if (curSlot >= 0 && slots[curSlot].loaded) {
            ModelSlot *s = &slots[curSlot];
            float mul = 1.0f + 1.5f * dt;
            if (IsKeyDown(KEY_PAGE_UP))   s->scale *= mul;
            if (IsKeyDown(KEY_PAGE_DOWN)) s->scale /= mul;
            if (IsKeyDown(KEY_HOME))      s->yOffset   -= 1.0f * dt;
            if (IsKeyDown(KEY_END))       s->yOffset   += 1.0f * dt;
            if (IsKeyDown(KEY_INSERT))    s->yawOffset -= 1.0f * dt;
            if (IsKeyDown(KEY_DELETE))    s->yawOffset += 1.0f * dt;
        }

        BeginDrawing();
        ClearBackground(DARKGRAY);

        BeginMode3D(cc.cam);
        DrawGrid(500, 1.0f);
        DrawCarSlot(&car, curSlot, slots);
        EndMode3D();

        if (showHud) DrawHud(&car, H, curSlot, slots);

        EndDrawing();

        if (IsKeyPressed(KEY_R)) { CarInit(&car); ChaseCamSnap(&cc, &car); }
    }

    for (int i = 0; i < MODEL_COUNT; i++) {
        if (slots[i].loaded) UnloadModel(slots[i].model);
    }
    CloseWindow();
    return 0;
}
