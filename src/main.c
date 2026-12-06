#include "raylib.h"
#include "rlgl.h"
#include "common.h"
#include "input.h"
#include "menu.h"
#include "dialog_ui.h"
#include "portrait.h"
#include "options.h"
#include "select.h"
#include "hud.h"
#include "ui_core.h"
#include "car.h"
#include <string.h>
#include "parts.h"
#include "camera.h"
#include "model.h"
#include "track.h"
#include "japon.h"
#include "japon_debug.h"
#include "audio_sys.h"
#include "decor.h"
#include "save.h"
#include <stdio.h>
#include "economy.h"
#include "rival.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>

typedef struct {
    float cur;
    float last;
    float best;
    int   laps;
    int   prevValid;
    float prevU;
    int   cp[3];
} LapState;

static LapState s_lap;
static const char *s_recordCar = "?";
static bool s_introPending = false;
static bool s_introDone = false;
static ResultsInfo s_results;
static bool s_wasRecord = false;

static void LapReset(void)
{
    TrackProgressReset();
    Economy_ResetLap();
    s_results.clock = 0.0f;
    s_lap.cur = 0.0f;
    s_lap.last = 0.0f;
    s_lap.prevValid = 0;
    s_lap.prevU = 0.0f;
    memset(s_lap.cp, 0, sizeof(s_lap.cp));
    s_lap.best = SaveGetRecord(TrackName(TrackCurrent()), s_recordCar);
}

static void LapUpdate(Car *car, float dt)
{
    static const float kCp[3] = { 0.25f, 0.50f, 0.75f };
    s_lap.cur += dt;
    if (!TrackIsModelTrack()) return;

    float dist = 0.0f;
    float u = TrackProgressAt(car->position.x, car->position.z, &dist);
    if (dist > 30.0f) {
        s_lap.prevValid = 0;
        return;
    }
    if (s_lap.prevValid) {
        float d = fmodf(u - s_lap.prevU + 1.0f, 1.0f);
        if (d < 0.5f) {
            for (int k = 0; k < 3; k++) {
                float rel = fmodf(kCp[k] - s_lap.prevU + 1.0f, 1.0f);
                if (rel > 0.0f && rel <= d) s_lap.cp[k] = 1;
            }
            if (u < s_lap.prevU) {
                if (s_lap.cp[0] && s_lap.cp[1] && s_lap.cp[2]) {
                    s_lap.last = s_lap.cur;
                    s_wasRecord = (s_lap.best <= 0.0f || s_lap.last < s_lap.best);
                    if (s_wasRecord)
                        s_lap.best = s_lap.last;
                    s_lap.laps++;
                    SaveSetRecord(TrackName(TrackCurrent()), s_recordCar, s_lap.last);
                    Economy_OnLapComplete(s_lap.last, 1);
                    Economy_LastPayout(&s_results.pay);
                    s_results.time = s_lap.last;
                    s_results.best = s_lap.best;
                    s_results.isRecord = s_wasRecord;
                    s_results.clean = Economy_LapBase() >= 0 && s_results.pay.clean > 0;
                    s_results.driftPoints = Economy_DriftPending();
                    s_results.clock = 5.0f;
                    const RivalDef *rv = RivalForTrack(TrackName(TrackCurrent()));
                    if (rv != NULL) {
                        snprintf(s_results.rivalName, sizeof(s_results.rivalName),
                                 "%s", rv->nombre);
                        snprintf(s_results.rivalFrase, sizeof(s_results.rivalFrase),
                                 "%s", s_wasRecord ? rv->derrota : rv->victoria);
                    } else {
                        s_results.rivalName[0] = '\0';
                        s_results.rivalFrase[0] = '\0';
                    }
                    if (!s_introDone) s_introPending = true;
                }
                s_lap.cur = 0.0f;
                memset(s_lap.cp, 0, sizeof(s_lap.cp));
            }
        }
    }
    s_lap.prevU = u;
    s_lap.prevValid = 1;
}

static void DrawPanelBg(Rectangle r, Color fill, Color border) {
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1.0f, border);
}

static void DrawTelemetry(const Car *car, int curSlot, const ModelSlot *slots) {
    int screenH = GetScreenHeight();
    Rectangle tel = { 10.0f, (float)screenH - 241.0f, 340.0f, 197.0f };
    DrawPanelBg(tel, (Color){ 0, 0, 0, 190 }, RAYWHITE);

    int x = 18;
    int y = (int)tel.y + 8;

    UIText(TextFormat("Vel %6.2f m/s  (%5.1f km/h)", car->t_vF, car->t_vF * 3.6f),
             x, y, 18, LIGHTGRAY);
    UIText(TextFormat("vLat %+5.2f  Slip %+5.1f deg", car->t_vR, car->t_slipDeg),
             x, y + 22, 18, SKYBLUE);
    UIText(TextFormat("Yaw %+5.2f  YawRate %+5.2f", car->yaw, car->yawRate),
             x, y + 44, 18, LIGHTGRAY);
    UIText(TextFormat("Steer %+0.2f", car->steerCurrent),
             x, y + 66, 18, SKYBLUE);
    UIText(TextFormat("Drift %s  t %+4.2fs  grip %+5.1f",
                        car->drifting ? "ON " : "off",
                        car->driftTime, car->currentGrip),
             x, y + 88, 16, car->drifting ? ORANGE : DARKGRAY);

    if (curSlot < 0) {
        UIText("Modelo: ninguno (cubo)", x, y + 115, 16, LIGHTGRAY);
    } else if (slots[curSlot].loaded) {
        UIText(TextFormat("Modelo %d  esc %.3f  yOff %+.2f  yawOff %+.2f  uvFlipV %d",
                            curSlot, slots[curSlot].scale,
                            slots[curSlot].yOffset,
                            slots[curSlot].yawOffset,
                            ModelUvFlipActive() ? 1 : 0),
                 x, y + 115, 16, GREEN);
    } else {
        UIText(TextFormat("Modelo %d: %s", curSlot, ModelStatus()),
                 x, y + 115, 16, RED);
    }

    UIText(TextFormat("FPS %d", GetFPS()), x, y + 145, 18, GREEN);
    UIText(TextFormat("Decor %d inst", DecorInstanceCount()), x, y + 169, 16, ORANGE);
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
    ModelDrawBody(s, (Vector3){ s->ox, s->oy, s->oz }, WHITE);
    ModelDrawWheels((ModelSlot *)s, (Vector3){ s->ox, s->oy, s->oz }, car->steerAngle, car->wheelSpin);
    TuningDraw(s);
    rlPopMatrix();
}

static void DrawScene3D(const Car *car, const ChaseCam *cc, int curSlot, const ModelSlot *slots) {
    BeginMode3D(cc->cam);
    TrackDraw();
    DecorDraw(cc->cam.position);
    DrawCarSlot(car, curSlot, slots);
    EndMode3D();
}

static void ResetRace(Car *car, ChaseCam *cc, int curSlot) {
    const char *carKey = ModelPathOf(curSlot);
    s_recordCar = carKey ? carKey : "?";
    CarInit(car);
    const CarBuild *build = PartsBuildFor(curSlot);
    if (build) {
        CarSpec sp;
        PartsCompose(&sp, build);
        CarApplySpec(car, &sp);
    }
    car->position = TrackStartPos();
    car->yaw = TrackStartYaw();
    LapReset();
    ChaseCamSnap(cc, car);
}

static void UpdateGameplayState(Car *car, ChaseCam *cc, ModelSlot *slots, int *curSlot,
                                bool *showHud, GameState *state, float dt) {
    float sX = 0.0f, sZ = 0.0f;
    TrackSlopeAt(car->position.x, car->position.z, &sX, &sZ);
    Vector3 cf = CarForward(car);
    Vector3 cr = CarRight(car);
    float hAxle = car->wheelBase * 0.5f;
    float hTrack = 0.9f;
    float hF = TrackHeightAt(car->position.x + cf.x * hAxle, car->position.z + cf.z * hAxle);
    float hR = TrackHeightAt(car->position.x - cf.x * hAxle, car->position.z - cf.z * hAxle);
    float hRt = TrackHeightAt(car->position.x + cr.x * hTrack, car->position.z + cr.z * hTrack);
    float hLt = TrackHeightAt(car->position.x - cr.x * hTrack, car->position.z - cr.z * hTrack);
    float gY = TrackHeightAt(car->position.x, car->position.z);
    if (gY < -999.0f) gY = car->position.y - 0.5f;
    CarSetTerrain(car, gY, sX * cf.x + sZ * cf.z, sX * cr.x + sZ * cr.z,
                  atan2f(hF - hR, car->wheelBase), atan2f(hRt - hLt, 2.0f * hTrack),
                  TrackOnRoad(car->position.x, car->position.z));

    CarUpdate(car, dt);
    TrackSetListener(car->position);

    if (TrackIsJaponTrack()) {
        float roadDist = 0.0f;
        TrackProgressAt(car->position.x, car->position.z, &roadDist);
        if (roadDist > 140.0f) {
            float ryaw = car->yaw;
            Vector3 rp = TrackRespawnNearest(car->position.x, car->position.z, &ryaw);
            car->position = rp;
            car->yaw = ryaw;
            car->velocity.x = 0.0f;
            car->velocity.y = 0.0f;
            car->velocity.z = 0.0f;
            car->yawRate = 0.0f;
            ChaseCamSnap(cc, car);
        }
    }

    Vector2 wallN;
    float wallPen;
    if (TrackWallHit(car->position, 1.15f, &wallN, &wallPen)) {
        Economy_NoteWallHit();
        car->position.x += wallN.x * wallPen;
        car->position.z += wallN.y * wallPen;
        float vn = car->velocity.x * wallN.x + car->velocity.z * wallN.y;
        if (vn < 0.0f) {
            car->velocity.x -= 1.35f * vn * wallN.x;
            car->velocity.z -= 1.35f * vn * wallN.y;
            car->yawRate *= 0.80f;
        }
    }

    if (car->drifting) Economy_AddDrift(car->driftAmount * fabsf(car->t_vF) * dt);

    float gndY = TrackHeightAt(car->position.x, car->position.z);
    if (gndY > -999.0f) car->position.y = gndY + 0.5f;
    ChaseCamUpdate(cc, car, dt);

    if (IsKeyPressed(KEY_F1)) *showHud = !*showHud;
    if (IsKeyPressed(KEY_F7)) ModelToggleUvFlipV();
    if (IsKeyPressed(KEY_TAB)) ModelCycle(slots, curSlot);
    if (IsKeyPressed(KEY_C))   ModelCycleTint(slots, *curSlot);
    ModelHandleAdjust(slots, *curSlot, dt);
    static const int trackKeys[] = { KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE,
                                     KEY_SIX, KEY_SEVEN, KEY_EIGHT, KEY_NINE, KEY_ZERO };
    int nKeys = (int)(sizeof(trackKeys) / sizeof(trackKeys[0]));
    if (nKeys > TrackCount()) nKeys = TrackCount();
    for (int i = 0; i < nKeys; i++) {
        if (IsKeyPressed(trackKeys[i]) && TrackCurrent() != i) {
            TrackSelect(i);
            ResetRace(car, cc, *curSlot);
            break;
        }
    }
    if (IsKeyPressed(KEY_R)) ResetRace(car, cc, *curSlot);
    LapUpdate(car, dt);
    if (IsGameplayExitPressed()) *state = GAME_STATE_PAUSE;
}

int main(void) {
    const int W = 960, H = 540;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(W, H, "1th-finishline");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    InitInputSystem();
    SaveInit();
    for (int a = 0; a < INPUT_ACTION_COUNT; a++) {
        int savedKey = SaveGetActionKey(a);
        if (savedKey > 0) SetActionKey((GameAction)a, savedKey);
    }
    AudioSysInit();
    OptionsApplyPersisted();

    Car car; CarInit(&car);
    {
        CarSpec sp;
        const CarBuild *build = PartsBuildFor(0);
        if (build) {
            PartsCompose(&sp, build);
            CarApplySpec(&car, &sp);
        }
    }
    ChaseCam cc; ChaseCamInit(&cc); ChaseCamSnap(&cc, &car);

    ModelSlot slots[MODEL_COUNT] = {0};
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    const char *startEnv = getenv("1TH_START_TRACK");
    if (startEnv) {
        int startIdx = atoi(startEnv);
        if (startIdx > 0 && startIdx < TrackCount()) TrackSelect(startIdx);
        else TrackBuild();
    }
    else TrackBuild();
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();
    ChaseCamSnap(&cc, &car);

    GameState state = GAME_STATE_LOGO;
    bool showHud = true;
    bool devMode = false;
    bool restart = false;

    while (!WindowShouldClose() && state != GAME_STATE_QUIT) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;

        SaveAutosave(dt);
        UpdateSystemInputs(&devMode);
        UpdateDeveloperShortcuts(&devMode, &car);
        if (devMode && TrackIsJaponTrack()) {
            if (IsKeyPressed(KEY_F9)) JaponDebugBugMark(car.position);
            if (IsKeyPressed(KEY_F10)) JaponDebugBugDump();
        }

        GameState prevState = state;

        /* 1TH_AUTOPLAY: reproue sin input la transicion menu->mundo abierto
           (LOGO->MENU->pistas->coche con ciclos->GAMEPLAY). Para harnesses
           headless; no afecta el juego normal. */
        if (getenv("1TH_AUTOPLAY")) {
            static float autoT = 0.0f;
            autoT += dt;
            if (state == GAME_STATE_LOGO && autoT > 3.5f) {
                state = GAME_STATE_MENU;
            } else if (state == GAME_STATE_MENU && autoT > 4.5f) {
                state = GAME_STATE_TRACK_SELECT;
            } else if (state == GAME_STATE_TRACK_SELECT && autoT > 5.5f) {
                TrackSelect(3);
                state = GAME_STATE_CAR_SELECT;
            } else if (state == GAME_STATE_CAR_SELECT && autoT > 6.0f && autoT < 9.0f) {
                static float cycT = 0.0f;
                cycT += dt;
                if (cycT > 0.7f) {
                    cycT = 0.0f;
                    ModelCycle(slots, &curSlot);
                }
            } else if (state == GAME_STATE_CAR_SELECT && autoT > 9.0f) {
                state = GAME_STATE_GAMEPLAY;
            }
        }

        switch (state) {
            case GAME_STATE_LOGO:     UpdateLogoState(&state, dt); break;
            case GAME_STATE_MENU:     UpdateMenuState(&state); break;
            case GAME_STATE_OPTIONS:  UpdateOptionsMenu(&state); break;
            case GAME_STATE_TRACK_SELECT: UpdateTrackSelectState(&state); break;
            case GAME_STATE_CAR_SELECT: UpdateCarSelectState(&state, slots, &curSlot, dt); break;
            case GAME_STATE_GAMEPLAY: UpdateGameplayState(&car, &cc, slots, &curSlot, &showHud, &state, dt); break;
            case GAME_STATE_PAUSE:    UpdatePauseState(&state, &restart); break;
            case GAME_STATE_EXTRAS:   UpdateExtrasState(&state); break;
            case GAME_STATE_DIALOG:   UpdateDialogState(&state, dt); break;
            default:                  break;
        }

        AudioSysUpdate((state == GAME_STATE_GAMEPLAY) ? &car : NULL, curSlot, dt);

        if (restart) {
            ResetRace(&car, &cc, curSlot);
            restart = false;
        } else if (state == GAME_STATE_GAMEPLAY && prevState != GAME_STATE_GAMEPLAY
                   && prevState != GAME_STATE_PAUSE && prevState != GAME_STATE_DIALOG) {
            ResetRace(&car, &cc, curSlot);
        }

        PortraitsSetAnimated(state == GAME_STATE_DIALOG);
        if (state == GAME_STATE_DIALOG) PortraitsUpdate(dt);
        if (s_introPending && state == GAME_STATE_GAMEPLAY) {
            s_introPending = false;
            s_introDone = true;
            DialogUiSetReturnState(GAME_STATE_GAMEPLAY);
            DialogUiLoad("assets/dialogos/intro.txt");
            state = GAME_STATE_DIALOG;
        }

        BeginDrawing();

        if (state == GAME_STATE_LOGO || state == GAME_STATE_MENU || state == GAME_STATE_OPTIONS
            || state == GAME_STATE_EXTRAS || state == GAME_STATE_TRACK_SELECT) {
            ClearBackground(BLACK);
            switch (state) {
                case GAME_STATE_LOGO:    DrawLogoState(); break;
                case GAME_STATE_MENU:    DrawMenuState(); break;
                case GAME_STATE_OPTIONS: DrawOptionsMenu(); break;
                case GAME_STATE_EXTRAS:  DrawExtrasState(); break;
                case GAME_STATE_TRACK_SELECT: DrawTrackSelectState(); break;
                default:                 break;
            }
        } else if (state == GAME_STATE_DIALOG) {
            DrawDialogState();
        } else if (state == GAME_STATE_CAR_SELECT) {
            ClearBackground((Color){ 18, 18, 24, 255 });
            DrawCarSelectScene(slots, curSlot);
            DrawCarSelectOverlay(curSlot, slots);
        } else {
            ClearBackground(SKYBLUE);
            DrawScene3D(&car, &cc, curSlot, slots);
            DrawTrackStrip();
            DrawCarHUD(&car);
            DrawLapHud(&(LapHudInfo){
                .cur = s_lap.cur, .last = s_lap.last, .best = s_lap.best,
                .laps = s_lap.laps,
                .cp = { s_lap.cp[0] != 0, s_lap.cp[1] != 0, s_lap.cp[2] != 0 },
            });
            DrawMoneyHud(SaveGetMoney());
            if (s_results.clock > 0.0f) {
                s_results.clock -= dt;
                DrawResultsHud(&s_results);
            }
            if (showHud) DrawTelemetry(&car, curSlot, slots);
            if (state == GAME_STATE_PAUSE) {
                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
                DrawPauseState();
            }
        }

        if (devMode) {
            DrawFPS(GetScreenWidth() - 70, 10);
            if (TrackIsJaponTrack()) {
                DrawText(JaponPerfLine(), 10, 30, 16, LIME);
                DrawText("F9 marca bug (bug_report.txt) | F10 vuelca lista", 10, 50, 14, LIME);
                JaponDebugMinimapDraw(car.position);
            }
        }

        EndDrawing();
    }

    ModelUnloadAll(slots);
    TrackUnload();
    JaponDebugUnload();
    DecorUnload();
    AudioSysShutdown();
    SavePersist();
    CloseWindow();
    return 0;
}
