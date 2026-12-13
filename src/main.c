#include "raylib.h"
#include "rlgl.h"
#include "common.h"
#include "input.h"
#include "menu.h"
#include "qrsetup.h"
#include "dialog_ui.h"
#include "portrait.h"
#include "options.h"
#include "select.h"
#include "hud.h"
#include "ui_core.h"
#include "car.h"
#include "arranque.h"
#include <string.h>
#include "parts.h"
#include "camera.h"
#include "model.h"
#include "track.h"
#include "route.h"
#include "ghost_fx.h"
#include "drift_fx.h"
#include "car_damage.h"
#include "campeonato.h"
#include "cine.h"
#include "world.h"
#include "japon.h"
#include "japon_debug.h"
#include "audio_sys.h"
#include "sfx_game.h"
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
#include "duelo.h"
#include "liga.h"
#include "pois.h"
#include "vbuttons.h"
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
/* Hito 2: aviso del preset de camara activo (feedback inmediato, contrato UI) */
static float s_camMsgT = 0.0f;
static bool s_spMsgWon = false;

static void SpFlashMsg(bool won)
{
    s_spMsgT = 3.5f;
    s_spMsgWon = won;
}
/* T2 2026-12-13: catalogo renovado — OpenGameArt y procedimentales BORRADOS
   (queja del admin); reemplazos de foros japoneses (OpenTracks/DOVA-SYNDROME,
   mismo origen que las aprobadas) adaptados a loop 90-120 s con
   tools/adaptar_musica.py. Se conservan las aprobadas: J-Rock Battle,
   Fun-Trick, Cosmic-ACC, Funki-House (menus/historia), Neon (novel visual),
   Late-Night. 0..15 = ficheros, 16 = ROTACION (avanza una pieza por
   contexto). Fuentes y licencias: assets/audio/LICENSES.md y
   tools/gen_creditos.py */
#define MUSIC_PIECES 17
static const char *kMusicPieceFiles[MUSIC_PIECES - 1] = {
    "assets/audio/race_tsuisekisha.ogg",
    "assets/audio/race_jodou_katharsis.ogg",
    "assets/audio/race_ride_out.ogg",
    "assets/audio/race_noesis.ogg",
    "assets/audio/race_summer_triangle.ogg",
    "assets/audio/race_tezcaster.ogg",
    "assets/audio/race_oikoshire.ogg",
    "assets/audio/race_jrock_battle.ogg",
    "assets/audio/race_pop_funnyfield.ogg",
    "assets/audio/race_funk_trickstyle.ogg",
    "assets/audio/race_cosmic_accel.ogg",
    "assets/audio/race_kabuki_dancing.ogg",
    "assets/audio/race_otokomatsuri.ogg",
    "assets/audio/race_funky_house.ogg",
    "assets/audio/menu_nightneon.ogg",
    "assets/audio/menu_latenight.ogg",
};
#define MUSIC_RACE_ROT_N 14   /* 0..13 ciclan en carrera (14-15 son de menu) */
static Music s_musicBach[MUSIC_PIECES - 1];
static int s_musicWhich = 0;   /* 0 = nada, 1 = menu, 2 = carrera */
static int s_musicPiece = -1;  /* pieza activa en el contexto actual */
static int s_musicRotMenu = 0;
static int s_musicRotRace = 0;
static float s_musicVol = 0.0f;
static float s_npMsgT = 0.0f;  /* T2: aviso "suena X" al cambiar de pieza */

static Music *MusicActive(void)
{
    if (s_musicPiece >= 0 && s_musicPiece < MUSIC_PIECES - 1)
        return &s_musicBach[s_musicPiece];
    return NULL;
}

static void MusicPickPiece(int which, bool forceRotate)
{
    int sel = (which == 1) ? OptionsGetMusicMenu() : OptionsGetMusicRace();
    if (forceRotate) sel = MUSIC_PIECES - 1;   /* T2: rotar, no saltar a ORIGINAL */
    if (sel == MUSIC_PIECES - 1) {
        if (which == 1) {
            s_musicPiece = s_musicRotMenu;
            s_musicRotMenu = (s_musicRotMenu + 1) % (MUSIC_PIECES - 1);
        } else {
            /* En carrera la rotacion cicla solo las piezas de CARRERA
               0..13: la 14 (NEON) y la 15 (LATE-NIGHT) son de menu. */
            if (s_musicRotRace < 0 || s_musicRotRace >= MUSIC_RACE_ROT_N)
                s_musicRotRace = 0;
            s_musicPiece = s_musicRotRace;
            s_musicRotRace = (s_musicRotRace + 1) % MUSIC_RACE_ROT_N;
        }
    } else {
        s_musicPiece = sel % (MUSIC_PIECES - 1);
    }
    s_npMsgT = 3.0f;   /* T2 (queja): mostrar que pieza suena */
    TRACELOG(LOG_INFO, "AUDIO: pieza musical %d (contexto %d, seleccion %d)",
             s_musicPiece, which, sel);
}

static bool s_musicSkip = false;

static void MusicUpdate(GameState state, float dt)
{
    if (!IsAudioDeviceReady()) return;
    /* Peticion del admin: boton para pasar la cancion (M, en cualquier
       estado con musica; rota la pieza aunque haya una fija en OPCIONES). */
    if (IsKeyPressed(KEY_M)) s_musicSkip = true;
    int want = 0;
    if (state == GAME_STATE_GAMEPLAY || state == GAME_STATE_PAUSE
        || state == GAME_STATE_DIALOG)
        want = 2;
    else if (state != GAME_STATE_QUIT)
        want = 1;
    float target = OptionsGetMusicVolume();
    s_musicVol += (target - s_musicVol) * (1.0f - expf(-6.0f * dt));
    if (want != s_musicWhich) {
        Music *cur = MusicActive();
        if (cur && IsMusicStreamPlaying(*cur)) StopMusicStream(*cur);
        s_musicWhich = want;
        MusicPickPiece(want, false);
        Music *nxt = MusicActive();
        /* La pieza pudo no cargarse (exe sin assets en CWD): frameCount 0
           significa stream vacio y Play/Seek sobre el crash. */
        if (nxt && nxt->frameCount > 0) {
            PlayMusicStream(*nxt);
            SeekMusicStream(*nxt, 0.0f);
        }
    }
    if (s_musicSkip) {
        s_musicSkip = false;
        if (s_musicWhich != 0) {
            Music *old = MusicActive();
            if (old && IsMusicStreamPlaying(*old)) StopMusicStream(*old);
            MusicPickPiece(s_musicWhich, true);
            Music *nxt = MusicActive();
            if (nxt && nxt->frameCount > 0) {
                PlayMusicStream(*nxt);
                SeekMusicStream(*nxt, 0.0f);
            }
        }
    }
    Music *cur = MusicActive();
    if (cur) { SetMusicVolume(*cur, s_musicVol); UpdateMusicStream(*cur); }
}

static void MusicUnload(void)
{
    for (int i = 0; i < MUSIC_PIECES - 1; i++) {
        if (IsMusicStreamPlaying(s_musicBach[i])) StopMusicStream(s_musicBach[i]);
        if (s_musicBach[i].frameCount > 0) UnloadMusicStream(s_musicBach[i]);
        s_musicBach[i].frameCount = 0;
    }
    s_musicWhich = 0;
    s_musicPiece = -1;
}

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

/* Progreso por tipo de pista: TrackProgressAt no cubre el Mundo
   (RouteProgressAt sin ruta cargada); ahi manda WorldProgressAt. */
static float RaceProgressAny(float x, float z, float *dist)
{
    if (!TrackIsJaponTrack() && !TrackIsModelTrack())
        return WorldProgressAt(x, z, dist);
    return TrackProgressAt(x, z, dist);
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
            /* Hito 10: cinematica de LLEGADA al ganar el sprint (3 s,
               skip con ESC/ENTER/ESPACIO). */
            if (s_results.evWon && !CineActive())
                CinePlay("llegada", car->position, car->yaw);
            if (!s_introDone) s_introPending = true;
            return;
        }
  }
    /* H6: checkpoint de velocidad armado - gate en vivo por progreso. */
    const EventoDef *vel = EventosArmada();
    if (vel != NULL && !strcmp(vel->tipo, "velocidad") && vel->meta > 0.0f
        && strcmp(vel->pista, TrackName(TrackCurrent())) == 0) {
        float distV = 0.0f;
        float uV = RaceProgressAny(car->position.x, car->position.z, &distV);
        if (distV <= 30.0f && uV >= vel->meta
            && car->absVel * 3.6f >= vel->objetivo) {
            const EventoDef *evV = EventosNotifySpeed(
                TrackName(TrackCurrent()), uV, car->absVel * 3.6f);
            if (evV != NULL) {
                s_results.evWon = true;
                s_results.evReward = evV->recompensa;
                if (s_results.clock <= 0.0f) s_results.clock = 4.0f;
            }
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
                    if (QrStoryRun()) CapitulosNotifyLap();
                    EventosNotifyLap(TrackName(TrackCurrent()), s_lap.last,
                                     Economy_LapBase() >= 0);
                    /* J2: en duelo el puesto sale del veredicto real */
                    const RivalCarState *rcs0 = RivalCarGet();
                    int pos = DuelRank(RivalCarActive(), rcs0->laps,
                                       rcs0->lastLap, s_lap.last,
                                       s_spRival, s_spPlayer);
                    /* J2 (gancho de BRAVO, japon.h): con rivales de ruta el
                       puesto real lo da el progreso sobre la ruta. */
                    if (!RivalCarActive() && JaponRaceTotal() > 1)
                        pos = JaponRaceRank(car->position.x, car->position.z);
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
                    /* H6: evento drift - puntos de derrape de la vuelta. */
                    EventosNotifyDrift(TrackName(TrackCurrent()),
                                       s_results.driftPoints);
                    s_results.clock = 5.0f;
                    AudioSysResultsJingle();
                    /* J1: sin rival activo (contrarreloj) no hay veredicto
                       de duelo ni victoria de liga: solo el reloj. */
                    const RivalDef *rv = RivalCarActive()
                                       ? RivalForTrack(TrackName(TrackCurrent()))
                                       : NULL;
                    if (rv != NULL) {
                        const RivalCarState *rcs = RivalCarGet();
                        bool beatRival = DuelBeatRival(rcs->laps, rcs->lastLap,
                                                       s_lap.last, s_spRival,
                                                       s_spPlayer);
                        snprintf(s_results.rivalName, sizeof(s_results.rivalName),
                                 "%s", rv->nombre);
                        snprintf(s_results.rivalFrase, sizeof(s_results.rivalFrase),
                                 "%s", beatRival ? rv->derrota : rv->victoria);
                        snprintf(s_results.rivalRetrato, sizeof(s_results.rivalRetrato),
                                 "%s", rv->retrato);
                        s_results.beatRival = beatRival;
                        EventosNotifyDuel(TrackName(TrackCurrent()), beatRival);
                        if (QrStoryRun())
                            LigaNotifyWin(TrackName(TrackCurrent()), beatRival);
                        /* Hito 9: el duelo real puntua en el campeonato
                           (fechas = pistas con rival; premio final una vez). */
                        ChampNotifyDuel(TrackName(TrackCurrent()), pos);
                        ChampMaybePrize();
                        /* J6: bolsa del campeon de la liga (una sola vez) */
                        if (QrStoryRun() && LigaCount() > 0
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
    int sw = GetScreenWidth();
    int W = (int)(340 * s), H = (int)(200 * s);
    /* peticion del admin: fuera de abajo-izquierda (el mapa vive alli);
       arriba-derecha, sitio que dejo libre el minimapa */
    int px = sw - W - (int)(12 * s);
    int py = (int)(12 * s);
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
    /* A3b: las ruedas siguen el terreno con la deflexion real del muelle
     * (sus_deflF/R, signo invertido: muelle comprimido = rueda arriba
     * respecto al cuerpo); el cuerpo ya se mueve con heave/pitch/roll. */
    ModelDrawWheels((ModelSlot *)s, (Vector3){ s->ox, s->oy, s->oz }, car->steerAngle, car->wheelSpin,
                    -car->sus_deflF, -car->sus_deflR);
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
               Fade(UI_ACCENT, 0.85f));
}

/* Tanda 0.1 (peticion admin): pausa = TODO el juego congelado. El cielo de
   carrera (mismo criterio F2 del bucle) se centraliza para reusarlo en el
   snapshot de pausa. */
static Color RaceSkyColor(void) {
    Color skyC = SKYBLUE;
    if (TrackIsModelTrack()) {
        JaponSkyPalette(JaponGetTimeOfDay(), &skyC, NULL, NULL);
        float rainL = JaponRainLevel();
        if (rainL > 0.01f) {
            skyC.r = (unsigned char)(skyC.r * (1.0f - 0.45f * rainL) + 96.0f * rainL);
            skyC.g = (unsigned char)(skyC.g * (1.0f - 0.45f * rainL) + 102.0f * rainL);
            skyC.b = (unsigned char)(skyC.b * (1.0f - 0.30f * rainL) + 112.0f * rainL);
        }
    }
    return skyC;
}

static void DrawNightOverlay(void) {
    if (!TrackIsModelTrack()) return;
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    if (nightF > 0.02f)
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                      (Color){ 10, 14, 34,
                               (unsigned char)(120.0f * nightF) });
}

static void DrawScene3D(const Car *car, const ChaseCam *cc, int curSlot, const ModelSlot *slots) {
    BeginMode3D(cc->cam);
    PoisSetCamera((void *)&cc->cam);
    /* Hito 4: la silueta del ghost usa el coche correcto (slot) y el
     * alpha por proximidad se calibra con la posicion del jugador. */
    if (curSlot >= 0 && slots[curSlot].loaded) GhostFxSetSlot(&slots[curSlot]);
    GhostFxSetPlayer(car->position);
    TrackDraw();
    /* Hito 7 (d): marcas de derrape propias (en japon pinta BRAVO). */
    if (!TrackIsJaponTrack()) DriftMarkDraw();
    DecorDraw(cc->cam.position);
    PoisDraw3D();
    DrawSprintMeta3D();
    DrawCarSlot(car, curSlot, slots);
    /* Hito 6 (rec. 2 INVEST-ATMOSFERA): flares aditivos de los faros del
       jugador (billboards; RLSW no rasteriza quads con textura). */
    {
        float nF = 0.0f;
        JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nF);
        CarFlaresDraw(car, nF, cc->cam);
    }
    RivalCarDraw();
    /* Hito 7 (d): humo de drift (billboards, presupuesto Celeron). */
    DriftFxDraw(cc->cam);
    EndMode3D();
}

/* Snapshot del encuadre al entrar en pausa: en pausa NO se renderiza la
 * escena viva (la lluvia vive en la ruta de dibujo de japon.c y seguia
 * animandose; ademas la pausa deja de costar 3D en el Celeron). El mundo
 * queda pixel a pixel congelado hasta reanudar. */
static RenderTexture2D s_pauseSnap = { 0 };
static bool s_pauseSnapValid = false;

static void PauseSnapshotCapture(const Car *car, const ChaseCam *cc,
                                 int curSlot, const ModelSlot *slots) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    if (s_pauseSnap.texture.id != 0
        && (s_pauseSnap.texture.width != sw || s_pauseSnap.texture.height != sh)) {
        UnloadRenderTexture(s_pauseSnap);
        s_pauseSnap.id = 0;
        s_pauseSnap.texture.id = 0;
    }
    if (s_pauseSnap.texture.id == 0)
        s_pauseSnap = LoadRenderTexture(sw, sh);
    BeginTextureMode(s_pauseSnap);
    ClearBackground(RaceSkyColor());
    DrawScene3D(car, cc, curSlot, slots);
    DrawNightOverlay();
    EndTextureMode();
    s_pauseSnapValid = true;
}

static void ResetRace(Car *car, ChaseCam *cc, ModelSlot *slots, int curSlot) {
    const char *carKey = ModelPathOf(curSlot);
    s_recordCar = carKey ? carKey : "?";
    CarInit(car);
    const CarBuild *build = PartsBuildFor(curSlot);
    if (build) {
        CarSpec sp;
        PartsCompose(&sp, build);
        GarageApplyPerf(curSlot, &sp);
        /* Hito 8 (b): el desgaste castiga agarre y frenada (medible). */
        const char *wk = ModelPathOf(curSlot);
        if (wk) {
            int wear = SaveGetCarWear(wk);
            sp.tireD *= 1.0f - 0.0015f * (float)wear;
            sp.brakeForce *= 1.0f - 0.0008f * (float)wear;
        }
        CarApplySpec(car, &sp);
    }
    /* Hito 8 (a): bind de danos SOLO del coche en pista (suelta el
       anterior): memoria acotada a 1 coche en vez de 18. */
    if (curSlot >= 0 && slots[curSlot].loaded)
        CarDamageBind(&slots[curSlot]);
    car->position = TrackStartPos();
    car->yaw = TrackStartYaw();
    /* E2E: SHAKOTAN_HORA=<horas> fija la hora del mundo japon (0-24) para
       verificar de noche en juego (pool de faros, flares, overlay).
       Inerte sin la variable. */
    {
        const char *horaEnv = getenv("SHAKOTAN_HORA");
        if (horaEnv && horaEnv[0])
            JaponSetTimeOfDay((float)atof(horaEnv));
    }
    /* Hito 10 (E2E): SHAKOTAN_CINE=<id> reproduce esa cinematica al arrancar
       la primera carrera (sonda CINE_PROBE por keyframe).
       T5 (2026-12-13): en el camino jugador, CADA carrera abre con una
       cinematica de salida ALEATORIA (CineSalidaPick, assets/data/
       cine_salida_*.txt); el coche queda clavado en su parrilla (la camara
       orbita, la fisica no arranca hasta terminar la cinematica). */
    static int s_cinePlayed = 0;
    const char *cineEnv = getenv("SHAKOTAN_CINE");
    if (!s_cinePlayed) {
        s_cinePlayed = 1;
        if (cineEnv && cineEnv[0]) {
            /* camino E2E de la sonda: SHAKOTAN_CINE=<id> */
            CinePlay(cineEnv, car->position, car->yaw);
        } else if (getenv("SHAKOTAN_AUTOPLAY") == NULL) {
            CinePlay(CineSalidaPick(), car->position, car->yaw);
        }
    } else if (cineEnv == NULL && getenv("SHAKOTAN_AUTOPLAY") == NULL
               && !CineActive()) {
        /* T5: carrera 2 en adelante (o reinicio R): otra salida, al azar. */
        CinePlay(CineSalidaPick(), car->position, car->yaw);
    }
    /* F3 (E2E): SHAKOTAN_AUTOPLAY_SPAWN_U=<u> nace sobre la ruta en ese
       progreso (0..1) mirando en sentido de carrera: valida el cierre
       de un objetivo (meta en u dado) sin una vuelta completa. Inerte
       sin la variable. */
    {
        const char *su = getenv("SHAKOTAN_AUTOPLAY_SPAWN_U");
        if (su != NULL && su[0] != '\0') {
            float uSpawn = (float)atof(su);
            Vector3 rp = { 0.0f, 0.0f, 0.0f };
            Vector3 rn = { 0.0f, 0.0f, 0.0f };
            if (uSpawn > 0.001f && uSpawn < 0.999f
                && TrackIsWorldTrack() && WorldRouteCount() > 8) {
                int n = WorldRouteCount();
                int si = (int)(uSpawn * (float)n);
                rp = WorldRoutePoint(si);
                rn = WorldRoutePoint((si + 4) % n);
            } else if (uSpawn > 0.001f && uSpawn < 0.999f
                       && TrackIsJaponTrack() && JaponRouteCount() > 8) {
                int n = JaponRouteCount();
                int si = (int)(uSpawn * (float)n);
                if (si > n - 5) si = n - 5;
                rp = JaponRoutePoint(si);
                rn = JaponRoutePoint(si + 4);
            }
            if (rn.x != 0.0f || rn.z != 0.0f) {
                car->position.x = rp.x;
                car->position.z = rp.z;
                car->position.y = TrackHeightAt(rp.x, rp.z) + 0.5f;
                /* forward = (-sin(yaw), -cos(yaw)) => yaw = atan2(-dx,-dz) */
                car->yaw = atan2f(-(rn.x - rp.x), -(rn.z - rp.z));
            }
        }
    }
    /* J1: modo contrarreloj (opcion "modo" = 1, toggle en seleccion de
       pista) corre sin rival: solo el cronometro y el record. */
    bool crono = SaveGetOptionInt("modo", 0) == 1;
    /* A2 (#16): un solo modo por carrera. El sprint armado en esta pista
       es el modo y excluye el duelo SP (sin evento armado = carrera libre:
       duelo o contrarreloj segun el modo guardado). */
    /* A8: ganchos de BRAVO conectados. Ghost por coche elegido (id>0 =
       record separado por coche, ver track.h) y ciclo de clima automatico. */
    TrackSetGhostCar(curSlot + 1);
    /* F2: hora/clima del setup de carrera rapida (antes solo
       JaponSetRainAuto(true) fijo; ahora respeta hora_sel/clima_sel). */
    SelectApplyRaceAmbience();
    /* A5: el drift solo paga dinero en el evento de modo drift armado. */
    Economy_SetDriftPaysMoney(EventosDriftActivo(TrackName(TrackCurrent())));
    bool sprint = EventosSprintActivo(TrackName(TrackCurrent()));
    /* Tanda 0.3: coche del rival elegible en el setup (rival_coche_sel):
       0 = POR PISTA, 1 = ALEATORIO (sorteo por carrera), >=2 = catalogo. */
    const RivalDef *rvBase = (crono || sprint) ? NULL
                                               : RivalForTrack(TrackName(TrackCurrent()));
    RivalDef rvElegido;
    int rivalSel = SaveGetOptionInt("rival_coche_sel", 0);
    if (rvBase != NULL && rivalSel > 0) {
        const char *cocheSel = NULL;
        if (rivalSel == 1)
            cocheSel = ModelPathOf(GetRandomValue(0, MODEL_COUNT - 1));
        else
            cocheSel = ModelPathOf(rivalSel - 2);
        if (cocheSel != NULL) {
            rvElegido = *rvBase;
            snprintf(rvElegido.coche, sizeof(rvElegido.coche), "%s", cocheSel);
            rvBase = &rvElegido;
        }
    }
    RivalCarStart(rvBase);
    if (getenv("SHAKOTAN_AUTOPLAY") != NULL) {
        printf("RIVAL_PROBE sel=%d coche=%s\n", rivalSel,
               rvBase ? rvBase->coche : "(sin rival)");
        fflush(stdout);
    }
    RivalCarReset();
    /* Hito 3: cada carrera arranca con la cuenta atras del semaforo */
    ArranqueReset();
    if (!crono && !sprint) {
        /* P6: precargar el retrato del rival fuera de la carrera */
        const RivalDef *rvP = RivalForTrack(TrackName(TrackCurrent()));
        if (rvP != NULL && rvP->retrato[0] != '\0') {
            RenderTexture ptDummy;
            LoadPortraitVrm(rvP->retrato, &ptDummy);
        }
    }
    s_spPlayer = 100.0f;
    s_spRival = 100.0f;
    LapReset();
    TutorialReset();
    ChaseCamSnap(cc, car);
}

static void UpdateGameplayState(Car *car, ChaseCam *cc, ModelSlot *slots, int *curSlot,
                                bool *showHud, GameState *state, float dt) {
    float sX = 0.0f, sZ = 0.0f;
    /* H1-3 (queja 2026-12-13): terreno por cercania a la capa del coche
     * (ver track.h TrackHeightNear); evita el salto de capa bajo
     * pórticos/puentes y en dobles capas solapadas de la malla. */
    TrackSlopeNear(car->position.x, car->position.z, car->position.y, &sX, &sZ);
    Vector3 cf = CarForward(car);
    Vector3 cr = CarRight(car);
    float hAxle = car->wheelBase * 0.5f;
    float hTrack = 0.9f;
    float hF = TrackHeightNear(car->position.x + cf.x * hAxle,
                               car->position.z + cf.z * hAxle, car->position.y);
    float hR = TrackHeightNear(car->position.x - cf.x * hAxle,
                               car->position.z - cf.z * hAxle, car->position.y);
    float hRt = TrackHeightNear(car->position.x + cr.x * hTrack,
                                car->position.z + cr.z * hTrack, car->position.y);
    float hLt = TrackHeightNear(car->position.x - cr.x * hTrack,
                                car->position.z - cr.z * hTrack, car->position.y);
    float gY = TrackHeightNear(car->position.x, car->position.z, car->position.y);
    if (gY < -999.0f) gY = car->position.y - 0.5f;
    /* H1-3 (queja 2026-12-13): temblor en subidas/bajadas. La malla tiene
     * grietas de 10-13 cm entre tiras (T-junctions de la conversion TORCS):
     * el pitch/roll del terreno saltaba 2-4 deg de golpe en cada cruce y
     * el cuerpo vibraba. EMA de ~100 ms sobre la entrada VISUAL (la fisica
     * sigue usando el provider sin filtrar); los cambios de pendiente
     * reales son lentos, el lag es inofensivo. Snap si hay teleport. */
    {
        static float tpS = 0.0f, trS = 0.0f, sfS = 0.0f, srS = 0.0f;
        static bool smInit = false;
        float bl = 1.0f - expf(-dt / 0.10f);
        float tpRaw = atan2f(hF - hR, car->wheelBase);
        float trRaw = atan2f(hRt - hLt, 2.0f * hTrack);
        if (!smInit || fabsf(tpRaw - tpS) > 0.35f) tpS = tpRaw;
        else tpS += (tpRaw - tpS) * bl;
        if (!smInit || fabsf(trRaw - trS) > 0.35f) trS = trRaw;
        else trS += (trRaw - trS) * bl;
        if (!smInit || fabsf(sX - sfS) > 0.60f) sfS = sX;
        else sfS += (sX - sfS) * bl;
        if (!smInit || fabsf(sZ - srS) > 0.60f) srS = sZ;
        else srS += (sZ - srS) * bl;
        smInit = true;
        sX = sfS;
        sZ = srS;
        CarSetTerrain(car, gY, sX * cf.x + sZ * cf.z, sX * cr.x + sZ * cr.z,
                      tpS, trS,
                      TrackOnRoad(car->position.x, car->position.z));
    }

    /* Driver virtual E2E (SHAKOTAN_AUTOPLAY_DRIVE): sigue la ruta de la pista en
       sentido de CARRERA (u creciente, verificado con JaponProgressAt: los
       objetivos sprint/velocidad exigen u >= meta). Japon: ruta +idx (el
       yaw de RespawnNearest apunta EN CONTRA del sentido de carrera, no se
       usa para orientar); Mundo: ruta +idx (sentido de WorldProgressAt).
       Inyecta acciones virtuales (input.h). Sin ruta no actua. */
    {
        static bool s_driveInit = false;
        static bool s_driveOn = false;
        static bool s_driveDrift = false;
        static int s_driveDiag = 0;
        if (!s_driveInit) {
            s_driveInit = true;
            s_driveOn = getenv("SHAKOTAN_AUTOPLAY_DRIVE") != NULL;
            s_driveDrift = getenv("SHAKOTAN_AUTOPLAY_DRIFT") != NULL;
            if (s_driveOn) {
                printf("AUTOPLAY_DRIVE: conductor virtual activo%s\n",
                       s_driveDrift ? " (modo drift)" : "");
                fflush(stdout);
            }
        }
        if (s_driveOn) {
            bool japon = TrackIsJaponTrack();
            bool world = TrackIsWorldTrack();
            Vector3 tgt = { 0.0f, 0.0f, 0.0f };
            Vector3 tgtN = { 0.0f, 0.0f, 0.0f };
            float dYawCurve = 0.0f;
            float uEst = 0.0f;
            bool ok = false;
            static float s_lookCurve = 0.0f;
            static bool s_closing = false;
            static int s_rIdx = -1;
            static float s_lastX = 0.0f, s_lastZ = 0.0f;
            if (japon) {
                int n = JaponRouteCount();
                if (n > 4) {
                    float jx = s_lastX - car->position.x;
                    float jz = s_lastZ - car->position.z;
                    if (s_rIdx >= 0 && jx * jx + jz * jz > 50.0f * 50.0f)
                        s_rIdx = -1;
                    s_lastX = car->position.x;
                    s_lastZ = car->position.z;
                    if (s_rIdx < 0) {
                        float bestD2 = 1e30f;
                        for (int i = 0; i < n; i++) {
                            Vector3 rp = JaponRoutePoint(i);
                            float dx = rp.x - car->position.x;
                            float dz = rp.z - car->position.z;
                            float d2 = dx * dx + dz * dz;
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                s_rIdx = i;
                            }
                        }
                    } else {
                        int lo = s_rIdx - 90;
                        int hi = s_rIdx + 90;
                        float bestD2 = 1e30f;
                        int bestI = s_rIdx;
                        for (int k = lo; k <= hi; k++) {
                            int i = k;
                            if (i < 0) i += n;
                            if (i >= n) i -= n;
                            Vector3 rp = JaponRoutePoint(i);
                            float dx = rp.x - car->position.x;
                            float dz = rp.z - car->position.z;
                            float d2 = dx * dx + dz * dz;
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                bestI = k;
                            }
                        }
                        s_rIdx = bestI;
                    }
                    if (s_rIdx >= 0) {
                        /* ruta remuestreada a <= 2 m/pt: lookahead 60-150 m
                           (corto = twitchy a alta velocidad: slide/spin) */
                        int look = 30 + (int)(car->absVel * 1.5f);
                        if (look > 75) look = 75;
                        /* horquilla ~180: el lookahead apunta al otro lado
                           y el angulo global vale ~PI aunque el morro vaya
                           bien: acortar con la curvatura del frame previo */
                        if (fabsf(s_lookCurve) > 2.2f) look = 10;
                        else if (fabsf(s_lookCurve) > 1.2f) look = 18;
                        int ti = s_rIdx + look;
                        if (ti >= n) ti = n - 1;
                        tgt = JaponRoutePoint(ti);
                        int in8 = s_rIdx + 8;
                        if (in8 >= n) in8 = n - 1;
                        tgtN = JaponRoutePoint(in8);
                        int ia = s_rIdx + 2;
                        if (ia >= n) ia = n - 1;
                        int ib = s_rIdx + look + 2;
                        if (ib >= n) ib = n - 1;
                        Vector3 pa = JaponRoutePoint(ia);
                        Vector3 pb = JaponRoutePoint(ib);
                        Vector3 pc = JaponRoutePoint(s_rIdx);
                        float y1 = atan2f(pa.x - pc.x, pa.z - pc.z);
                        float y2 = atan2f(pb.x - tgt.x, pb.z - tgt.z);
                        dYawCurve = atan2f(sinf(y2 - y1), cosf(y2 - y1));
                        uEst = (float)s_rIdx / (float)n;
                        ok = true;
                    }
                }
            } else if (world) {
                int n = WorldRouteCount();
                if (n > 4) {
                    float jx = s_lastX - car->position.x;
                    float jz = s_lastZ - car->position.z;
                    if (s_rIdx >= 0 && jx * jx + jz * jz > 50.0f * 50.0f) {
                        s_rIdx = -1;
                        s_closing = false;
                    }
                    s_lastX = car->position.x;
                    s_lastZ = car->position.z;
                    int bestI = -1;
                    if (s_rIdx < 0) {
                        float bestD2 = 1e30f;
                        for (int i = 0; i < n; i++) {
                            Vector3 rp = WorldRoutePoint(i);
                            float dx = rp.x - car->position.x;
                            float dz = rp.z - car->position.z;
                            float d2 = dx * dx + dz * dz;
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                bestI = i;
                            }
                        }
                    } else {
                        /* la ruta de Mundo es ABIERTA (hueco de 412.7 m
                           seg n-1->0, route_probe): ventana SIN envolver;
                           tras cruzar la linea el salto > 50 m reinicia la
                           busqueda completa y recaptura en idx 0..
                           EXCEPCION closing: la ruta VUELVE a pasar junto
                           a p0 hacia idx ~1007 (medido en drift20: coche a
                           2 m de route[0] con nearest clavado en 1007
                           porque la ventana no ve los idx 0..): busqueda
                           COMPLETA para que el u haga wrap */
                        int lo = s_closing ? 0 : s_rIdx - 90;
                        if (lo < 0) lo = 0;
                        int hi = s_closing ? n - 1 : s_rIdx + 90;
                        if (hi > n - 1) hi = n - 1;
                        float bestD2 = 1e30f;
                        for (int k = lo; k <= hi; k++) {
                            Vector3 rp = WorldRoutePoint(k);
                            float dx = rp.x - car->position.x;
                            float dz = rp.z - car->position.z;
                            float d2 = dx * dx + dz * dz;
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                bestI = k;
                            }
                        }
                    }
                    if (bestI >= -90) {
                        while (bestI < 0) bestI += n;
                        while (bestI >= n) bestI -= n;
                        s_rIdx = bestI;
                        /* ruta ABIERTA: clamp al final; solo en los
                           ultimos ~50 m (12 seg de ~4.3 m) el objetivo
                           pasa al punto 0 para cruzar la linea por la
                           carretera fisica que cierra el anillo. PEGAJOSO:
                           sin histéresis el nearest oscila 1059<->1061 y el
                           objetivo salta oeste/este sin cruzar nunca */
                        if (s_rIdx < 0) s_closing = false;
                        if (bestI >= n - 12) s_closing = true;
                        if (bestI < 30) s_closing = false;
                        bool nearEnd = s_closing;
                        int look = 30 + (int)(car->absVel * 1.5f);
                        if (look > 75) look = 75;
                        if (fabsf(s_lookCurve) > 2.2f) look = 10;
                        else if (fabsf(s_lookCurve) > 1.2f) look = 18;
                        int ti = bestI + look;
                        if (ti > n - 1) ti = n - 1;
                        tgt = nearEnd ? WorldRoutePoint(0)
                                      : WorldRoutePoint(ti);
                        int in8 = bestI + 8;
                        if (in8 > n - 1) in8 = n - 1;
                        tgtN = nearEnd ? WorldRoutePoint(0)
                                       : WorldRoutePoint(in8);
                        int ia = bestI + 2;
                        if (ia > n - 1) ia = n - 1;
                        int ib = bestI + look + 2;
                        if (ib > n - 1) ib = n - 1;
                        Vector3 pa = WorldRoutePoint(ia);
                        Vector3 pb = WorldRoutePoint(ib);
                        Vector3 pc = WorldRoutePoint(bestI);
                        float y1 = atan2f(pa.x - pc.x, pa.z - pc.z);
                        float y2 = atan2f(pb.x - tgt.x, pb.z - tgt.z);
                        dYawCurve = atan2f(sinf(y2 - y1), cosf(y2 - y1));
                        uEst = (float)bestI / (float)n;
                        ok = true;
                    }
                }
            } else if (RouteActive()) {
                /* Pistas modelo (Torcs): bucle CERRADO, ventana con wrap
                   (ruudskogen/aalborg/ole: route_extract cada 5 m). */
                int n = RouteCount();
                if (n > 4) {
                    float jx = s_lastX - car->position.x;
                    float jz = s_lastZ - car->position.z;
                    if (s_rIdx >= 0 && jx * jx + jz * jz > 50.0f * 50.0f)
                        s_rIdx = -1;
                    s_lastX = car->position.x;
                    s_lastZ = car->position.z;
                    int bestI = s_rIdx;
                    if (s_rIdx < 0) {
                        float bestD2 = 1e30f;
                        for (int i = 0; i < n; i++) {
                            Vector3 rp = RoutePointAt(i);
                            float dx = rp.x - car->position.x;
                            float dz = rp.z - car->position.z;
                            float d2 = dx * dx + dz * dz;
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                bestI = i;
                            }
                        }
                    } else {
                        int lo = s_rIdx - 90, hi = s_rIdx + 90;
                        float bestD2 = 1e30f;
                        for (int k = lo; k <= hi; k++) {
                            int kk = (k % n + n) % n;
                            Vector3 rp = RoutePointAt(kk);
                            float dx = rp.x - car->position.x;
                            float dz = rp.z - car->position.z;
                            float d2 = dx * dx + dz * dz;
                            if (d2 < bestD2) {
                                bestD2 = d2;
                                bestI = kk;
                            }
                        }
                    }
                    if (bestI >= 0) {
                        s_rIdx = bestI;
                        /* look-ahead en METROS (route_extract Torcs: 5 m
                           por punto; las constantes de japon, con espaciado
                           fino, cortaban las horquillas por el campo) */
                        float sp = RouteLength() / (float)n;
                        if (sp < 0.5f) sp = 0.5f;
                        float lm = 14.0f + car->absVel * 1.8f;
                        if (fabsf(s_lookCurve) > 2.2f) lm = 8.0f;
                        else if (fabsf(s_lookCurve) > 1.2f) lm = 16.0f;
                        int look = (int)(lm / sp);
                        if (look < 3) look = 3;
                        if (look > 90) look = 90;
                        int ti = (bestI + look) % n;
                        int in8 = (bestI + 8) % n;
                        tgt = RoutePointAt(ti);
                        tgtN = RoutePointAt(in8);
                        int ia = (bestI + 2) % n;
                        int ib = (bestI + look + 2) % n;
                        Vector3 pa = RoutePointAt(ia);
                        Vector3 pb = RoutePointAt(ib);
                        Vector3 pc = RoutePointAt(bestI);
                        float y1 = atan2f(pa.x - pc.x, pa.z - pc.z);
                        float y2 = atan2f(pb.x - tgt.x, pb.z - tgt.z);
                        dYawCurve = atan2f(sinf(y2 - y1), cosf(y2 - y1));
                        uEst = (float)bestI / (float)n;
                        ok = true;
                    }
                }
            }
            InputVirtualSetEnabled(ok);
            if (ok) {
                Vector3 cf0 = CarForward(car);
                float vx = car->velocity.x * cf0.x + car->velocity.z * cf0.z;
                bool steerOk = vx > -0.5f;
                /* modo closing: la ruta no tiene puntos en el hueco y la
                   linea recta a route[0] NO es carretera (gap_probe:
                   onRoad=0 en todo el tramo medio; la carretera fisica
                   sale de pEnd hacia WSW). Seguir la CARRETERA: punto
                   onRoad mas lejano en un abanico +-60 deg alrededor del
                   morro (el centro se evalua primero: desempata recto). */
                if (s_closing) {
                    float bestR = 0.0f;
                    float bestA = 0.0f;
                    for (int da = 0; da <= 4; da++) {
                        for (int sg = 0; sg < 2; sg++) {
                            if (da == 0 && sg == 1) continue;
                            float a2 = (float)da * 0.26f
                                       * (sg == 0 ? 1.0f : -1.0f);
                            float ca = cosf(a2), sa = sinf(a2);
                            float dirx = cf0.x * ca - cf0.z * sa;
                            float dirz = cf0.z * ca + cf0.x * sa;
                            for (int r = 120; r >= 20; r -= 10) {
                                float px = car->position.x + dirx * (float)r;
                                float pz = car->position.z + dirz * (float)r;
                                if (TrackOnRoad(px, pz)) {
                                    if ((float)r > bestR) {
                                        bestR = (float)r;
                                        bestA = a2;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (bestR > 0.0f) {
                        float ca = cosf(bestA), sa = sinf(bestA);
                        float dirx = cf0.x * ca - cf0.z * sa;
                        float dirz = cf0.z * ca + cf0.x * sa;
                        tgt.x = car->position.x + dirx * bestR;
                        tgt.z = car->position.z + dirz * bestR;
                        float rN = bestR < 30.0f ? bestR : 30.0f;
                        tgtN.x = car->position.x + dirx * rN;
                        tgtN.z = car->position.z + dirz * rN;
                    }
                }
                /* fuera de carretera sostenido: el objetivo pasa a ser el
                   punto de ruta mas cercano (volver a la via directo);
                   medido: bolsillo a 4.8 m de la via en idx 796 con el
                   coche encajado 16 min mirando al target lejano */
                static float s_offT = 0.0f;
                if (TrackOnRoad(car->position.x, car->position.z))
                    s_offT = 0.0f;
                else s_offT += dt;
                if (s_offT > 1.5f && s_rIdx >= 0 && s_rIdx < 4096) {
                    Vector3 rp;
                    if (japon) rp = JaponRoutePoint(s_rIdx);
                    else if (RouteActive()) {
                        int rn = RouteCount();
                        rp = rn > 0 ? RoutePointAt(s_rIdx % rn)
                                    : (Vector3){0.0f, 0.0f, 0.0f};
                    } else rp = WorldRoutePoint(s_rIdx);
                    tgt = rp;
                    tgtN = rp;
                }
                float tx = tgt.x - car->position.x;
                float tz = tgt.z - car->position.z;
                float tl = sqrtf(tx * tx + tz * tz);
                float ang = 0.0f;
                if (tl > 1e-3f) {
                    tx /= tl;
                    tz /= tl;
                    ang = atan2f(cf0.x * tz - cf0.z * tx,
                                 cf0.x * tx + cf0.z * tz);
                }
                /* angulo LOCAL (punto a ~16 m, idx+8): en horquillas el
                   objetivo lejano queda del lado contrario y el angulo
                   global vale ~PI aunque el morro vaya bien por la via;
                   gas/freno/maniobra se rigen por el local */
                float angN = 0.0f;
                {
                    float nx = tgtN.x - car->position.x;
                    float nz = tgtN.z - car->position.z;
                    float nl = sqrtf(nx * nx + nz * nz);
                    if (nl > 1e-3f) {
                        nx /= nl;
                        nz /= nl;
                        angN = atan2f(cf0.x * nz - cf0.z * nx,
                                      cf0.x * nx + cf0.z * nz);
                    }
                }
                float aN = fabsf(angN);
                /* deadband crece con la velocidad: a 30 m/s el morro no
                   requiere correcciones de menos de ~0.17 rad */
                float db = 0.05f + 0.004f * car->absVel;
                /* velocidad objetivo por curvatura de la ruta prospectiva
                   (techo 40 m/s = 144 km/h: los checkpoints de velocidad
                   piden 120-160 km/h en un u dado; curvas suaves < 0.25
                   rad no penalizan) */
                float vMax = 40.0f - 32.0f
                           * fminf(fmaxf(fabsf(dYawCurve) - 0.25f, 0.0f)
                                   / 0.85f, 1.0f);
                /* a baja velocidad gas casi siempre: sin gas no gira, y en
                   el spawn (frente 143 deg contra carrera) hay que hacer un
                   cambio de sentido controlado */
                /* F3: modo drift (SHAKOTAN_AUTOPLAY_DRIFT): handbrake en curvas
                   con histéresis (engancha con |ang|<0.6, suelta en >0.9
                   para que el agarre trasero frene el giro antes del
                   trompo), gas sostenido y el persecutor de ruta apuntando
                   al lookahead hace de contra-volante. Sin corte de gas
                   por angulo ni freno por angulo grande (solo exceso de
                   v) para no matar la cadena de derrape. */
                static bool s_hbOn = false;
                static bool s_revMode = false;
                static float s_revClock = 0.0f;
                static float s_stuckT = 0.0f;
                static int s_revCount = 0;
                static Vector3 s_revPos = { 0 };
                static float s_revEsc = 0.0f;
                if (!s_revMode) {
                    /* disparo de maniobra: atascado (< 1.0 m/s) O morro
                       mal puesto (> 1.2 rad sostenido) a baja velocidad
                       (zona muerta medida: v=0.8 con ang=1.48 pegado
                       contra obstaculo en la costura de la meta) */
                    if (car->absVel < 1.0f
                        || (aN > 1.5f && car->absVel < 8.0f))
                        s_stuckT += dt;
                    else s_stuckT = 0.0f;
                    if (s_stuckT > 1.2f) {
                        s_revMode = true;
                        /* escalacion: si el reintento cae en el mismo
                           bolsillo (< 8 m del intento anterior), la
                           reversa se alarga (horquilla de aalborg idx
                           404: 3 intentos sin salir con reloj fijo) */
                        float dxr = car->position.x - s_revPos.x;
                        float dzr = car->position.z - s_revPos.z;
                        if (dxr * dxr + dzr * dzr < 64.0f) {
                            s_revEsc += 1.0f;
                            if (s_revEsc > 3.0f) s_revEsc = 3.0f;
                        } else s_revEsc = 0.0f;
                        s_revPos = car->position;
                        /* mas morro fuera de sitio => mas maniobra
                           (horquillas 180 en carretera estrecha) */
                        float need = 1.5f + 2.0f * aN + s_revEsc;
                        if (need > 6.0f) need = 6.0f;
                        s_revClock = need;
                        s_revCount++;
                    }
                } else {
                    s_revClock -= dt;
                    if (s_revClock <= 0.0f) {
                        s_revMode = false;
                        s_stuckT = 0.0f;
                    }
                }
                /* compromiso suave: solo horquillas fuertes y con v de
                   crucero (el handbrake a baja velocidad metia el coche
                   en los bolsillos de las horquillas trabadas) */
                bool curveHB = s_driveDrift && vx > 12.0f
                               && fabsf(dYawCurve) > 0.6f;
                if (!curveHB) s_hbOn = false;
                else if (!s_hbOn && fabsf(ang) < 0.6f) s_hbOn = true;
                else if (s_hbOn && fabsf(ang) > 0.9f) s_hbOn = false;
                bool driftHold = s_hbOn && !s_revMode;
                if (s_revMode) {
                    /* recuperacion: reversa (BRAKE sostenido activa
                       reversing en car.c) girando el morro HACIA el
                       objetivo (en marcha atras el steering se invierte);
                       con morro alineado (angN ~ 0) la reversa RECTA
                       devuelve al mismo charco: sesgo alterno por intento
                       para salir de bolsillos (medido: idx 796, 16 min
                       oscilando en el mismo punto) */
                    bool bias = (s_revCount & 1) != 0;
                    float steerN = angN;
                    if (fabsf(angN) < 0.4f)
                        steerN = bias ? 0.8f : -0.8f;
                    else if (bias)
                        steerN = -angN;
                    InputVirtualSet(INPUT_ACCELERATE, false);
                    InputVirtualSet(INPUT_BRAKE, true);
                    InputVirtualSet(INPUT_LEFT, steerN > db);
                    InputVirtualSet(INPUT_RIGHT, steerN < -db);
                    InputVirtualSet(INPUT_HANDBRAKE, false);
                } else {
                InputVirtualSet(INPUT_ACCELERATE,
                                (driftHold || aN < 0.9f
                                 || car->absVel < 5.0f)
                                && car->absVel < vMax);
                InputVirtualSet(INPUT_BRAKE,
                                (aN > (driftHold ? 2.2f : 1.5f)
                                 && car->absVel > 4.0f)
                                || car->absVel > vMax + 3.0f);
                /* LEFT sube el yaw con marcha adelante (Pacejka con signo
                   negativo: steer- da FyF<0, yawTorque<0, yaw-=yawRate ->
                   yaw+): ang<0 (objetivo a la derecha del morro) => LEFT */
                InputVirtualSet(INPUT_LEFT, steerOk && ang < -db);
                InputVirtualSet(INPUT_RIGHT, steerOk && ang > db);
                InputVirtualSet(INPUT_HANDBRAKE, driftHold);
                }
                /* nitro en recta (curvatura baja) para objetivos de
                   velocidad: si hay checkpoint armado, se RESERVA hasta la
                   zona del gate y ahi el vMax ignora la curvatura (el gate
                   pide km/h en un u dado; al completarse el evento se
                   desarma y el driver vuelve a frenar por curvatura) */
                const EventoDef *dev = EventosArmada();
                bool evVel = dev != NULL
                             && strcmp(dev->tipo, "velocidad") == 0
                             && dev->meta > 0.0f;
                bool inGate = evVel && uEst >= dev->meta - 0.06f
                              && uEst <= dev->meta + 0.02f;
                if (inGate) vMax = 40.0f;
                bool nitroGate = evVel
                             ? (uEst >= dev->meta - 0.10f && aN < 0.5f)
                             : (aN < 0.25f && fabsf(dYawCurve) < 0.25f);
                InputVirtualSet(INPUT_NITRO,
                                nitroGate && car->absVel > 10.0f);
                s_lookCurve = dYawCurve;
                if (++s_driveDiag >= 20) {
                    s_driveDiag = 0;
                    printf("AUTOPLAY_DRIVE: ang=%+.2f v=%.1f vx=%+.1f "
                           "yaw=%+.2f pos=(%.1f,%.1f) idx=%d tgt=(%.1f,%.1f) "
                           "curve=%+.2f T=%d N=%d m=%.0f u=%.3f "
                           "dr=%d da=%.2f pts=%.0f\n",
                           ang, car->absVel, vx, car->yaw,
                           car->position.x, car->position.z, s_rIdx,
                           tgt.x, tgt.z, dYawCurve,
                           IsActionDown(INPUT_ACCELERATE) ? 1 : 0,
                           IsActionDown(INPUT_NITRO) ? 1 : 0, car->nitro,
                           uEst, car->drifting ? 1 : 0, car->driftAmount,
                           Economy_DriftPending());
                    fflush(stdout);
                }
            } else {
                InputVirtualSet(INPUT_ACCELERATE, false);
                InputVirtualSet(INPUT_BRAKE, false);
                InputVirtualSet(INPUT_LEFT, false);
                InputVirtualSet(INPUT_RIGHT, false);
                if (++s_driveDiag >= 60) {
                    s_driveDiag = 0;
                    printf("AUTOPLAY_DRIVE: en espera de ruta\n");
                    fflush(stdout);
                }
            }
        }
    }
    /* T5 (queja): durante la cinematica de salida el coche queda CLAVADO en
       su parrilla: sin input, sin integracion de fisica. La camara scripted
       (mas abajo) y el resto del frame siguen vivos. */
    if (CineActive()) CarFreeze(car);
    else CarUpdate(car, dt);
    /* Hito 3: en parrilla el coche esta RETENIDO (la cuenta atras corre) y
       las rpm siguen al acelerador; al caer el verde se aplica el veredicto
       (perfecta = boost, quemada = rueda patinando). */
    car->revving = ArranqueHeld();
    static int s_arrPrevPhase = ARRANQUE_OFF;
    int arrPhase = ArranquePhase();
    if (!CineActive())
        ArranqueUpdate(car->rpm / car->spec.redline,
                       IsActionDown(INPUT_ACCELERATE) ? 1.0f : 0.0f, dt);
    if (arrPhase != ARRANQUE_OFF && ArranquePhase() == ARRANQUE_GO
        && s_arrPrevPhase != ARRANQUE_GO) {
        CarApplyLaunch(car, ArranqueVerdict());
        car->revving = false;
    }
    s_arrPrevPhase = ArranquePhase();
    if (ArranqueHeld()) {
        car->velocity.x = 0.0f;
        car->velocity.z = 0.0f;
        car->yawRate = 0.0f;
    }
    if (!ArranqueHeld() && !CineActive()) RivalCarUpdate(&car->position, dt);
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

    /* Hito 7 (b): colision por sondas (morro/centro/cola) + par de choque
     * excentrico, resuelta en car.c (CarWallResolve). Hito 8: el golpe
     * fuerte deforma la zona (vertices) y suma desgaste persistente. */
    CarWallInfo wi;
    if (CarWallResolve(car, &wi)) {
        Economy_NoteWallHit();
        if (wi.impulse > 0.0f) {
            float imp = wi.impulse;
            /* A8: gancho de BRAVO (camera.h): sacudida de impacto al chocar. */
            float kick = 0.05f + 0.30f * (imp / 18.0f);
            if (kick > 0.35f) kick = 0.35f;
            ChaseCamKick(cc, kick);
            if (imp > 2.0f) {
                float s = imp / 18.0f;
                if (s > 1.0f) s = 1.0f;
                /* A5: choque por SFX propio (variantes WAV); el golpe suave
                   de trafico sigue por el bus audio_sys. Hito 7b: paneo
                   estereo segun el lado del impacto (offset del hit sobre
                   el eje derecho del coche, saturado a +-1.5 m). */
                Vector3 rgt = CarRight(car);
                float side = (wi.hitPos.x - car->position.x) * rgt.x
                           + (wi.hitPos.z - car->position.z) * rgt.z;
                float pan = side / 1.5f;
                if (pan > 1.0f) pan = 1.0f;
                if (pan < -1.0f) pan = -1.0f;
                SfxGameCrashPan(s, pan);
            }
            int cs = *curSlot;
            if (imp > 6.0f && cs >= 0 && slots[cs].loaded) {
                /* golpe -> abolladura: hit/direccion al espacio del
                   modelo (front = -Z, right = +X; yawOffset incluido) */
                Vector3 fwd = CarForward(car);
                Vector3 rgt = CarRight(car);
                Vector3 d = { wi.hitPos.x - car->position.x,
                              wi.hitPos.y - car->position.y,
                              wi.hitPos.z - car->position.z };
                float f = d.x * fwd.x + d.z * fwd.z;
                float r = d.x * rgt.x + d.z * rgt.z;
                float nf = wi.normal.x * fwd.x + wi.normal.y * fwd.z;
                float nr = wi.normal.x * rgt.x + wi.normal.y * rgt.z;
                float co = cosf(slots[cs].yawOffset);
                float si = sinf(slots[cs].yawOffset);
                float sc = slots[cs].scale > 0.01f ? slots[cs].scale : 1.0f;
                Vector3 hitM = { (r * co + (-f) * si) / sc - slots[cs].ox,
                                 d.y / sc - slots[cs].oy,
                                 (-r * si + (-f) * co) / sc - slots[cs].oz };
                Vector3 dirM = { nr * co + (-nf) * si,
                                 0.0f,
                                 -nr * si + (-nf) * co };
                CarDamageApply(&slots[cs], hitM, dirM, imp);
                const char *ck = ModelPathOf(cs);
                if (ck) {
                    int wear = SaveGetCarWear(ck);
                    wear += 1 + (int)(imp / 6.0f);
                    if (wear > 100) wear = 100;
                    SaveSetCarWear(ck, wear);
                }
            }
        }
    }

    /* A7 (#29): el tick de cadena alimente el pending con multiplicador. */
    Economy_DriftTick(car->drifting, dt, car->driftAmount * fabsf(car->t_vF) * dt);

    /* Hito 7 (d): humo de drift (pool fijo, billboards) + marcas: la API
     * TrackSkidMark es de BRAVO (solo pinta en pista japon), se alimenta
     * desde aqui con la fuerza de derrape medida. */
    {
        static float s_fxAcc = 0.0f;
        static int   s_fxWheel = 0;
        static float s_markAcc = 0.0f;
        Vector3 fwd = CarForward(car);
        Vector3 rgt = CarRight(car);
        float latV = car->velocity.x * rgt.x + car->velocity.z * rgt.z;
        float spd = sqrtf(car->velocity.x * car->velocity.x
                          + car->velocity.z * car->velocity.z);
        float strength = car->driftAmount * spd;
        if (car->drifting && strength > 6.0f) {
            float sk = strength / 20.0f;
            if (sk > 1.0f) sk = 1.0f;
            for (int w = 0; w < 2; w++) {
                float side = (w == 0) ? 0.80f : -0.80f;
                TrackSkidMark(car->position.x - fwd.x * 1.30f + rgt.x * side,
                              car->position.z - fwd.z * 1.30f + rgt.z * side,
                              sk);
            }
        }
        if (car->drifting && fabsf(latV) > 3.0f && spd > 5.0f) {
            s_fxAcc += dt;
            while (s_fxAcc >= 0.030f) {
                s_fxAcc -= 0.030f;
                s_fxWheel ^= 1;
                float side = s_fxWheel ? 0.80f : -0.80f;
                Vector3 wp = { car->position.x - fwd.x * 1.30f + rgt.x * side,
                               car->position.y - 0.30f,
                               car->position.z - fwd.z * 1.30f + rgt.z * side };
                Vector3 vv = { rgt.x * latV * 0.35f, 1.4f, rgt.z * latV * 0.35f };
                DriftFxSpawn(wp, vv, 0.55f, 1.1f);
                if (s_markAcc >= 0.07f) {
                    s_markAcc = 0.0f;
                    float sk = strength / 20.0f;
                    if (sk > 1.0f) sk = 1.0f;
                    wp.y = TrackHeightAt(wp.x, wp.z) + 0.03f;
                    if (wp.y > -900.0f)
                        DriftMarkAdd(wp, car->yaw, sk);
                }
                s_markAcc += 0.030f;
            }
        } else if (car->throttleInput > 0.7f && spd > 0.5f && spd < 6.0f
                   && !car->sus_airborne) {
            /* quemada en salida (rueda trasera patinando a poco velocidad):
               humo directo detras del eje trasero */
            static float s_burnAcc = 0.0f;
            s_burnAcc += dt;
            while (s_burnAcc >= 0.050f) {
                s_burnAcc -= 0.050f;
                s_fxWheel ^= 1;
                float side = s_fxWheel ? 0.80f : -0.80f;
                Vector3 wp = { car->position.x - fwd.x * 1.30f + rgt.x * side,
                               car->position.y - 0.25f,
                               car->position.z - fwd.z * 1.30f + rgt.z * side };
                Vector3 vv = { rgt.x * 0.5f, 1.6f, rgt.z * 0.5f };
                DriftFxSpawn(wp, vv, 0.50f, 0.9f);
            }
        } else {
            s_fxAcc = 0.0f;
        }
        DriftFxUpdate(dt);
    }

    /* Hito 8 (b): desgaste por uso (1 punto por km recorrido), con
       persistencia en save via SaveSetCarWear. */
    {
        static float s_wearDist = 0.0f;
        float spd2 = car->velocity.x * car->velocity.x
                   + car->velocity.z * car->velocity.z;
        s_wearDist += sqrtf(spd2) * dt;
        if (s_wearDist >= 1000.0f) {
            s_wearDist -= 1000.0f;
            const char *ck2 = ModelPathOf(*curSlot);
            if (ck2) {
                int w = SaveGetCarWear(ck2) + 1;
                if (w > 100) w = 100;
                SaveSetCarWear(ck2, w);
            }
        }
    }

    float gndY = TrackHeightAt(car->position.x, car->position.z);
    if (gndY > -999.0f) car->position.y = gndY + 0.5f;
    /* Hito 2: FOV de OPCIONES como base del FOV dinamico (antes el fovy
     * fijo pisaba el dinamico cada frame), ciclo de presets con B y
     * editor de la perseguida (B + PGUP/DN, HOME/END, INS/DEL, ,/.) */
    ChaseCamSetFovBase(cc, (float)OptionsGetFov());
    ChaseCamEdit(cc, dt);
    if (IsKeyPressed(KEY_B)) {
        ChaseCamCycle(cc);
        s_camMsgT = 2.0f;
    }
    /* Hito 10: mientras corre una cinematica, la camara es la scripted
       (skip con ESC/ENTER/ESPACIO; probe por keyframe para E2E). */
    if (CineActive()) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)
            || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) {
            CineSkip();
            static bool s_cineProbeQ = false;
            static bool s_cineProbeInit = false;
            if (!s_cineProbeInit) {
                s_cineProbeQ = getenv("SHAKOTAN_CINE_PROBE") != NULL;
                s_cineProbeInit = true;
            }
            if (s_cineProbeQ) printf("CINE_PROBE skip\n");
        }
        int prevKf = CineLastKeyIdx();
        CineUpdate(dt);
        static bool s_cineProbeQ2 = false;
        static bool s_cineProbeInit2 = false;
        if (!s_cineProbeInit2) {
            s_cineProbeQ2 = getenv("SHAKOTAN_CINE_PROBE") != NULL;
            s_cineProbeInit2 = true;
        }
        if (s_cineProbeQ2) {
            if (CineLastKeyIdx() > prevKf) {
                Camera3D cp = CinePose();
                printf("CINE_PROBE id=%s t=%.2f kf=%d pos=(%.1f,%.1f,%.1f) "
                       "fov=%.0f v=%.2f\n", CineCurrentId(), CineClock(),
                       CineLastKeyIdx(),
                       cp.position.x, cp.position.y, cp.position.z, cp.fovy,
                       car->absVel);
            }
            if (!CineActive()) printf("CINE_PROBE end\n");
        }
        cc->cam = CinePose();
    } else {
        ChaseCamUpdate(cc, car, dt);
    }

    /* Hito 10: presentacion del coche/trazada a demanda (K). */
    if (IsKeyPressed(KEY_K) && !CineActive())
        CinePlay("presentacion", car->position, car->yaw);

    if (IsKeyPressed(KEY_F1)) *showHud = !*showHud;
    if (IsKeyPressed(KEY_F7)) ModelToggleUvFlipV();
    if (IsKeyPressed(KEY_TAB)) {
        ModelCycle(slots, curSlot);
        /* Hito 8: el coche cambiado es el que se deforma ahora */
        if (*curSlot >= 0 && slots[*curSlot].loaded)
            CarDamageBind(&slots[*curSlot]);
    }
    if (IsKeyPressed(KEY_C))   ModelCycleTint(slots, *curSlot);
    ModelHandleAdjust(slots, *curSlot, dt);
    static const int trackKeys[] = { KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE,
                                     KEY_SIX, KEY_SEVEN, KEY_EIGHT, KEY_NINE, KEY_ZERO };
    int nKeys = (int)(sizeof(trackKeys) / sizeof(trackKeys[0]));
    if (nKeys > TrackCount()) nKeys = TrackCount();
    for (int i = 0; i < nKeys; i++) {
        if (IsKeyPressed(trackKeys[i]) && TrackCurrent() != i) {
            TrackSelect(i);
            ResetRace(car, cc, slots, *curSlot);
            break;
        }
    }
    if (IsKeyPressed(KEY_R)) ResetRace(car, cc, slots, *curSlot);
    if (!ArranqueHeld() && !CineActive()) LapUpdate(car, dt);
    TutorialUpdate(car, dt);
    {
        const PoiDef *poi = PoisDrawOverlay(car->position.x, car->position.z);
        if (poi && !strcmp(poi->tipo, "taller") && IsKeyPressed(KEY_ENTER)) {
            *state = GAME_STATE_GARAGE;
            return;
        }
        const CapituloDef *capDone = QrStoryRun()
            ? CapitulosCheckTriggers() : NULL;
        if (capDone && capDone->intro[0] && FileExists(capDone->intro)) {
            DialogUiSetReturnState(GAME_STATE_GAMEPLAY);
            DialogUiLoad(capDone->intro);
            *state = GAME_STATE_DIALOG;
            return;
        }
    }
    if (IsGameplayExitPressed()) *state = GAME_STATE_PAUSE;

    /* Hito 4: sonda E2E de modos (SHAKOTAN_EVENTO_PROBE): cada 2 s imprime el
       estado del evento armado y del progreso de carrera; RESULTADO_PROBE
       al mostrarse el panel (veredicto + recompensa + dinero). */
    {
        static bool s_evProbe = false;
        static bool s_evProbeInit = false;
        static float s_evProbeT = 0.0f;
        static bool s_evResPrinted = false;
        if (!s_evProbeInit) {
            s_evProbe = getenv("SHAKOTAN_EVENTO_PROBE") != NULL;
            s_evProbeInit = true;
        }
        if (s_evProbe) {
            const EventoDef *ev = EventosArmada();
            float distP = 0.0f;
            float u = RaceProgressAny(car->position.x, car->position.z,
                                      &distP);
            s_evProbeT += dt;
            if (s_evProbeT >= 2.0f) {
                s_evProbeT = 0.0f;
                printf("EVENTO_PROBE t=%.1f u=%.3f kmh=%.0f drift=%.0f "
                       "money=%d ev=%s obj=%.1f done=%d\n",
                       s_lap.cur, u, car->absVel * 3.6f,
                       Economy_DriftPending(), SaveGetMoney(),
                       ev ? ev->tipo : "-", ev ? ev->objetivo : 0.0f,
                       ev ? (int)ev->done : -1);
            }
            if (s_results.clock > 0.0f && !s_evResPrinted) {
                s_evResPrinted = true;
                printf("RESULTADO_PROBE time=%.2f evWon=%d evReward=%d "
                       "money=%d sprint=%d\n",
                       s_results.time, (int)s_results.evWon,
                       s_results.evReward, SaveGetMoney(),
                       (int)s_results.sprint);
            }
            if (s_results.clock <= 0.0f) s_evResPrinted = false;
        }
    }
}

#ifdef ALFA_WATCHDOG
/* Diagnostico E2E: si el bucle principal no re-arma el temporizador en 20 s
   (bucle infinito), vuelca el RIP al stderr y sale. Inerte sin -DALFA_WATCHDOG. */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <sys/ucontext.h>
#include <unistd.h>
static void AlfaWatchdogHandler(int sig, siginfo_t *si, void *uc)
{
    (void)sig;
    (void)si;
    ucontext_t *u = (ucontext_t *)uc;
    void *rip = (void *)u->uc_mcontext.gregs[REG_RIP];
    char buf[64];
    int n = snprintf(buf, sizeof buf, "WATCHDOG_RIP=%p\n", rip);
    ssize_t w = write(2, buf, n);
    (void)w;
    _exit(42);
}
#endif

/* SHAKOTAN_AUTOPLAY_CYCLE=<seg>: segundos extra ciclando coches en el selector
   antes de saltar a GAMEPLAY (default 3 s = 9.0-6.0). E2E del crash del
   selector: el admin cicla muchos mas coches de lo que 3 s cubren. */
static float s_autoCycEnd(void)
{
    float extra = 3.0f;
    const char *c = getenv("SHAKOTAN_AUTOPLAY_CYCLE");
    if (c) {
        float v = (float)atof(c);
        if (v > 0.0f && v < 3600.0f) extra = v;
    }
    return 6.0f + extra;
}

/* Tanda 0.1: segundos de carrera antes de entrar en pausa (sonda E2E). */
static float s_autoPauseAt(void)
{
    float v = 0.0f;
    const char *c = getenv("SHAKOTAN_AUTOPLAY_PAUSE");
    if (c) {
        v = (float)atof(c);
        if (v < 0.0f || v > 3600.0f) v = 0.0f;
    }
    return v;
}

int main(void) {
#ifdef ALFA_WATCHDOG
    {
        struct sigaction sa;
        memset(&sa, 0, sizeof sa);
        sa.sa_sigaction = AlfaWatchdogHandler;
        sa.sa_flags = SA_SIGINFO;
        sigaction(SIGALRM, &sa, NULL);
        alarm(20);
    }
#endif
    const int W = 960, H = 540;

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(W, H, "ShakoTan");
    if (FileExists("assets/ui/icono.png")) {
        Image icon = LoadImage("assets/ui/icono.png");
        if (IsImageValid(icon)) {
            SetWindowIcon(icon);
        }
        UnloadImage(icon);
    }
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    InitInputSystem();
    SaveInit();
    for (int a = 0; a < INPUT_ACTION_COUNT; a++) {
        int savedKey = SaveGetActionKey(a);
        if (savedKey > 0) SetActionKey((GameAction)a, savedKey);
    }
    AudioSysInit();
    SfxGameInit();
    OptionsApplyPersisted();
    if (IsAudioDeviceReady()) {
        for (int i = 0; i < MUSIC_PIECES - 1; i++) {
            if (FileExists(kMusicPieceFiles[i]))
                s_musicBach[i] = LoadMusicStream(kMusicPieceFiles[i]);
        }
        for (int i = 0; i < MUSIC_PIECES - 1; i++) {
            if (s_musicBach[i].frameCount > 0)
                TRACELOG(LOG_INFO, "AUDIO: pieza Bach %d cargada (%.1f s)", i + 1, (float)s_musicBach[i].frameCount / s_musicBach[i].sampleRate);
        }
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
    /* Hito 2: preset forzado para verificacion E2E headless */
    {
        const char *camEnv = getenv("SHAKOTAN_CAMERA_PRESET");
        if (camEnv) {
            int p = atoi(camEnv);
            if (p >= 0 && p < CAM_PRESET_N) {
                cc.preset = p;
                ChaseCamSnap(&cc, &car);
            }
        }
    }

    ModelSlot slots[MODEL_ARRAY_CAP] = {0};
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    /* Hito 8 (a): la copia CPU para deformar se hace POR CARRERA en
       ResetRace (solo el coche actual: memoria acotada; ver ResetRace). */

    const char *startEnv = getenv("SHAKOTAN_START_TRACK");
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
    bool showHud = false;   /* telemetria solo bajo F1 (peticion admin) */
    bool devMode = false;
    bool restart = false;

    while (!WindowShouldClose() && state != GAME_STATE_QUIT) {
#ifdef ALFA_WATCHDOG
        alarm(20);
#endif
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;

        SaveAutosave(dt);
        UpdateSystemInputs(&devMode);
        UpdateDeveloperShortcuts(&devMode, &car);
        if (IsKeyPressed(KEY_F5)) VbToggle();
        VbUpdate((state == GAME_STATE_GAMEPLAY) ? VB_MODE_GAME
                                                : VB_MODE_MENU);
        if (devMode && TrackIsJaponTrack()) {
            if (IsKeyPressed(KEY_F9)) JaponDebugBugMark(car.position);
            if (IsKeyPressed(KEY_F10)) JaponDebugBugDump();
        }

        GameState prevState = state;

        /* SHAKOTAN_AUTOPLAY: reproue sin input la transicion menu->mundo abierto
           (LOGO->MENU->pistas->coche con ciclos->GAMEPLAY). Para harnesses
           headless; no afecta el juego normal. */
        if (getenv("SHAKOTAN_AUTOPLAY")) {
            static float autoT = 0.0f;
            autoT += dt;
            if (state == GAME_STATE_LOGO && autoT > 3.5f) {
                state = GAME_STATE_MENU;
            } else if (state == GAME_STATE_MENU && autoT > 4.5f) {
                state = GAME_STATE_TRACK_SELECT;
            } else if (state == GAME_STATE_TRACK_SELECT && autoT > 5.5f) {
                /* Con SHAKOTAN_AUTOPLAY_SPRINT arma un sprint (valida el bucle
                   del evento: recordatorio en seleccion, HUD de objetivo en
                   carrera y panel de resultados con recompensa).
                   SHAKOTAN_AUTOPLAY_EVENTO=<id> arma CUALQUIER evento del
                   catalogo y salta a su pista (H6: evidencia de arranque
                   de cada modo sin crash). */
                if (getenv("SHAKOTAN_AUTOPLAY_SPRINT")) {
                    TrackSelect(0);
                    EventosArm("sprint_alpina1_mitad");
                } else if (getenv("SHAKOTAN_AUTOPLAY_EVENTO")) {
                    const char *evId = getenv("SHAKOTAN_AUTOPLAY_EVENTO");
                    int trackIdx = 0;
                    const EventoDef *evFound = NULL;
                    for (int ti = 0; ti < TrackCount(); ti++) {
                        for (int ei = 0; ei < EventosCount(); ei++) {
                            const EventoDef *ev = EventosGet(ei);
                            if (strcmp(ev->id, evId) != 0) continue;
                            if (evFound == NULL) evFound = ev;
                            if (strcmp(ev->pista, TrackName(ti)) == 0)
                                trackIdx = ti;
                        }
                    }
                    TrackSelect(trackIdx);
                    EventosArm(evId);
                    /* F1: diagnostico del guard de requisito en el
                       binario real: un evento encadenado bloqueado no
                       se arma (la carrera queda libre). */
                    bool armable = evFound != NULL
                        && (strcmp(evFound->tipo, "sprint") == 0
                            || strcmp(evFound->tipo, "velocidad") == 0);
                    printf("AUTOPLAY: evento armado %s (pista %s)%s\n",
                           evId, TrackName(trackIdx),
                           EventosArmada() != NULL ? ""
                           : (armable ? " [NO ARMADO: bloqueado o no armable]"
                                      : " [tipo sin armado: se evalua por vuelta/rival/puntos]"));
                    fflush(stdout);
                } else {
                    /* E2E: SHAKOTAN_START_TRACK pisa el japon por defecto
                       (permite reproducir la carrera en cualquier pista). */
                    const char *stEnv = getenv("SHAKOTAN_START_TRACK");
                    int defTrack = 3;
                    if (stEnv) {
                        int v = atoi(stEnv);
                        if (v > 0 && v < TrackCount()) defTrack = v;
                    }
                    TrackSelect(defTrack);
                }
                state = GAME_STATE_CAR_SELECT;
            } else if (state == GAME_STATE_CAR_SELECT && autoT > 6.0f && autoT < s_autoCycEnd()) {
                static float cycT = 0.0f;
                cycT += dt;
                if (cycT > 0.7f) {
                    cycT = 0.0f;
                    ModelCycle(slots, &curSlot);
                }
            } else if (state == GAME_STATE_CAR_SELECT && autoT > s_autoCycEnd()) {
                state = GAME_STATE_GAMEPLAY;
            } else if (state == GAME_STATE_GAMEPLAY && autoT > s_autoCycEnd()
                       && s_autoPauseAt() > 0.0f
                       && autoT > s_autoCycEnd() + s_autoPauseAt()) {
                /* Tanda 0.1: sonda E2E de pausa (SHAKOTAN_AUTOPLAY_PAUSE=<seg>):
                   tras <seg> de carrera entra en GAME_STATE_PAUSE para
                   verificar con PAUSE_PROBE que el mundo queda congelado. */
                state = GAME_STATE_PAUSE;
            } else if (state == GAME_STATE_DIALOG) {
                /* E2E: el dialogo de intro (post primera vuelta) espera
                   confirmacion que el autoplay no pulsa; se ve 3 s y
                   vuelve a GAMEPLAY (DIALOG esta excluido del ResetRace,
                   la carrera sigue donde estaba). */
                static float dlgT = 0.0f;
                dlgT += dt;
                if (dlgT > 3.0f) {
                    dlgT = 0.0f;
                    state = GAME_STATE_GAMEPLAY;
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
            case GAME_STATE_STORY:    UpdateStoryState(&state); break;
            case GAME_STATE_MODE_SELECT: UpdateModeSelectState(&state); break;
            case GAME_STATE_EVENT_SETUP: UpdateEventSetupState(&state); break;
            case GAME_STATE_DIALOG:   UpdateDialogState(&state, dt); break;
            case GAME_STATE_GARAGE:   UpdateGarageState(&state, slots, &curSlot, dt); break;
            default:                  break;
        }

        AudioSysUpdate((state == GAME_STATE_GAMEPLAY) ? &car : NULL, curSlot, dt);
        /* A5: capa ambiente propia (derrape/viento/lluvia), bus audio_sys intacto */
        SfxGameUpdate((state == GAME_STATE_GAMEPLAY) ? &car : NULL, dt);

        /* Tanda 0.1: sonda de pausa — cada 2 s vuelca posiciones de trafico,
           rival, hora y clima. En PAUSE las dos lineas consecutivas deben
           ser IDENTICAS (mundo congelado, criterio de aceptacion). */
        if (s_autoPauseAt() > 0.0f) {
            static float s_probeT = 0.0f;
            s_probeT += dt;
            if (s_probeT >= 2.0f) {
                s_probeT = 0.0f;
                int nTr = JaponTrafficCount();
                Vector3 tp = nTr > 0 ? JaponTrafficPos(0) : (Vector3){ 0, 0, 0 };
                const RivalCarState *rcs = RivalCarGet();
                printf("PAUSE_PROBE state=%d traf=%d (%.2f,%.2f) rival=(%.2f,%.2f) "
                       "tod=%.4f rain=%.4f resClock=%.2f\n",
                       (int)state, nTr, tp.x, tp.z,
                       rcs ? rcs->pos.x : 0.0f, rcs ? rcs->pos.z : 0.0f,
                       JaponGetTimeOfDay(), JaponRainLevel(), s_results.clock);
                fflush(stdout);
            }
        }
        /* Hito 2: sonda de camara (SHAKOTAN_CAM_PROBE): preset/pos/fov de la
           camara cada 2 s para verificacion E2E de presets y editor. */
        if (getenv("SHAKOTAN_CAM_PROBE") != NULL) {
            static float s_camProbeT = 0.0f;
            s_camProbeT += dt;
            if (s_camProbeT >= 2.0f) {
                s_camProbeT = 0.0f;
                Vector3 p = cc.cam.position, t = cc.cam.target;
                printf("CAM_PROBE preset=%d (%s) pos=(%.2f,%.2f,%.2f) "
                       "tgt=(%.2f,%.2f,%.2f) fovy=%.1f\n",
                       cc.preset, ChaseCamPresetName(cc.preset),
                       p.x, p.y, p.z, t.x, t.y, t.z, cc.cam.fovy);
                fflush(stdout);
            }
        }

        if (restart) {
            ResetRace(&car, &cc, slots, curSlot);
            restart = false;
        } else if (state == GAME_STATE_GAMEPLAY && prevState != GAME_STATE_GAMEPLAY
                   && prevState != GAME_STATE_PAUSE && prevState != GAME_STATE_DIALOG) {
            ResetRace(&car, &cc, slots, curSlot);
        }

        PortraitsSetAnimated(state == GAME_STATE_DIALOG);
        if (state == GAME_STATE_DIALOG) PortraitsUpdate(dt);
        if (state != prevState && state != GAME_STATE_QUIT) {
            /* A6: el presupuesto de personajes 3D solo limita en carrera;
               menus y dialogos van sin limite (las escenas los necesitan) */
            PortraitsSetBudget(state == GAME_STATE_GAMEPLAY ? OptionsGetVrmSim()
                                                            : -1);
        }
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
            || state == GAME_STATE_EXTRAS || state == GAME_STATE_TRACK_SELECT
            || state == GAME_STATE_STORY || state == GAME_STATE_MODE_SELECT
            || state == GAME_STATE_EVENT_SETUP) {
            ClearBackground(BLACK);
            switch (state) {
                case GAME_STATE_LOGO:    DrawLogoState(); break;
                case GAME_STATE_MENU:    DrawMenuState(); break;
                case GAME_STATE_OPTIONS: DrawOptionsMenu(); break;
                case GAME_STATE_EXTRAS:  DrawExtrasState(); break;
                case GAME_STATE_STORY:   DrawStoryState(); break;
                case GAME_STATE_MODE_SELECT: DrawModeSelectState(); break;
                case GAME_STATE_EVENT_SETUP: DrawEventSetupState(); break;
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
            /* Tanda 0.1: en pausa se dibuja el snapshot congelado capturado
               al entrar (nada del mundo se actualiza: ni lluvia de la ruta
               de dibujo, ni relojes). */
            if (state == GAME_STATE_PAUSE) {
                if (!s_pauseSnapValid
                    || s_pauseSnap.texture.width != GetScreenWidth()
                    || s_pauseSnap.texture.height != GetScreenHeight())
                    PauseSnapshotCapture(&car, &cc, curSlot, slots);
                DrawTexturePro(s_pauseSnap.texture,
                               (Rectangle){ 0.0f, 0.0f,
                                            (float)s_pauseSnap.texture.width,
                                            -(float)s_pauseSnap.texture.height },
                               (Rectangle){ 0.0f, 0.0f, (float)GetScreenWidth(),
                                            (float)GetScreenHeight() },
                               (Vector2){ 0, 0 }, 0.0f, WHITE);
            } else {
                s_pauseSnapValid = false;
                /* F2 (peticion admin): en pistas TORCS el cielo responde a la
                   hora y al clima elegidos (el mundo japon pinta el suyo). */
                Color skyC = RaceSkyColor();
                ClearBackground(skyC);
                DrawScene3D(&car, &cc, curSlot, slots);
                DrawNightOverlay();
            }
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
            /* Bamboleo del HUD (peticion del admin). Muelle subamortiguado
             * en hud.c (HudBobStep): persigue G lateral/longitudinal + roll
             * + vaiven lento + respiracion de nitro; Hito 3 HUD vivo.
             * G-B: intensidad configurable (opciones, JUEGO) y baches
             * (heave vertical del coche). */
            {
                static HudBob s_hudBob;
                Vector2 off = { s_hudBob.px, s_hudBob.py };
                HudBobSetIntensity(OptionsGetHudBob());
                if (state == GAME_STATE_GAMEPLAY)
                    HudBobStep(&s_hudBob,
                               fabsf(car.t_vF) / 40.0f,
                               car.accelLocal.y / 9.81f,
                               car.accelLocal.x / 9.81f,
                               car.roll, car.sus_heaveV, car.nitroActive,
                               (float)GetTime(), dt, &off, NULL);
                Camera2D hc = { 0 };
                hc.target = (Vector2){ GetScreenWidth() * 0.5f,
                                       GetScreenHeight() * 0.5f };
                hc.offset = (Vector2){ GetScreenWidth() * 0.5f + off.x,
                                       GetScreenHeight() * 0.5f + off.y };
                hc.rotation = s_hudBob.pr * 57.2957795f;
                hc.zoom = 1.0f;
                BeginMode2D(hc);
            }
            DrawCarHUD(&car);
            DrawLapHud(&(LapHudInfo){
                .cur = s_lap.cur, .last = s_lap.last, .best = s_lap.best,
                .laps = s_lap.laps,
                .cp = { s_lap.cp[0] != 0, s_lap.cp[1] != 0, s_lap.cp[2] != 0 },
            });
            if (QrStoryRun()) DrawMoneyHud(SaveGetMoney());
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
                    if (state == GAME_STATE_GAMEPLAY) s_spMsgT -= dt;
                }
            }
            EndMode2D();
            EventosToastDraw();
            /* Hito 3: arbol de largada (por encima del HUD, centrado) */
            DrawArranqueHud();
            /* Hito 2: feedback del preset de camara (2 s, abajo izquierda,
               fuera del cluster y del minimapa) */
            if (s_camMsgT > 0.0f) {
                s_camMsgT -= dt;
                UIText(TextFormat("CAMARA: %s", ChaseCamPresetName(cc.preset)),
                       (int)(18 * UIGetScale()),
                       GetScreenHeight() - (int)(26 * UIGetScale()),
                       (int)(15 * UIGetScale()), Fade(UI_ACCENT, 0.9f));
            }
            TutorialDraw();
            /* A7: mientras dura un derrape activo el panel de resultados se
               oculta (su reloj se pausa: no pierde tiempo de lectura) y
               reaparece al terminar el derrape. Evita el solape con el HUD
               de derrape (mismas esquinas derechas del HUD).
               Tanda 0.1: los relojes del HUD NO decrementan en pausa. */
            if (s_results.clock > 0.0f && !car.drifting) {
                if (state == GAME_STATE_GAMEPLAY) s_results.clock -= dt;
                DrawResultsHud(&s_results);
            }
            /* Hito 9: aviso de puntuacion del campeonato (bajo el panel) */
            if (ChampMsg()) {
                ChampMsgTick(dt);
                UIText(ChampMsg(), (int)(16 * UIGetScale()),
                       GetScreenHeight() - (int)(46 * UIGetScale()),
                       (int)(15 * UIGetScale()), Fade(UI_ACCENT, 0.95f));
            }
            if (showHud) DrawTelemetry(&car, curSlot, slots, devMode);
            /* Hito 10: barras de cinematica (tapan el HUD: sin solapes
               con el cluster/uisnap mientras la camara es scripted). */
            if (CineActive()) {
                int bar = GetScreenHeight() / 9;
                DrawRectangle(0, 0, GetScreenWidth(), bar, BLACK);
                DrawRectangle(0, GetScreenHeight() - bar, GetScreenWidth(),
                              bar, BLACK);
            }
            if (state == GAME_STATE_PAUSE) {
                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
                DrawPauseState();
            }
        }

        if (VbEnabled())
            VbDraw((state == GAME_STATE_GAMEPLAY) ? VB_MODE_GAME
                                                  : VB_MODE_MENU);
        UITransitionDraw();

        /* T2 (queja): aviso de pieza sonando, visible en cualquier estado. */
        if (s_npMsgT > 0.0f && s_musicWhich != 0) {
            s_npMsgT -= dt;
            UIText(TextFormat("\xe2\x99\xaa %s",
                              OptionsMusicPieceName((s_musicPiece >= 0 &&
                                  s_musicPiece < MUSIC_PIECES - 1)
                                  ? s_musicPiece : MUSIC_PIECES - 1)),
                   (int)(18 * UIGetScale()),
                   GetScreenHeight() - (int)(26 * UIGetScale()),
                   (int)(15 * UIGetScale()), Fade(UI_ACCENT, 0.9f));
        }

        if (devMode) {
            DrawFPS(GetScreenWidth() - 70, 10);
            if (TrackIsJaponTrack()) {
                DrawText(JaponPerfLine(), 10, 30, 16, LIME);
                DrawText("F9 marca bug (bug_report.txt) | F10 vuelca lista", 10, 50, 14, LIME);
                DrawText(PortraitsMetricsLine(), 10, 70, 14, LIME);
                /* en carrera el minimapa ya lo dibuja DrawMinimap (hud.c):
                   no lo dupliquemos; fuera de carrera y con el panel de
                   resultados abierto lo pintamos aqui */
                if (state != GAME_STATE_GAMEPLAY || s_results.clock > 0.0f)
                    JaponDebugMinimapDraw(car.position);
            }
        }

        EndDrawing();
    }

    MusicUnload();
    SfxGameShutdown();
    RivalCarUnload();
    if (s_pauseSnap.texture.id != 0) UnloadRenderTexture(s_pauseSnap);
    ModelUnloadAll(slots);
    TrackUnload();
    JaponDebugUnload();
    DecorUnload();
    AudioSysShutdown();
    SavePersist();
    CloseWindow();
    return 0;
}
