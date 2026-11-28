#define _POSIX_C_SOURCE 200809L

#include "raylib.h"
#include "rlgl.h"
#include "car.h"
#include "camera.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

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

static bool TryLoadModel(const char *rel, Model *out) {
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        char full[PATH_MAX + 64];
        snprintf(full, sizeof(full), "%s/%s", exeDir, rel);
        if (FileExists(full)) {
            *out = LoadModel(full);
            if (out->meshCount > 0) {
                TraceLog(LOG_INFO, "Modelo cargado: %s", full);
                return true;
            }
            TraceLog(LOG_WARNING, "Fallo al cargar modelo: %s", full);
        }
    }
    if (FileExists(rel)) {
        *out = LoadModel(rel);
        if (out->meshCount > 0) {
            TraceLog(LOG_INFO, "Modelo cargado: %s", rel);
            return true;
        }
        TraceLog(LOG_WARNING, "Fallo al cargar modelo: %s", rel);
    }
    return false;
}

static bool LoadSlotModel(int i, ModelSlot *slot) {
    slot->attempted = true;
    if (TryLoadModel(g_modelPaths[i], &slot->model)) return true;
    const char *alt = "assets/white_mesh.glb_";
    if (strstr(g_modelPaths[i], "white_mesh") && TryLoadModel(alt, &slot->model)) return true;
    return false;
}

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
    rlPushMatrix();
    rlTranslatef(car->position.x, car->position.y + s->yOffset, car->position.z);
    rlRotatef((car->yaw + s->yawOffset) * RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlRotatef(car->pitch * RAD2DEG, 1.0f, 0.0f, 0.0f);
    rlRotatef(car->roll * RAD2DEG, 0.0f, 0.0f, 1.0f);
    rlScalef(s->scale, s->scale, s->scale);
    DrawModel(s->model, (Vector3){ 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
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
    int curSlot = -1;

    for (int i = 0; i < MODEL_COUNT; i++) {
        slots[i].scale     = 6.2f;
        slots[i].yOffset   = 0.0f;
        slots[i].yawOffset = PI;
    }

    static const int prefs[MODEL_COUNT] = { 2, 1, 0, 3 };
    for (int k = 0; k < MODEL_COUNT; k++) {
        int i = prefs[k];
        if (LoadSlotModel(i, &slots[i])) { curSlot = i; break; }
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
                slots[curSlot].loaded = LoadSlotModel(curSlot, &slots[curSlot]);
                slots[curSlot].scale = 6.2f;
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
