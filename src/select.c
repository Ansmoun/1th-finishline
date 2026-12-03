#define _POSIX_C_SOURCE 200809L
#include "select.h"
#include "ui_core.h"
#include "input.h"
#include "parts.h"
#include "track.h"
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define SELECT_TRACK_N 2
#define SELECT_THUMB_W 400.0f
#define SELECT_THUMB_H 250.0f

typedef struct {
    const char *name;
    const char *thumbRel;
    const char *data[4];
} TrackCard;

static const TrackCard kCards[SELECT_TRACK_N] = {
    { "ALPINA 1 (TORCS)", "assets/tracks/alpine-1_thumb.png",
      { "Origen: pista alpine-1 de TORCS",
        "27 mallas fundidas  -  33.257 triangulos",
        "Vallas con colision: 8 mallas",
        "Montana  -  asfalto seco" } },
    { "ALPINA 2 (TORCS)", "assets/tracks/alpine-2_thumb.png",
      { "Origen: pista alpine-2 de TORCS",
        "60 mallas fundidas  -  48.820 triangulos",
        "Vallas con colision: 11 mallas",
        "Montana  -  variante nevada" } },
};

static int s_sel = 0;
static Texture2D s_thumbs[SELECT_TRACK_N] = { 0 };
static bool s_thumbTried[SELECT_TRACK_N] = { false };
static float s_showYaw = 0.0f;

static char g_thumbPath[PATH_MAX + 64];

static const char *ResolveRel(const char *rel)
{
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(g_thumbPath, sizeof(g_thumbPath), "%s/%s", exeDir, rel);
        if (FileExists(g_thumbPath)) return g_thumbPath;
        snprintf(g_thumbPath, sizeof(g_thumbPath), "%s/../%s", exeDir, rel);
        if (FileExists(g_thumbPath)) return g_thumbPath;
    }
    if (FileExists(rel)) return rel;
    return NULL;
}

static const Texture2D *ThumbOf(int i)
{
    if (i < 0 || i >= SELECT_TRACK_N) return NULL;
    if (!s_thumbTried[i]) {
        s_thumbTried[i] = true;
        const char *path = ResolveRel(kCards[i].thumbRel);
        if (path) s_thumbs[i] = LoadTexture(path);
    }
    if (s_thumbs[i].id == 0) return NULL;
    return &s_thumbs[i];
}

void UpdateTrackSelectState(GameState *state)
{
    if (IsMenuUpPressed())   s_sel = (s_sel - 1 + SELECT_TRACK_N) % SELECT_TRACK_N;
    if (IsMenuDownPressed()) s_sel = (s_sel + 1) % SELECT_TRACK_N;
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) { *state = GAME_STATE_MENU; return; }
    if (IsMenuConfirmPressed()) {
        TrackSelect(s_sel);
        *state = GAME_STATE_CAR_SELECT;
    }
}

void DrawTrackSelectState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    UIDrawMenuBackground();

    DrawText("SELECCION DE PISTA", sw/2 - MeasureText("SELECCION DE PISTA", (int)(40*s))/2,
             (int)(28*s), (int)(40*s), RED);
    DrawText("Carrera rapida", sw/2 - MeasureText("Carrera rapida", (int)(15*s))/2,
             (int)(78*s), (int)(15*s), LIGHTGRAY);

    float pulse = UIGetPulse();
    int listX = (int)(60*s), listY = (int)(130*s);
    for (int i = 0; i < SELECT_TRACK_N; i++) {
        int y = listY + i * (int)(56*s);
        bool sel = (i == s_sel);
        if (sel) {
            DrawRectangle(listX - (int)(10*s), y - (int)(8*s), (int)(360*s), (int)(46*s),
                          Fade(RED, 0.25f + pulse * 0.15f));
            DrawRectangleLinesEx((Rectangle){ (float)(listX - (int)(10*s)), (float)(y - (int)(8*s)),
                                               (float)(int)(360*s), (float)(int)(46*s) }, 1.5f, RED);
            DrawText(">>", listX - (int)(52*s) + (int)(sinf((float)GetTime()*6.0f)*3.0f*s),
                     y, (int)(24*s), GOLD);
        }
        DrawText(kCards[i].name, listX, y, (int)(24*s), sel ? RAYWHITE : LIGHTGRAY);
    }

    const TrackCard *c = &kCards[s_sel];
    int panelX = sw - (int)(SELECT_THUMB_W*s) - (int)(60*s);
    int panelY = (int)(130*s);
    int panelW = (int)(SELECT_THUMB_W*s) + (int)(24*s);
    int panelH = (int)(SELECT_THUMB_H*s) + (int)(150*s);
    DrawRectangle(panelX - (int)(12*s), panelY - (int)(12*s), panelW, panelH, Fade(BLACK, 0.55f));
    DrawRectangleLinesEx((Rectangle){ (float)(panelX - (int)(12*s)), (float)(panelY - (int)(12*s)),
                                      (float)panelW, (float)panelH }, 1.5f, RED);

    const Texture2D *th = ThumbOf(s_sel);
    Rectangle dst = { (float)panelX, (float)panelY, SELECT_THUMB_W*s, SELECT_THUMB_H*s };
    if (th) {
        DrawTexturePro(*th, (Rectangle){ 0, 0, (float)th->width, (float)th->height }, dst,
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangleRec(dst, (Color){ 30, 30, 38, 255 });
        DrawText("sin captura", panelX + (int)(120*s), panelY + (int)(115*s), (int)(18*s), GRAY);
    }
    DrawRectangleLinesEx(dst, 1.0f, Fade(RAYWHITE, 0.4f));

    int dy = panelY + (int)(SELECT_THUMB_H*s) + (int)(22*s);
    for (int i = 0; i < 4; i++) {
        DrawText(c->data[i], panelX, dy, (int)(14*s),
                 i == 0 ? SKYBLUE : (i == 2 ? ORANGE : LIGHTGRAY));
        dy += (int)(25*s);
    }

    DrawText("ENTER/ESPACIO: elegir coche   -   ESC: volver",
             sw/2 - MeasureText("ENTER/ESPACIO: elegir coche   -   ESC: volver", (int)(15*s))/2,
             sh - (int)(40*s), (int)(15*s), Fade(WHITE, 0.8f));
}

void UpdateCarSelectState(GameState *state, ModelSlot *slots, int *curSlot, float dt)
{
    s_showYaw += dt * 0.6f;
    if (IsMenuLeftPressed())  ModelCycleBack(slots, curSlot);
    if (IsMenuRightPressed()) ModelCycle(slots, curSlot);
    if (IsKeyPressed(KEY_C))  ModelCycleTint(slots, *curSlot);
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) { *state = GAME_STATE_TRACK_SELECT; return; }
    if (IsMenuConfirmPressed()) *state = GAME_STATE_GAMEPLAY;
}

void DrawCarSelectScene(const ModelSlot *slots, int curSlot)
{
    Camera3D cam = { { 4.6f, 2.1f, 4.6f }, { 0.0f, 0.55f, 0.0f }, { 0, 1, 0 }, 45.0f, 0 };
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 24, 24 }, (Color){ 26, 26, 32, 255 });
    DrawGrid(24, 1.0f);
    if (curSlot >= 0 && slots[curSlot].loaded) {
        const ModelSlot *sl = &slots[curSlot];
        rlPushMatrix();
        rlTranslatef(0.0f, 0.55f, 0.0f);
        rlRotatef(s_showYaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(sl->scale, sl->scale, sl->scale);
        DrawModel(sl->model, (Vector3){ sl->ox, sl->oy, sl->oz }, 1.0f, WHITE);
        rlPopMatrix();
    } else {
        DrawCube((Vector3){ 0, 0.55f, 0 }, 1.8f, 0.7f, 4.0f, GRAY);
    }
    EndMode3D();
}

void DrawCarSelectOverlay(int curSlot, const ModelSlot *slots)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    DrawText("SELECCION DE COCHE", sw/2 - MeasureText("SELECCION DE COCHE", (int)(36*s))/2,
             (int)(30*s), (int)(36*s), RED);

    char name[160] = "cubo por defecto";
    if (curSlot >= 0 && slots[curSlot].loaded) {
        const char *disp = ModelDisplayName(curSlot);
        if (disp) {
            snprintf(name, sizeof(name), "%s", disp);
        } else {
            const char *path = ModelPathOf(curSlot);
            const char *base = path ? strrchr(path, '/') : NULL;
            base = base ? base + 1 : path;
            snprintf(name, sizeof(name), "%s", base ? base : "?");
            char *dot = strrchr(name, '.');
            if (dot) *dot = '\0';
        }
    }
    DrawText(name, sw/2 - MeasureText(name, (int)(26*s))/2, sh - (int)(150*s), (int)(26*s), RAYWHITE);

    if (curSlot >= 0 && slots[curSlot].loaded)
        DrawText(TextFormat("tinte: %s   (C para cambiar)", slots[curSlot].tintName),
                 sw/2 - MeasureText(TextFormat("tinte: %s   (C para cambiar)", slots[curSlot].tintName),
                                    (int)(16*s))/2,
                 sh - (int)(112*s), (int)(16*s), SKYBLUE);

    if (curSlot >= 0 && PartsBuildFor(curSlot)) {
        int px = sw - (int)(430*s), py = (int)(90*s);
        int pw = (int)(390*s), ph = (int)(240*s);
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                             1.5f, Fade(RED, 0.8f));

        const CarBuild *b = PartsBuildFor(curSlot);
        char line[128];
        int dy = py + (int)(18*s);
        DrawText("FICHA TECNICA", px + (int)(14*s), dy, (int)(17*s), RED);
        dy += (int)(30*s);

        snprintf(line, sizeof(line), "Motor: %s", PartsEngineName(curSlot));
        DrawText(line, px + (int)(14*s), dy, (int)(14*s), ORANGE);
        dy += (int)(22*s);
        snprintf(line, sizeof(line), "  %s", PartsEngineDesc(curSlot));
        DrawText(line, px + (int)(14*s), dy, (int)(13*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Transmision: %s", PartsGearboxName(curSlot));
        DrawText(line, px + (int)(14*s), dy, (int)(14*s),
                 strcmp(PartsLayout(b), "AWD") == 0 ? SKYBLUE : GOLD);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Chasis: %s", PartsChassisName(curSlot));
        DrawText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Neumaticos: %s", PartsTireName(curSlot));
        DrawText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Frenos: %s", PartsBrakeName(curSlot));
        DrawText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
    }

    DrawText("IZQ/DER: cambiar coche   -   ENTER: correr   -   ESC: volver",
             sw/2 - MeasureText("IZQ/DER: cambiar coche   -   ENTER: correr   -   ESC: volver",
                                (int)(15*s))/2,
             sh - (int)(60*s), (int)(15*s), Fade(WHITE, 0.8f));
}
