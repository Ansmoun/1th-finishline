#include "race.h"

#include "input.h"
#include "track.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define LC_GREEN_MIN   0.70f
#define LC_GREEN_MAX   0.92f
#define LC_REV_RATE    0.85f
#define LC_REV_DROP    3.0f
#define LC_LIGHT_STEP  0.8f
#define LC_LIGHTS_DONE 2.4f
#define LC_GO_IMPULSE      13.0f
#define LC_GO_IMPULSE_SPIN  6.0f
#define LC_GO_GRIP_BONUS   1.35f
#define LC_GO_GRIP_SPIN    0.45f

static char s_msg[64];
static unsigned int s_rng = 0xC0FFEEu;

static const char *FormatLapTime(float t)
{
    static char buf[32];
    if (t < 0.0f) return "--:--.--";
    int m = (int)(t / 60.0f);
    float s = t - 60.0f * (float)m;
    snprintf(buf, sizeof(buf), "%d:%05.2f", m, s);
    return buf;
}

void RaceReset(Race *r, Car *c)
{
    r->phase = RACE_GRID;
    r->phaseTime = 0.0f;
    r->lightsOn = 0;
    r->goHold = 0.0f;
    r->rev = 0.0f;
    r->clock = 0.0f;
    r->lapStart = 0.0f;
    r->lastLap = -1.0f;
    r->bestLap = -1.0f;
    r->laps = 0;
    r->prevProg = TrackProgressAt(c->position.x, c->position.z);
    r->launchGripTimer = 0.0f;
    r->launchGripMul = 1.0f;
    r->message = NULL;
    r->messageTimer = 0.0f;
    c->launchLock = true;
    c->launchGripTimer = 0.0f;
    c->launchGripMul = 1.0f;
}

static void RaceGo(Race *r, Car *c)
{
    float rev = r->rev;
    float speed = 2.0f;

    if (rev >= LC_GREEN_MIN && rev <= LC_GREEN_MAX) {
        speed = LC_GO_IMPULSE;
        r->launchGripMul = LC_GO_GRIP_BONUS;
        r->launchGripTimer = 1.0f;
        snprintf(s_msg, sizeof(s_msg), "ARRANCADA PERFECTA");
    } else if (rev > LC_GREEN_MAX) {
        speed = LC_GO_IMPULSE_SPIN;
        r->launchGripMul = LC_GO_GRIP_SPIN;
        r->launchGripTimer = 1.4f;
        snprintf(s_msg, sizeof(s_msg), "WHEELSPIN");
    } else {
        speed = 2.0f;
        r->launchGripMul = 1.0f;
        r->launchGripTimer = 0.0f;
        snprintf(s_msg, sizeof(s_msg), "SALIDA TARDIA");
    }
    r->message = s_msg;
    r->messageTimer = 1.4f;

    Vector3 f = CarForward(c);
    c->velocity.x = f.x * speed;
    c->velocity.z = f.z * speed;
    c->velocity.y = 0.0f;
    c->launchLock = false;
    c->launchGripMul = r->launchGripMul;
    c->launchGripTimer = r->launchGripTimer;

    r->phase = RACE_RUNNING;
    r->phaseTime = 0.0f;
    r->clock = 0.0f;
    r->lapStart = 0.0f;
    r->prevProg = TrackProgressAt(c->position.x, c->position.z);
}

void RaceUpdate(Race *r, Car *c, float dt)
{
    r->phaseTime += dt;
    if (r->messageTimer > 0.0f) r->messageTimer -= dt;

    if (r->phase == RACE_GRID) {
        if (r->phaseTime >= 0.6f) {
            r->phase = RACE_COUNTDOWN;
            r->phaseTime = 0.0f;
            s_rng = s_rng * 1664525u + 1013904223u;
            r->goHold = 0.2f + (float)(s_rng >> 8) / 16777216.0f * 0.8f;
        }
        return;
    }

    if (r->phase == RACE_COUNTDOWN) {
        r->lightsOn = 1 + (int)(r->phaseTime / LC_LIGHT_STEP);
        if (r->lightsOn > 3) r->lightsOn = 3;
        if (IsActionDown(INPUT_ACCELERATE)) r->rev += LC_REV_RATE * dt;
        else r->rev -= LC_REV_DROP * dt;
        if (r->rev < 0.0f) r->rev = 0.0f;
        if (r->rev > 1.0f) r->rev = 1.0f;
        if (r->phaseTime >= LC_LIGHTS_DONE + r->goHold) RaceGo(r, c);
        return;
    }

    r->clock += dt;
    int count = TrackSampleCount();
    if (count > 0) {
        float s = TrackProgressAt(c->position.x, c->position.z);
        if (r->prevProg - s > (float)count * 0.5f) {
            float lap = r->clock - r->lapStart;
            r->lastLap = lap;
            if (r->bestLap < 0.0f || lap < r->bestLap) r->bestLap = lap;
            r->laps++;
            r->lapStart = r->clock;
            snprintf(s_msg, sizeof(s_msg), "VUELTA %d - %s", r->laps, FormatLapTime(lap));
            r->message = s_msg;
            r->messageTimer = 2.0f;
        }
        r->prevProg = s;
    }
}

void RaceDraw(const Race *r)
{
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    if (r->phase == RACE_GRID) {
        const char *txt = "PARRILLA - pisá el gas para subir RPM";
        DrawText(txt, sw / 2 - 150, 70, 20, GOLD);
        return;
    }

    if (r->phase == RACE_COUNTDOWN) {
        for (int i = 0; i < 3; i++) {
            int cx = sw / 2 - 70 + i * 70, cy = 95;
            bool on = i < r->lightsOn;
            DrawCircle(cx, cy, 22.0f, on ? (Color){ 210, 30, 30, 255 } : (Color){ 70, 25, 25, 255 });
            DrawCircleLines(cx, cy, 22.0f, BLACK);
        }

        int bw = 320, bh = 20;
        int bx = sw / 2 - bw / 2, by = sh - 64;
        DrawRectangle(bx, by, bw, bh, (Color){ 0, 0, 0, 190 });
        int fw = (int)(bw * r->rev);
        Color fill = (r->rev >= LC_GREEN_MIN && r->rev <= LC_GREEN_MAX) ? LIME
                   : (r->rev > LC_GREEN_MAX) ? RED : GRAY;
        if (fw > 0) DrawRectangle(bx, by, fw, bh, fill);
        int gx = bx + (int)(bw * LC_GREEN_MIN), gw = (int)(bw * (LC_GREEN_MAX - LC_GREEN_MIN));
        int rx = bx + (int)(bw * LC_GREEN_MAX);
        DrawRectangleLines(gx, by, gw, bh, GREEN);
        DrawRectangleLines(rx, by, bx + bw - rx, bh, RED);
        DrawText("RPM - banda verde al GO = arrancada perfecta",
                 bx, by - 22, 15, LIGHTGRAY);
        return;
    }

    if (r->phaseTime < 1.0f) {
        unsigned char a = (unsigned char)(255.0f * (1.0f - r->phaseTime));
        DrawText("GO!", sw / 2 - 55, sh / 2 - 60, 60, (Color){ 255, 215, 0, a });
    }

    if (r->messageTimer > 0.0f && r->message) {
        unsigned char a = (unsigned char)(255.0f * fminf(1.0f, r->messageTimer / 0.4f));
        int tw = MeasureText(r->message, 30);
        DrawText(r->message, sw / 2 - tw / 2, 160, 30, (Color){ 255, 215, 0, a });
    }

    int pw = 220, px = sw - pw - 10, py = 70;
    DrawRectangle(px, py, pw, 96, (Color){ 0, 0, 0, 160 });
    DrawRectangleLines(px, py, pw, 96, RAYWHITE);
    DrawText(TextFormat("VUELTA %d", r->laps + 1), px + 12, py + 6, 18, GOLD);
    DrawText(FormatLapTime(r->clock - r->lapStart), px + 12, py + 28, 26, RAYWHITE);
    DrawText(TextFormat("ULT  %s", FormatLapTime(r->lastLap)), px + 12, py + 60, 14, LIGHTGRAY);
    DrawText(TextFormat("MEJOR %s", FormatLapTime(r->bestLap)), px + 12, py + 78, 14, (Color){ 130, 220, 130, 255 });
}
