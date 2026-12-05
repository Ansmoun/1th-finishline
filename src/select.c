#define _POSIX_C_SOURCE 200809L
#include "select.h"
#include "ui_core.h"
#include "input.h"
#include "parts.h"
#include "track.h"
#include "save.h"
#include "vinyl.h"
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

#define SELECT_TRACK_N 4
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
    { "MUNDO (PROTOTIPO)", "assets/tracks/mundo_thumb.png",
      { "Origen: generado por codigo (src/world.c)",
        "Terreno 256x256 m  -  touge de ~400 m",
        "Muros por distancia lateral: 1.15 m",
        "Prototipo 1 tile  -  altura analitica" } },
    { "JAPON (AKAGI)", "assets/mundo_japon/preview.png",
      { "Origen: OSM + DEM Terrarium (src/japon.c)",
        "Trazada real de la Maebashi-Akagi: 15.0 km",
        "Subida 598 -> 1428 m  -  pendiente <= 12%",
        "Pueblo de Ogo  -  heightmap 1:1" } },
};

static int s_scroll = 0;
#define SELECT_VISIBLE 7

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
    int prev = s_sel;
    if (IsMenuUpPressed())   s_sel = (s_sel - 1 + SELECT_TRACK_N) % SELECT_TRACK_N;
    if (IsMenuDownPressed()) s_sel = (s_sel + 1) % SELECT_TRACK_N;
    if (s_sel < s_scroll) s_scroll = s_sel;
    if (s_sel >= s_scroll + SELECT_VISIBLE) s_scroll = s_sel - SELECT_VISIBLE + 1;
    if (s_sel != prev && (s_sel == 0 || s_sel == SELECT_TRACK_N - 1)) s_scroll = s_sel <= SELECT_VISIBLE - 1 ? 0 : s_sel - SELECT_VISIBLE + 1;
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

    UIText("SELECCION DE PISTA", sw/2 - UIMeasureText("SELECCION DE PISTA", (int)(40*s))/2,
             (int)(28*s), (int)(40*s), RED);
    UIText("Carrera rapida", sw/2 - UIMeasureText("Carrera rapida", (int)(15*s))/2,
             (int)(78*s), (int)(15*s), LIGHTGRAY);

    float pulse = UIGetPulse();
    int listX = (int)(60*s), listY = (int)(130*s);
    int rowStep = (int)(48*s);
    int maxScroll = SELECT_TRACK_N - SELECT_VISIBLE;
    if (maxScroll < 0) maxScroll = 0;
    if (s_scroll > maxScroll) s_scroll = maxScroll;
    int visible = SELECT_TRACK_N - s_scroll;
    if (visible > SELECT_VISIBLE) visible = SELECT_VISIBLE;
    for (int row = 0; row < visible; row++) {
        int i = s_scroll + row;
        int y = listY + row * rowStep;
        bool sel = (i == s_sel);
        if (sel) {
            DrawRectangle(listX - (int)(10*s), y - (int)(8*s), (int)(360*s), (int)(40*s),
                          Fade(RED, 0.25f + pulse * 0.15f));
            DrawRectangleLinesEx((Rectangle){ (float)(listX - (int)(10*s)), (float)(y - (int)(8*s)),
                                               (float)(int)(360*s), (float)(int)(40*s) }, 1.5f, RED);
            UIText(">>", listX - (int)(52*s) + (int)(sinf((float)GetTime()*6.0f)*3.0f*s),
                     y, (int)(22*s), GOLD);
        }
        UIText(kCards[i].name, listX, y, (int)(22*s), sel ? RAYWHITE : LIGHTGRAY);
    }
    if (maxScroll > 0)
        UIText(TextFormat("%d/%d", s_sel + 1, SELECT_TRACK_N),
                 listX + (int)(300*s), listY + visible * rowStep + (int)(6*s),
                 (int)(14*s), GRAY);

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
        UIText("sin captura", panelX + (int)(120*s), panelY + (int)(115*s), (int)(18*s), GRAY);
    }
    DrawRectangleLinesEx(dst, 1.0f, Fade(RAYWHITE, 0.4f));

    int dy = panelY + (int)(SELECT_THUMB_H*s) + (int)(22*s);
    for (int i = 0; i < 4; i++) {
        UIText(c->data[i], panelX, dy, (int)(14*s),
                 i == 0 ? SKYBLUE : (i == 2 ? ORANGE : LIGHTGRAY));
        dy += (int)(25*s);
    }
    float rec = SaveGetBestRecordForTrack(TrackName(s_sel));
    char recBuf[32];
    if (rec > 0.0f) {
        int m = (int)(rec / 60.0f);
        snprintf(recBuf, sizeof(recBuf), "Record: %d:%05.2f", m, rec - 60.0f * m);
    } else {
        snprintf(recBuf, sizeof(recBuf), "Record: --:--.--");
    }
    DrawText(recBuf, panelX, dy, (int)(14*s), GOLD);
    dy += (int)(25*s);

    UIText("ENTER/ESPACIO: elegir coche   -   ESC: volver",
             sw/2 - UIMeasureText("ENTER/ESPACIO: elegir coche   -   ESC: volver", (int)(15*s))/2,
             sh - (int)(40*s), (int)(15*s), Fade(WHITE, 0.8f));
}

static void PersistTuning(const ModelSlot *sl, const char *carId)
{
    if (!sl || !carId) return;
    SaveSetCarTuning(carId, sl->tuning.spoiler, sl->tuning.colorIdx,
                     sl->tuning.wheelSet);
}

static void PersistVinyl(const ModelSlot *sl, const char *carId)
{
    if (!sl || !carId) return;
    const VinylState *v = &sl->vinyl;
    if (v->decal < 0) {
        SaveSetCarVinyl(carId, "", 0.0f, 0.0f, 0.0f, 0, 0);
        return;
    }
    SaveSetCarVinyl(carId, v->name, v->x, v->y, v->scale,
                    v->rotSteps, v->flipH ? 1 : 0);
}

void UpdateCarSelectState(GameState *state, ModelSlot *slots, int *curSlot, float dt)
{
    s_showYaw += dt * 0.6f;
    ModelSlot *sl = (*curSlot >= 0) ? &slots[*curSlot] : NULL;
    VinylState *v = (sl && sl->loaded) ? &sl->vinyl : NULL;
    if (v && v->editMode) s_showYaw -= dt * 0.6f; /* coche quieto en modo vinilo */

    if (IsKeyPressed(KEY_F7)) ModelToggleUvFlipV();
    if (IsKeyPressed(KEY_V) && v) {
        v->editMode = !v->editMode;
        if (v->editMode && VinylCount() <= 0) VinylScan();
    }
    if (v && v->editMode) {
        VinylHandleInput(v, &sl->model);
        PersistVinyl(sl, ModelPathOf(*curSlot));
    } else {
        if (IsMenuLeftPressed())  ModelCycleBack(slots, curSlot);
        if (IsMenuRightPressed()) ModelCycle(slots, curSlot);
    }
    /* en modo vinilo las teclas de tuning no aplican: el foco es el decal
       (flechas mueven, S/A escala, R rota, F refleja) y C/T/Y/U podrían
       cambiar el coche sin que el jugador lo note */
    bool vinylEditing = (v && v->editMode);
    if (IsKeyPressed(KEY_C) && sl && sl->loaded && !vinylEditing) {
        ModelCycleTint(slots, *curSlot);
        TuningRebakeWheels(sl);
    }
    if (IsKeyPressed(KEY_T) && sl && sl->loaded && !vinylEditing) {
        TuningCycleSpoiler(sl);
        PersistTuning(sl, ModelPathOf(*curSlot));
    }
    if (IsKeyPressed(KEY_Y) && sl && sl->loaded && !vinylEditing) {
        TuningCycleSpoilerColor(sl);
        PersistTuning(sl, ModelPathOf(*curSlot));
    }
    if (IsKeyPressed(KEY_U) && sl && sl->loaded && !vinylEditing) {
        TuningCycleWheels(sl);
        PersistTuning(sl, ModelPathOf(*curSlot));
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        if (v && v->editMode) {
            v->editMode = false;
            return;
        }
        *state = GAME_STATE_TRACK_SELECT;
        return;
    }
    if (IsMenuConfirmPressed() && !(v && v->editMode)) *state = GAME_STATE_GAMEPLAY;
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
        ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
        ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f);
        TuningDraw(sl);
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

    UIText("SELECCION DE COCHE", sw/2 - UIMeasureText("SELECCION DE COCHE", (int)(36*s))/2,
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
    UIText(name, sw/2 - UIMeasureText(name, (int)(26*s))/2, sh - (int)(150*s), (int)(26*s), RAYWHITE);

    if (curSlot >= 0 && slots[curSlot].loaded)
        UIText(TextFormat("tinte: %s   (C para cambiar)", slots[curSlot].tintName),
                 sw/2 - UIMeasureText(TextFormat("tinte: %s   (C para cambiar)", slots[curSlot].tintName),
                                    (int)(16*s))/2,
                 sh - (int)(112*s), (int)(16*s), SKYBLUE);

    if (curSlot >= 0 && slots[curSlot].loaded && slots[curSlot].vinyl.editMode) {
        const VinylState *v = &slots[curSlot].vinyl;
        int px = (int)(40*s), py = (int)(90*s);
        int pw = (int)(330*s), ph = (int)(170*s);
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                             1.5f, Fade(SKYBLUE, 0.9f));
        int dy = py + (int)(16*s);
        UIText("MODO VINILO", px + (int)(14*s), dy, (int)(17*s), SKYBLUE);
        /* miniatura del decal seleccionado (o el primero si es -1) */
        int pvIdx = (v->decal >= 0) ? v->decal : (VinylCount() > 0 ? 0 : -1);
        if (pvIdx >= 0) {
            Texture2D pv = VinylGetTexture(pvIdx);
            if (pv.id != 0) {
                int box = (int)(64*s);
                int bx = px + pw - box - (int)(12*s);
                int by = py + (int)(12*s);
                DrawRectangle(bx - 2, by - 2, box + 4, box + 4, Fade(BLACK, 0.7f));
                DrawRectangleLinesEx((Rectangle){ (float)bx - 2, (float)by - 2,
                                      (float)box + 4, (float)box + 4 }, 1.0f,
                                      Fade(SKYBLUE, 0.7f));
                float k = (pv.width > pv.height)
                              ? (float)box / (float)pv.width
                              : (float)box / (float)pv.height;
                int dw = (int)(pv.width * k), dh = (int)(pv.height * k);
                DrawTexturePro(pv,
                               (Rectangle){ 0, 0, (float)pv.width, (float)pv.height },
                               (Rectangle){ (float)(bx + (box - dw)/2),
                                            (float)(by + (box - dh)/2),
                                            (float)dw, (float)dh },
                               (Vector2){ 0, 0 }, 0.0f, WHITE);
            }
        }
        dy += (int)(28*s);
        UIText(TextFormat("decal: %s", v->name), px + (int)(14*s), dy, (int)(14*s), RAYWHITE);
        dy += (int)(22*s);
        UIText(TextFormat("pos %.2f,%.2f  esc %.2f  rot %d  flip %s",
                          v->x, v->y, v->scale, v->rotSteps * 90,
                          v->flipH ? "si" : "no"),
               px + (int)(14*s), dy, (int)(13*s), LIGHTGRAY);
        dy += (int)(22*s);
        if (VinylCount() <= 0)
            UIText("sin PNGs: ponlos en vinilos/ o VINYL_DIR",
                   px + (int)(14*s), dy, (int)(12*s), ORANGE);
        else
            UIText("V: decal   flechas: mover   S/A: escala",
                   px + (int)(14*s), dy, (int)(12*s), GRAY);
        dy += (int)(20*s);
        UIText("R: rotar 90   F: reflejar   ESC: salir",
               px + (int)(14*s), dy, (int)(12*s), GRAY);
    } else {
        UIText("C: tinte   V: vinilos (PNG propios)   T/Y: aleron+color   U: llantas",
               sw/2 - UIMeasureText("C: tinte   V: vinilos (PNG propios)   T/Y: aleron+color   U: llantas",
                                    (int)(14*s))/2,
               sh - (int)(88*s), (int)(14*s), Fade(SKYBLUE, 0.9f));
    }

    if (curSlot >= 0 && slots[curSlot].loaded) {
        const TuningState *tu = &slots[curSlot].tuning;
        UIText(TextFormat("aleron: %s (%s)   llantas: %s", TuningSpoilerName(tu->spoiler),
                          TuningSpoilerColorName(tu->colorIdx),
                          TuningWheelName(tu->wheelSet)),
               sw/2 - UIMeasureText(TextFormat("aleron: %s (%s)   llantas: %s",
                                   TuningSpoilerName(tu->spoiler),
                                   TuningSpoilerColorName(tu->colorIdx),
                                   TuningWheelName(tu->wheelSet)),
                                   (int)(14*s))/2,
               sh - (int)(66*s), (int)(14*s), Fade(GOLD, 0.9f));
    }

    if (curSlot >= 0 && PartsBuildFor(curSlot)) {
        int px = sw - (int)(430*s), py = (int)(90*s);
        int pw = (int)(390*s), ph = (int)(240*s);
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.55f));
        DrawRectangleLinesEx((Rectangle){ (float)px, (float)py, (float)pw, (float)ph },
                             1.5f, Fade(RED, 0.8f));

        const CarBuild *b = PartsBuildFor(curSlot);
        char line[128];
        int dy = py + (int)(18*s);
        UIText("FICHA TECNICA", px + (int)(14*s), dy, (int)(17*s), RED);
        dy += (int)(30*s);

        snprintf(line, sizeof(line), "Motor: %s", PartsEngineName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), ORANGE);
        dy += (int)(22*s);
        snprintf(line, sizeof(line), "  %s", PartsEngineDesc(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(13*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Transmision: %s", PartsGearboxName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s),
                 strcmp(PartsLayout(b), "AWD") == 0 ? SKYBLUE : GOLD);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Chasis: %s", PartsChassisName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Neumaticos: %s", PartsTireName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
        dy += (int)(24*s);

        snprintf(line, sizeof(line), "Frenos: %s", PartsBrakeName(curSlot));
        UIText(line, px + (int)(14*s), dy, (int)(14*s), LIGHTGRAY);
    }

    UIText("IZQ/DER: cambiar coche   -   ENTER: correr   -   ESC: volver",
             sw/2 - UIMeasureText("IZQ/DER: cambiar coche   -   ENTER: correr   -   ESC: volver",
                                (int)(15*s))/2,
             sh - (int)(60*s), (int)(15*s), Fade(WHITE, 0.8f));
}
