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
#include "world.h"
#include "japon.h"
#include "japon_debug.h"
#include "audio_sys.h"
#include "decor.h"
#include "save.h"
#include <stdio.h>
#include "economy.h"
#include "rival.h"
#include "rival_car.h"
#include "garage.h"
#include "tutorial.h"
#include "capitulos.h"
#include "eventos.h"
#include "liga.h"
#include "pois.h"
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
/* J3: barra de SP estilo TXR - el que va detras sangra. */
static float s_spPlayer = 100.0f;
static float s_spRival = 100.0f;
/* J3 (feedback TXR): aviso instantaneo al romperse una SP. */
static float s_spMsgT = 0.0f;
static bool s_spMsgWon = false;

static void SpFlashMsg(bool won)
{
    s_spMsgT = 3.5f;
    s_spMsgWon = won;
}
/* A1: musica procedural (propuesta pendiente de aprobacion). */
static Music s_musicMenu = { 0 };
static Music s_musicRace = { 0 };
static int s_musicWhich = 0;   /* 0 = nada, 1 = menu, 2 = carrera */
static float s_musicVol = 0.0f;

static void MusicUpdate(GameState state, float dt)
{
    if (!IsAudioDeviceReady()) return;
    int want = 0;
    if (state == GAME_STATE_GAMEPLAY || state == GAME_STATE_PAUSE
        || state == GAME_STATE_DIALOG)
        want = 2;
    else if (state != GAME_STATE_QUIT)
        want = 1;
    float target = OptionsGetMusicVolume();
    s_musicVol += (target - s_musicVol) * (1.0f - expf(-6.0f * dt));
    if (want != s_musicWhich) {
        Music *cur = (s_musicWhich == 1) ? &s_musicMenu
                   : (s_musicWhich == 2) ? &s_musicRace : NULL;
        if (cur && IsMusicStreamPlaying(*cur)) StopMusicStream(*cur);
        s_musicWhich = want;
        Music *nxt = (want == 1) ? &s_musicMenu : (want == 2) ? &s_musicRace : NULL;
        if (nxt) {
            PlayMusicStream(*nxt);
            SeekMusicStream(*nxt, 0.0f);
        }
    }
    if (s_musicWhich == 1) { SetMusicVolume(s_musicMenu, s_musicVol); UpdateMusicStream(s_musicMenu); }
    else if (s_musicWhich == 2) { SetMusicVolume(s_musicRace, s_musicVol); UpdateMusicStream(s_musicRace); }
}

static void MusicUnload(void)
{
    if (IsMusicStreamPlaying(s_musicMenu)) StopMusicStream(s_musicMenu);
    if (IsMusicStreamPlaying(s_musicRace)) StopMusicStream(s_musicRace);
    if (s_musicMenu.frameCount > 0) UnloadMusicStream(s_musicMenu);
    if (s_musicRace.frameCount > 0) UnloadMusicStream(s_musicRace);
    s_musicMenu.frameCount = 0;
    s_musicRace.frameCount = 0;
}

static bool s_introPending = false;
static bool s_introDone = false;
static ResultsInfo s_results;
static bool s_wasRecord = false;

/* #16: exclusion mutua de modos — un solo modo activo por carrera, dictado
 * por el evento armado en EXTRAS; sin evento = carrera libre sin modos
 * (sin rival, sin barras SP, sin liga, sin contrarreloj). */
typedef enum {
    RACE_MODE_LIBRE = 0,
    RACE_MODE_DUELO,
    RACE_MODE_TIEMPO,
    RACE_MODE_SPRINT,
} RaceMode;

static RaceMode RaceModeResolve(void)
{
    const EventoDef *ev = EventosArmada();
    if (ev == NULL || strcmp(ev->pista, TrackName(TrackCurrent())) != 0)
        return RACE_MODE_LIBRE;
    if (!strcmp(ev->tipo, "sprint")) return RACE_MODE_SPRINT;
    if (!strcmp(ev->tipo, "duelo"))  return RACE_MODE_DUELO;
    return RACE_MODE_TIEMPO;
}

/* Aviso de sentido contrario (estado compartido con LapReset) */
static float s_wrongWayT = 0.0f;
static float s_wwPrevU = 0.0f;
static bool  s_wwPrevValid = false;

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
    s_wrongWayT = 0.0f;
    s_wwPrevValid = false;
}

/* Progreso por tipo de pista: TrackProgressAt no cubre el Mundo
   (RouteProgressAt sin ruta cargada); ahi manda WorldProgressAt. */
static float RaceProgressAny(float x, float z, float *dist)
{
    if (!TrackIsJaponTrack() && !TrackIsModelTrack())
        return WorldProgressAt(x, z, dist);
    return TrackProgressAt(x, z, dist);
}

/* Aviso de sentido contrario: progreso u retrocediendo > 1.2 s con el
   coche en marcha (legibilidad de conduccion; evita vueltas trampa). */
static void WrongWayUpdate(const Car *car, float dt)
{
    float dist = 0.0f;
    float u = RaceProgressAny(car->position.x, car->position.z, &dist);
    if (dist > 30.0f || car->absVel < 4.0f) {
        s_wrongWayT = 0.0f;
        s_wwPrevValid = false;
        return;
    }
    if (s_wwPrevValid) {
        float d = fmodf(u - s_wwPrevU + 1.0f, 1.0f);
        if (d > 0.5f) d -= 1.0f;
        if (d < -1e-5f) s_wrongWayT += dt;
        else s_wrongWayT = 0.0f;
    }
    s_wwPrevU = u;
    s_wwPrevValid = true;
}

static void DrawWrongWayHud(void)
{
    if (s_wrongWayT < 1.2f) return;
    float s = UIHudS();
    if ((((int)(GetTime() * 3.0f)) % 2) != 0) return;
    const char *msg = "SENTIDO CONTRARIO";
    int fs = (int)(22 * s);
    int w = UIMeasureText(msg, fs);
    int x = GetScreenWidth() / 2 - w / 2;
    int y = (int)(96 * s);
    DrawRectangle(x - (int)(12 * s), y - (int)(6 * s), w + (int)(24 * s),
                  fs + (int)(12 * s), (Color){ 120, 20, 20, 200 });
    UIText(msg, x, y, fs, RAYWHITE);
}

static void LapUpdate(Car *car, float dt)
{
    static const float kCp[3] = { 0.25f, 0.50f, 0.75f };
    s_lap.cur += dt;
    /* J4: sprint armado - la carrera termina en la meta, no al cruzar
       la linea de vuelta. Requiere los checkpoints previos a la meta. */
    const EventoDef *sev = EventosArmada();
    if (sev != NULL && !strcmp(sev->tipo, "sprint") && sev->meta > 0.0f
        && strcmp(sev->pista, TrackName(TrackCurrent())) == 0) {
        float distS = 0.0f;
        float u = RaceProgressAny(car->position.x, car->position.z, &distS);
        if (distS > 30.0f) return;
        static const float kCpS[3] = { 0.25f, 0.50f, 0.75f };
        bool cpOk = true;
        if (TrackIsModelTrack())
            for (int k = 0; k < 3; k++)
                if (kCpS[k] < sev->meta && !s_lap.cp[k]) cpOk = false;
        if (u >= sev->meta && cpOk) {
            s_lap.last = s_lap.cur;
            s_lap.cur = 0.0f;
            memset(s_lap.cp, 0, sizeof(s_lap.cp));
            s_lap.prevValid = 0;
            memset(&s_results, 0, sizeof(s_results));
            s_results.time = s_lap.last;
            s_results.best = s_lap.best;
            s_results.deltaBest = s_lap.last - s_lap.best;
            s_results.sprint = true;
            s_results.objetivo = sev->objetivo;
            s_results.clock = 5.0f;
            AudioSysResultsJingle();
            const EventoDef *evDone =
                EventosNotifySprint(TrackName(TrackCurrent()), s_lap.last);
            s_results.evWon = (evDone != NULL);
            s_results.evReward = evDone ? evDone->recompensa : 0;
            if (!s_introDone) s_introPending = true;
            return;
        }
  }
    /* FIX progresion: el Mundo (prototipo) NO es pista modelo pero si
       tiene ruta cerrada (WorldProgressAt): sin esto sus vueltas nunca
       se completaban y el duelo de Rin y el trigger del cap1 (record en
       Mundo) eran inalcanzables. Japon queda sin vueltas (ruta abierta). */
    if (TrackIsJaponTrack()) return;

    float dist = 0.0f;
    float u = RaceProgressAny(car->position.x, car->position.z, &dist);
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
                    CapitulosNotifyLap();
                    EventosNotifyLap(TrackName(TrackCurrent()), s_lap.last,
                                     Economy_LapBase() >= 0);
                    /* J2: en duelo el puesto sale del veredicto real */
                    int pos = 1;
                    {
                        const RivalCarState *rcs0 = RivalCarGet();
                        if (RivalCarActive() && rcs0->laps > 0
                            && s_lap.last > rcs0->lastLap
                            && !(s_spRival <= 0.01f && s_spPlayer > 0.01f))
                            pos = 2;
                        if (RivalCarActive() && s_spPlayer <= 0.01f)
                            pos = 2;
                    }
                    Economy_OnLapComplete(s_lap.last, pos);
                    Economy_LastPayout(&s_results.pay);
                    s_results.time = s_lap.last;
                    s_results.best = s_lap.best;
                    s_results.deltaBest = s_lap.last - s_lap.best;
                    s_results.isRecord = s_wasRecord;
                    {
                        const RivalCarState *rcsT = RivalCarGet();
                        if (RivalCarActive() && rcsT->laps > 0)
                            s_results.rivalTime = rcsT->lastLap;
                    }
                    s_results.clean = Economy_LapBase() >= 0 && s_results.pay.clean > 0;
                    s_results.driftPoints = Economy_DriftPending();
                    s_results.clock = 5.0f;
                    AudioSysResultsJingle();
                    /* J1: sin rival activo (contrarreloj) no hay veredicto
                       de duelo ni victoria de liga: solo el reloj. */
                    const RivalDef *rv = RivalCarActive()
                                       ? RivalForTrack(TrackName(TrackCurrent()))
                                       : NULL;
                    if (rv != NULL) {
                        const RivalCarState *rcs = RivalCarGet();
                        bool beatRival = !RivalCarActive()
                                     || rcs->laps == 0
                                     || s_lap.last <= rcs->lastLap;
                        if (RivalCarActive() && rcs->laps > 0) {
                            if (s_spRival <= 0.01f && s_spPlayer > 0.01f)
                                beatRival = true;
                            else if (s_spPlayer <= 0.01f)
                                beatRival = false;
                        }
                        snprintf(s_results.rivalName, sizeof(s_results.rivalName),
                                 "%s", rv->nombre);
                        snprintf(s_results.rivalFrase, sizeof(s_results.rivalFrase),
                                 "%s", beatRival ? rv->derrota : rv->victoria);
                        snprintf(s_results.rivalRetrato, sizeof(s_results.rivalRetrato),
                                 "%s", rv->retrato);
                        s_results.beatRival = beatRival;
                        EventosNotifyDuel(TrackName(TrackCurrent()), beatRival);
                        LigaNotifyWin(TrackName(TrackCurrent()), beatRival);
                        /* J6: bolsa del campeon de la liga (una sola vez) */
                        if (LigaCount() > 0
                            && LigaDoneCount() == LigaCount()
                            && SaveGetOptionInt("liga:bonus", 0) == 0) {
                            SaveSetOptionInt("liga:bonus", 1);
                            SaveAddMoney(3000);
                        }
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

/* U4: telemetria real — G-G, slip por eje, transferencia de carga e inputs,
   todo derivado de lo que car.c ya calcula (sin tocar BRAVO). */
static void DrawTelemetry(const Car *car, int curSlot, const ModelSlot *slots,
                          bool devMode) {
    float s = UIHudS();
    int sh = GetScreenHeight();
    int W = (int)(340 * s), H = (int)(200 * s);
    int px = (int)(10 * s);
    int py = sh - H - (int)(70 * s);
    DrawPanelBg((Rectangle){ (float)px, (float)py, (float)W, (float)H },
                (Color){ 0, 0, 0, 190 }, RAYWHITE);

    /* --- G-G diagram --- */
    int gs = (int)(86 * s);
    int gx = px + (int)(14 * s), gy = py + (int)(30 * s);
    float gcx = gx + gs * 0.5f, gcy = gy + gs * 0.5f;
    DrawRectangleLinesEx((Rectangle){ (float)gx, (float)gy, (float)gs, (float)gs },
                         1.0f, DARKGRAY);
    DrawCircleLines((int)gcx, (int)gcy, gs * 0.5f, (Color){ 70, 70, 80, 255 });
    DrawLine(gx, (int)gcy, gx + gs, (int)gcy, (Color){ 70, 70, 80, 255 });
    DrawLine((int)gcx, gy, (int)gcx, gy + gs, (Color){ 70, 70, 80, 255 });
    float gLat = car->accelLocal.y / 9.81f;
    float gLong = car->accelLocal.x / 9.81f;
    float dotX = gLat, dotY = -gLong;
    float m = fabsf(dotX) > fabsf(dotY) ? fabsf(dotX) : fabsf(dotY);
    if (m > 1.6f) { dotX *= 1.6f / m; dotY *= 1.6f / m; }
    DrawCircleV((Vector2){ gcx + dotX * gs * 0.3125f, gcy + dotY * gs * 0.3125f },
                4.0f * s, car->drifting ? ORANGE : LIME);
    UIText("G-G", gx + 4, gy + 4, (int)(12 * s), GRAY);

    int nx = gx + gs + (int)(12 * s);
    UIText(TextFormat("gLat  %+4.2f", gLat), nx, gy, (int)(14 * s), SKYBLUE);
    UIText(TextFormat("gLong %+4.2f", gLong), nx, gy + (int)(18 * s),
           (int)(14 * s), SKYBLUE);

    /* slip por eje (frontal derivado igual que car.c; trasero expuesto) */
    const CarSpec *sp = &car->spec;
    float a = sp->wheelBase * sp->cgFrontRatio;
    float b = sp->wheelBase - a;
    float vx = car->t_vF, vy = car->t_vR;
    float absVx = fmaxf(fabsf(vx), 0.5f);
    float dir = (vx < 0.0f) ? -1.0f : 1.0f;
    float slipF = (atan2f(vy + a * car->yawRate, absVx) - dir * car->steerAngle)
                  * 57.2957795f;
    float slipR = car->slipRear * 57.2957795f;
    UIText(TextFormat("slipF %+5.1f\xC2\xB0", slipF), nx, gy + (int)(40 * s),
           (int)(14 * s), fabsf(slipF) > 8.0f ? ORANGE : LIGHTGRAY);
    UIText(TextFormat("slipR %+5.1f\xC2\xB0", slipR), nx, gy + (int)(58 * s),
           (int)(14 * s), fabsf(slipR) > 8.0f ? ORANGE : LIGHTGRAY);
    UIText(TextFormat("yawR  %+5.2f", car->yawRate), nx, gy + (int)(76 * s),
           (int)(14 * s), LIGHTGRAY);

    /* transferencia de carga (formula de car.c: -m*aLong*hcg/L) */
    float transfer = -sp->mass * car->accelLocal.x * sp->cgHeight / sp->wheelBase;
    float statF = sp->mass * 9.81f * (b / sp->wheelBase);
    float statR = sp->mass * 9.81f * (a / sp->wheelBase);
    float loadF = statF + transfer, loadR = statR - transfer;
    float fShare = (loadF + loadR) > 1.0f ? loadF / (loadF + loadR) : 0.5f;
    int bw = (int)(150 * s);
    int bby = gy + (int)(96 * s);
    DrawRectangle(nx, bby, bw, (int)(10 * s), (Color){ 60, 60, 70, 255 });
    DrawRectangle(nx, bby, (int)(bw * fShare), (int)(10 * s), SKYBLUE);
    DrawRectangleLines(nx, bby, bw, (int)(10 * s), RAYWHITE);
    UIText("F", nx - (int)(12 * s), bby - (int)(2 * s), (int)(12 * s), SKYBLUE);
    UIText("R", nx + bw + (int)(4 * s), bby - (int)(2 * s), (int)(12 * s), SKYBLUE);
    UIText(TextFormat("carga F%02.0f%% R%02.0f%%", fShare * 100.0f,
                      (1.0f - fShare) * 100.0f),
           nx, bby + (int)(14 * s), (int)(12 * s), LIGHTGRAY);

    /* inputs */
    int iby = gy + (int)(120 * s);
    int ibw = (int)(150 * s);
    struct { const char *lb; float v; Color c; } ins[] = {
        { "TH", car->throttleInput, GREEN },
        { "BR", car->brakeInput, RED },
        { "HB", car->ebrakeInput, ORANGE },
        { "NI", car->nitroActive ? 1.0f : car->nitroInput, SKYBLUE },
    };
    for (int i = 0; i < 4; i++) {
        int iy = iby + (int)(i * 15 * s);
        UIText(ins[i].lb, nx, iy, (int)(12 * s), LIGHTGRAY);
        DrawRectangle(nx + (int)(26 * s), iy, ibw, (int)(10 * s),
                      (Color){ 50, 50, 60, 255 });
        float v = ins[i].v;
        if (v < 0) v = 0;
        if (v > 1) v = 1;
        DrawRectangle(nx + (int)(26 * s), iy, (int)(ibw * v), (int)(10 * s),
                      ins[i].c);
    }

    /* derrape y estado */
    int dx = px + (int)(14 * s);
    UIText(TextFormat("Drift %s  t %+.1fs", car->drifting ? "ON" : "--",
                      car->driftTime),
           dx, py + H - (int)(38 * s), (int)(13 * s),
           car->drifting ? ORANGE : DARKGRAY);
    UIText(TextFormat("grip %.2f  %s", car->currentGrip,
                      car->offroad ? "FUERA" : "pista"),
           dx, py + H - (int)(22 * s), (int)(13 * s),
           car->offroad ? RED : DARKGRAY);

    if (devMode) {
        if (curSlot < 0) {
            UIText("Modelo: ninguno (cubo)", dx, py + (int)(64 * s),
                   (int)(12 * s), LIGHTGRAY);
        } else if (slots[curSlot].loaded) {
            UIText(TextFormat("M%d esc %.3f yOff %+.2f uvFlip %d FPS %d decor %d",
                                curSlot, slots[curSlot].scale,
                                slots[curSlot].yOffset,
                                ModelUvFlipActive() ? 1 : 0, GetFPS(),
                                DecorInstanceCount()),
                   dx, py + (int)(64 * s), (int)(12 * s), GREEN);
        } else {
            UIText(TextFormat("Modelo %d: %s FPS %d", curSlot, ModelStatus(),
                              GetFPS()),
                   dx, py + (int)(64 * s), (int)(12 * s), RED);
        }
    } else {
        UIText(TextFormat("FPS %d", GetFPS()), dx, py + (int)(64 * s),
               (int)(12 * s), GRAY);
    }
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
    ModelDrawCarLights(s, car->brakeInput > 0.5f, car->reversing, JaponIsNight());
    TuningDraw(s);
    rlPopMatrix();
}

/* J4: pilones y banda dorados en la meta del sprint armado. */
static void DrawSprintMeta3D(void) {
    Vector3 p;
    float yaw = 0.0f;
    if (!EventosSprintMeta(&p, &yaw)) return;
    if (strcmp(EventosArmada()->pista, TrackName(TrackCurrent())) != 0) return;
    float gy = TrackHeightAt(p.x, p.z);
    if (gy < -999.0f) return;
    float nx = -cosf(yaw), nz = sinf(yaw);
    float hw = 4.5f;
    float t = (float)GetTime();
    float h = 3.0f + 0.3f * sinf(t * 3.0f);
    for (int side = -1; side <= 1; side += 2) {
        Vector3 c = { p.x + nx * hw * (float)side, gy + h * 0.5f,
                      p.z + nz * hw * (float)side };
        DrawCylinder(c, 0.35f, 0.35f, h, 8, (Color){ 255, 200, 60, 140 });
        DrawCylinderWires(c, 0.35f, 0.35f, h, 8, Fade(WHITE, 0.5f));
    }
    DrawLine3D((Vector3){ p.x - nx * hw, gy + h, p.z - nz * hw },
               (Vector3){ p.x + nx * hw, gy + h, p.z + nz * hw },
               Fade(GOLD, 0.85f));
}

static void DrawScene3D(const Car *car, const ChaseCam *cc, int curSlot, const ModelSlot *slots) {
    BeginMode3D(cc->cam);
    PoisSetCamera((void *)&cc->cam);
    TrackDraw();
    DecorDraw(cc->cam.position);
    PoisDraw3D();
    DrawSprintMeta3D();
    DrawCarSlot(car, curSlot, slots);
    RivalCarDraw();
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
        GarageApplyPerf(curSlot, &sp);
        CarApplySpec(car, &sp);
    }
    car->position = TrackStartPos();
    car->yaw = TrackStartYaw();
    /* #16: el rival de la pista SOLO corre en modo DUELO (evento armado
       tipo "duelo"); en libre/tiempo/sprint no hay rival ni barras SP. */
    bool duel = (RaceModeResolve() == RACE_MODE_DUELO);
    RivalCarStart(duel ? RivalForTrack(TrackName(TrackCurrent())) : NULL);
    RivalCarReset();
    if (duel) {
        /* P6: precargar el retrato del rival fuera de la carrera */
        const RivalDef *rvP = RivalForTrack(TrackName(TrackCurrent()));
        if (rvP != NULL && rvP->retrato[0] != '\0') {
            RenderTexture ptDummy;
            LoadPortraitVrm(rvP->retrato, &ptDummy);
        }
        /* P6: el reto del rival en pantalla al arrancar el duelo */
        if (rvP != NULL)
            HudRivalBanner(rvP->nombre, rvP->reto);
    }
    /* C3: el ghost del record pasa a ser por coche (TrackSetGhostCar fija
       el id; 0 = legado). Se fija aqui, al iniciar cada carrera. */
    TrackSetGhostCar(curSlot + 1);
    /* M12: clima automatico de la ruta (seco/ligero/medio). */
    JaponSetRainAuto(true);
    s_spPlayer = 100.0f;
    s_spRival = 100.0f;
    LapReset();
    TutorialReset();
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
    RivalCarUpdate(&car->position, dt);
    {
        const RivalCarState *rcs = RivalCarGet();
        AudioSysSetRival(&rcs->pos, rcs->speed, RivalCarActive());
        if (RivalCarActive()) {
            float dx = car->position.x - rcs->pos.x;
            float dz = car->position.z - rcs->pos.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < 2.2f * 2.2f && d2 > 1e-4f) {
                float d = sqrtf(d2);
                float push = (2.2f - d) * 0.5f;
                float nx = dx / d, nz = dz / d;
                car->position.x += nx * push;
                car->position.z += nz * push;
                float vn = car->velocity.x * nx + car->velocity.z * nz;
                if (vn < 0.0f) {
                    car->velocity.x -= 1.2f * vn * nx;
                    car->velocity.z -= 1.2f * vn * nz;
                }
                static float s_crashCd = 0.0f;
                s_crashCd -= dt;
                if (s_crashCd <= 0.0f) {
                    AudioSysCrash(0.5f);
                    s_crashCd = 0.6f;
                }
            }
            float rdist = 0.0f;
            float ru = RaceProgressAny(car->position.x, car->position.z, &rdist);
            if (rdist <= 30.0f) {
                float du = ru - rcs->u;
                while (du > 0.5f) du -= 1.0f;
                while (du < -0.5f) du += 1.0f;
                float gapM = du * TrackLapLength();
                float mag = fabsf(gapM) / 50.0f;
                if (mag > 1.0f) mag = 1.0f;
                float rate = 9.0f * mag;
                float rPrev = s_spRival, pPrev = s_spPlayer;
                if (gapM > 0.0f)      s_spRival -= rate * dt;
                else if (gapM < 0.0f) s_spPlayer -= rate * dt;
                if (s_spRival < 0.0f) s_spRival = 0.0f;
                if (s_spPlayer < 0.0f) s_spPlayer = 0.0f;
                if (s_spRival > 100.0f) s_spRival = 100.0f;
                if (s_spPlayer > 100.0f) s_spPlayer = 100.0f;
                /* J3 (feedback TXR): al romperse una SP el duelo se anuncia
                   al momento, no solo al completar la vuelta. */
                if (rPrev > 0.01f && s_spRival <= 0.01f && s_spPlayer > 0.01f)
                    SpFlashMsg(true);
                else if (pPrev > 0.01f && s_spPlayer <= 0.01f && s_spRival > 0.01f)
                    SpFlashMsg(false);
            }
        }
        HudSetSp(s_spPlayer, s_spRival);
    }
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
            float imp = -vn;
            if (imp > 2.0f) {
                float s = imp / 18.0f;
                if (s > 1.0f) s = 1.0f;
                AudioSysCrash(s);
            }
            car->velocity.x -= 1.35f * vn * wallN.x;
            car->velocity.z -= 1.35f * vn * wallN.y;
            car->yawRate *= 0.80f;
        }
    }

    if (car->drifting) Economy_AddDrift(car->driftAmount * fabsf(car->t_vF) * dt);

    /* C6: marcas de derrape en pista y polvo fuera del asfalto. */
    {
        static float s_fxCd = 0.0f;
        s_fxCd -= dt;
        if (s_fxCd <= 0.0f) {
            s_fxCd = 0.05f;
            float spd = sqrtf(car->velocity.x * car->velocity.x
                            + car->velocity.z * car->velocity.z);
            if (car->drifting && car->driftAmount > 0.15f)
                TrackSkidMark(car->position.x, car->position.z,
                              car->driftAmount * 2.0f);
            if (spd > 6.0f && !TrackOnRoad(car->position.x, car->position.z))
                TrackDustPuff(car->position.x, car->position.z);
        }
    }

    float gndY = TrackHeightAt(car->position.x, car->position.z);
    if (gndY > -999.0f) car->position.y = gndY + 0.5f;
    ChaseCamUpdate(cc, car, dt);
    cc->cam.fovy = (float)OptionsGetFov();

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
    WrongWayUpdate(car, dt);
    TutorialUpdate(car, dt);
    {
        const PoiDef *poi = PoisDrawOverlay(car->position.x, car->position.z);
        if (poi && !strcmp(poi->tipo, "taller") && IsKeyPressed(KEY_ENTER)) {
            *state = GAME_STATE_GARAGE;
            return;
        }
        const CapituloDef *capDone = CapitulosCheckTriggers();
        if (capDone && capDone->intro[0] && FileExists(capDone->intro)) {
            DialogUiSetReturnState(GAME_STATE_GAMEPLAY);
            DialogUiLoad(capDone->intro);
            *state = GAME_STATE_DIALOG;
            return;
        }
    }
    if (IsGameplayExitPressed()) *state = GAME_STATE_PAUSE;
}

int main(void) {
    const int W = 960, H = 540;

    SetConfigFlags(FLAG_MSAA_4X_HINT);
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
    if (IsAudioDeviceReady()) {
        if (FileExists("assets/audio/menu_loop.wav"))
            s_musicMenu = LoadMusicStream("assets/audio/menu_loop.wav");
        if (FileExists("assets/audio/race_loop.wav"))
            s_musicRace = LoadMusicStream("assets/audio/race_loop.wav");
        if (s_musicMenu.frameCount > 0)
            TRACELOG(LOG_INFO, "AUDIO: musica de menu cargada (%.1f s)", (float)s_musicMenu.frameCount / s_musicMenu.sampleRate);
        if (s_musicRace.frameCount > 0)
            TRACELOG(LOG_INFO, "AUDIO: musica de carrera cargada (%.1f s)", (float)s_musicRace.frameCount / s_musicRace.sampleRate);
    }

    Car car; CarInit(&car);
    {
        CarSpec sp;
        const CarBuild *build = PartsBuildFor(0);
        if (build) {
            PartsCompose(&sp, build);
            GarageApplyPerf(0, &sp);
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
                /* Con 1TH_AUTOPLAY_SPRINT arma un sprint (valida el bucle
                   del evento: recordatorio en seleccion, HUD de objetivo en
                   carrera y panel de resultados con recompensa). */
                if (getenv("1TH_AUTOPLAY_SPRINT")) {
                    TrackSelect(0);
                    EventosArm("sprint_alpina1_mitad");
                } else if (getenv("1TH_AUTOPLAY_DUELO")) {
                    /* Verificacion #16: el evento armado tipo duelo es el
                       UNICO modo que trae rival y barras SP. */
                    TrackSelect(2);
                    EventosArm("duelo_rin_mundo");
                } else {
                    TrackSelect(3);
                }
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
            } else if (state == GAME_STATE_GAMEPLAY && autoT > 11.0f
                       && (getenv("1TH_AUTOPLAY_DIALOGO")
                           || getenv("1TH_AUTOPLAY_HISTORIA"))) {
                /* Verificacion del motor de dialogos y de los retratos
                   (carga escalonada, hablantes, opciones) sin input.
                   1TH_AUTOPLAY_DIALOGO: solo la escena mas completa (cap5,
                   4 retratos + 2 opciones). 1TH_AUTOPLAY_HISTORIA: recorre
                   la historia entera (intro + cap1..cap5) encadenando la
                   siguiente escena al volver de cada una. */
                static const char *histScenes[] = {
                    "assets/dialogos/intro.txt", "assets/dialogos/cap1.txt",
                    "assets/dialogos/cap2.txt",  "assets/dialogos/cap3.txt",
                    "assets/dialogos/cap4.txt",  "assets/dialogos/cap5.txt",
                };
                static int histIdx = -1;
                bool historia = getenv("1TH_AUTOPLAY_HISTORIA") != NULL;
                if (histIdx < 0) histIdx = 0;
                else if (historia) histIdx++;
                if (!historia) histIdx = 5;
                /* modo DIALOGO: una sola pasada de cap5 (sin el guard, al
                   terminar volveria a GAMEPLAY y recargaria en bucle) */
                static bool dlgOnce = false;
                if (!historia) {
                    if (dlgOnce) histIdx = (int)(sizeof(histScenes) / sizeof(histScenes[0]));
                    else dlgOnce = true;
                }
                if (histIdx < (int)(sizeof(histScenes) / sizeof(histScenes[0]))) {
                    double dlgT0 = GetTime();
                    DialogUiSetReturnState(GAME_STATE_GAMEPLAY);
                    DialogUiLoad(histScenes[histIdx]);
                    TraceLog(LOG_INFO, "AUTOPLAY: historia escena %s cargada en %.1f ms (t=%.1fs)",
                             histScenes[histIdx], (float)(GetTime() - dlgT0) * 1000.0f,
                             (float)GetTime());
                    state = GAME_STATE_DIALOG;
                }
            } else if (state == GAME_STATE_DIALOG
                       && (getenv("1TH_AUTOPLAY_DIALOGO")
                           || getenv("1TH_AUTOPLAY_HISTORIA"))) {
                /* DialogAdvance externo marca finished pero no saca del
                   estado (eso lo hace UpdateDialogState con confirm del
                   jugador): aqui detectamos finished y devolvemos GAMEPLAY
                   para que la rama anterior encadene la siguiente escena. */
                static float advT = 0.0f;
                DialogState *ds = DialogUiState();
                if (ds != NULL && ds->finished) {
                    advT = 0.0f;
                    state = GAME_STATE_GAMEPLAY;
                } else if (ds != NULL) {
                    advT += dt;
                    if (advT > 0.4f) {
                        advT = 0.0f;
                        DialogAdvance(ds);
                    }
                }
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
            case GAME_STATE_GARAGE:   UpdateGarageState(&state, slots, &curSlot, dt); break;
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
        if (state != prevState && state != GAME_STATE_QUIT) UITransitionReset();
        MusicUpdate(state, dt);
        if (s_introPending && state == GAME_STATE_GAMEPLAY) {
            s_introPending = false;
            s_introDone = true;
            DialogUiSetReturnState(GAME_STATE_GAMEPLAY);
            DialogUiLoad("assets/dialogos/intro.txt");
            state = GAME_STATE_DIALOG;
        }

        /* U13: activar el escalado de UI. Solo encoge en ventanas mas
            pequenas que la base 960x540 (decision registrada): a partir
            de la base el tamano es el que el admin ya conocia. */
        {
            float uiS = (float)GetScreenWidth() / 960.0f;
            float uiSy = (float)GetScreenHeight() / 540.0f;
            if (uiSy < uiS) uiS = uiSy;
            if (uiS > 1.0f) uiS = 1.0f;
            if (uiS < 0.55f) uiS = 0.55f;
            UI_SetScale(uiS);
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
        } else if (state == GAME_STATE_GARAGE) {
            ClearBackground((Color){ 18, 18, 24, 255 });
            DrawGarageScene(slots, curSlot);
            DrawGarageOverlay(curSlot, slots);
        } else {
            ClearBackground(SKYBLUE);
            DrawScene3D(&car, &cc, curSlot, slots);
            /* U11: brillo sin postproceso (overlay multiplicativo barato) */
            {
                int br = OptionsGetBrillo();
                if (br > 0)
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                                  (Color){ 255, 255, 255,
                                           (unsigned char)(br * 13) });
                else if (br < 0)
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                                  (Color){ 0, 0, 0,
                                           (unsigned char)(-br * 18) });
            }
            DrawTrackStrip();
            DrawCarHUD(&car);
            DrawLapHud(&(LapHudInfo){
                .cur = s_lap.cur, .last = s_lap.last, .best = s_lap.best,
                .laps = s_lap.laps,
                .cp = { s_lap.cp[0] != 0, s_lap.cp[1] != 0, s_lap.cp[2] != 0 },
            });
            DrawMoneyHud(SaveGetMoney());
            /* Pulido del bucle: objetivo del evento armado siempre visible */
            DrawEventGoalHud(&car.position);
            /* U7/Q6: mientras el panel de resultados esta en pantalla no se
               dibuja el HUD del duelista ni el minimapa (se solapaban con el
               panel, que ya muestra SU VUELTA y el veredicto). */
            if (s_results.clock <= 0.0f) {
                DrawMinimap(&car.position, car.yaw);
                DrawRivalHud(&car.position);
                DrawDuelSpHud();
                if (s_spMsgT > 0.0f) {
                    DrawSpFlashHud(s_spMsgWon, s_spMsgT);
                    s_spMsgT -= dt;
                }
            }
            EventosToastDraw();
            DrawRivalBanner(dt);
            DrawWrongWayHud();
            TutorialDraw();
            if (s_results.clock > 0.0f) {
                s_results.clock -= dt;
                DrawResultsHud(&s_results);
            }
            if (showHud) DrawTelemetry(&car, curSlot, slots, devMode);
            if (state == GAME_STATE_PAUSE) {
                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
                DrawPauseState();
            }
        }

        UITransitionDraw();

        /* Verificacion headless: 1TH_SHOT="segundos:ruta.png" captura la
           pantalla cuando el reloj de autoplay llega a ese tiempo. */
        {
            static char s_shotPath[256];
            static float s_shotAt = -1.0f;
            if (s_shotAt < 0.0f) {
                const char *sh = getenv("1TH_SHOT");
                if (sh) {
                    s_shotAt = (float)atof(sh);
                    const char *colon = strchr(sh, ':');
                    if (colon && colon[1]) snprintf(s_shotPath, sizeof(s_shotPath), "%s", colon + 1);
                    else s_shotAt = 1e9f;
                } else {
                    s_shotAt = 1e9f;
                }
            }
            if ((float)GetTime() >= s_shotAt && s_shotPath[0]) {
                TakeScreenshot(s_shotPath);
                Image shotImg = LoadImage(s_shotPath);
                ImageFlipVertical(&shotImg);
                ExportImage(shotImg, s_shotPath);
                UnloadImage(shotImg);
                s_shotPath[0] = '\0';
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

    MusicUnload();
    RivalCarUnload();
    ModelUnloadAll(slots);
    TrackUnload();
    JaponDebugUnload();
    DecorUnload();
    AudioSysShutdown();
    SavePersist();
    CloseWindow();
    return 0;
}
