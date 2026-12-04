#include "hud.h"
#include "ui_core.h"
#include "track.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stddef.h>

static void FmtTime(char *buf, size_t cap, float t)
{
    if (t <= 0.0f || t >= 359999.0f) {
        snprintf(buf, cap, "--:--.--");
        return;
    }
    int min = (int)(t / 60.0f);
    float sec = t - 60.0f * min;
    snprintf(buf, cap, "%d:%05.2f", min, sec);
}

void DrawMoneyHud(int money)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "$ %d", money);
    int x = 10, y = 8;
    DrawRectangle(x - 6, y - 4, (int)MeasureText(buf, 24) + 16, 32,
                  (Color){ 0, 0, 0, 170 });
    DrawText(buf, x, y, 24, GOLD);
}

void DrawLapHud(const LapHudInfo *info)
{
    if (info == NULL) return;

    char cur[16], last[16], best[16];
    FmtTime(cur, sizeof(cur), info->cur);
    FmtTime(last, sizeof(last), info->last);
    FmtTime(best, sizeof(best), info->best);

    int w = 250;
    int x = (GetScreenWidth() - w) / 2;
    int y = 8;
    Rectangle p = { (float)x, (float)y, (float)w, 78.0f };
    DrawRectangleRec(p, (Color){ 0, 0, 0, 170 });
    DrawRectangleLinesEx(p, 1.0f, RAYWHITE);

    UIText(TextFormat("VUELTA %d", info->laps + 1), x + 12, y + 8, 16, LIGHTGRAY);
    UIText(cur, x + w - 118, y + 6, 20, RAYWHITE);

    UIText(TextFormat("ULTIMA %s", last), x + 12, y + 30, 15, LIGHTGRAY);
    UIText(TextFormat("MEJOR  %s", best), x + 12, y + 48, 15, GOLD);

    for (int k = 0; k < 3; k++) {
        Rectangle c = { (float)(x + w - 92 + k * 26), (float)(y + 32), 20.0f, 20.0f };
        DrawRectangleRec(c, info->cp[k] ? GREEN : (Color){ 40, 40, 40, 255 });
        DrawRectangleLinesEx(c, 1.0f, RAYWHITE);
        UIText(TextFormat("%d", k + 1), (int)c.x + 7, (int)c.y + 4, 13,
                info->cp[k] ? BLACK : GRAY);
    }
    UIText("CP", x + w - 118, y + 36, 13, LIGHTGRAY);
}

static Texture2D SpeedoTex(void)
{
    static Texture2D tex = { 0 };
    static bool tried = false;
    if (!tried) {
        tried = true;
        if (FileExists("assets/hud/speedometer.png"))
            tex = LoadTexture("assets/hud/speedometer.png");
    }
    return tex;
}

void DrawCarHUD(const Car *car) {
    if (car == NULL) return;

    int speedKmh = (int)(fabsf(car->t_vF) * 3.6f);
    int hudX = GetScreenWidth() - 230;
    int hudY = GetScreenHeight() - 150;

    Texture2D speedo = SpeedoTex();
    if (speedo.id != 0) {
        int gs = 150;
        int gx = hudX - gs - 14;
        int gy = GetScreenHeight() - gs - 12;
        Rectangle src = { 0, 0, (float)speedo.width, (float)speedo.height };
        Rectangle dst = { (float)gx, (float)gy, (float)gs, (float)gs };
        Vector2 org = { 0, 0 };
        DrawTexturePro(speedo, src, dst, org, 0.0f, WHITE);

        float frac = (float)speedKmh / 240.0f;
        if (frac > 1.0f) frac = 1.0f;
        float ang = (135.0f + 270.0f * frac) * DEG2RAD;
        float cx = (float)gx + gs * 0.5f;
        float cy = (float)gy + gs * 0.5f;
        Vector2 tip = { cx + cosf(ang) * gs * 0.36f, cy + sinf(ang) * gs * 0.36f };
        DrawLineEx((Vector2){ cx, cy }, tip, 5.0f, RED);
        DrawCircleV((Vector2){ cx, cy }, 6.0f, ORANGE);
        UIText(TextFormat("%d", speedKmh), gx + gs / 2 - UIMeasureText(TextFormat("%d", speedKmh), 26) / 2,
               gy + gs - 40, 26, RAYWHITE);
        const char *k = "km/h";
        UIText(k, gx + gs / 2 - UIMeasureText(k, 13) / 2, gy + gs - 12, 13, LIGHTGRAY);
    }

    DrawRectangle(hudX, hudY, 210, 130, Fade(BLACK, 0.65f));
    DrawRectangleLines(hudX, hudY, 210, 130, DARKGRAY);

    char gearStr[2] = "N";
    float rpm = car->rpm;
    if (car->t_vF < -0.1f) {
        gearStr[0] = 'R';
    } else {
        int gear = car->gear;
        if (gear < 1) gear = 1;
        if (gear > car->spec.gearCount) gear = car->spec.gearCount;
        gearStr[0] = (char)('1' + gear - 1);
    }

    UIText(gearStr, hudX + 22, hudY + 22, 52, BLACK);
    UIText(gearStr, hudX + 20, hudY + 20, 52, ORANGE);
    UIText(TextFormat("%03d", speedKmh), hudX + 85, hudY + 25, 38, RAYWHITE);
    UIText("km/h", hudX + 160, hudY + 45, 12, LIGHTGRAY);

    int barWidth = 170;
    int barHeight = 10;
    int barX = hudX + 20;
    int barY = hudY + 85;
    DrawRectangle(barX, barY, barWidth, barHeight, GRAY);

    float rpmRatio = rpm / car->spec.redline;
    if (rpmRatio > 1.0f) rpmRatio = 1.0f;
    if (rpmRatio < 0.0f) rpmRatio = 0.0f;
    int filledWidth = (int)(barWidth * rpmRatio);

    Color rpmColor = GREEN;
    if (rpmRatio > 0.85f) {
        rpmColor = RED;
    } else if (rpmRatio > 0.65f) {
        rpmColor = GOLD;
    }

    DrawRectangle(barX, barY, filledWidth, barHeight, rpmColor);
    DrawRectangleLines(barX, barY, barWidth, barHeight, LIGHTGRAY);
    UIText(TextFormat("RPM: %d", (int)rpm), barX, barY + 16, 11, LIGHTGRAY);

    if (car->drifting && (((int)(GetTime() * 5.0f)) % 2) == 0) {
        DrawRectangle(hudX, hudY - 28, 210, 22, RED);
        UIText("DRIFT", hudX + 82, hudY - 24, 12, RAYWHITE);
    }

    Rectangle nb = { 10.0f, (float)GetScreenHeight() - 34.0f, 340.0f, 26.0f };
    DrawRectangleRec(nb, (Color){ 0, 0, 0, 190 });
    DrawRectangleLinesEx(nb, 1.0f, RAYWHITE);
    float frac = car->nitro / 100.0f;
    if (frac < 0.0f) frac = 0.0f;
    Color ncol = car->nitroActive ? SKYBLUE : (frac > 0.25f ? ORANGE : RED);
    Rectangle fill = { nb.x + 3.0f, nb.y + 3.0f, (nb.width - 6.0f) * frac, nb.height - 6.0f };
    if (fill.width < 0.0f) fill.width = 0.0f;
    DrawRectangleRec(fill, ncol);
    const char *nlabel = car->nitroActive ? "  [ACTIVO]"
                       : (car->nitro <= 0.5f ? "  [VACIA]" : "");
    UIText(TextFormat("NITRO %3.0f%%%s", car->nitro, nlabel),
             (int)nb.x + 12, (int)nb.y + 5, 16, RAYWHITE);
}

void DrawTrackStrip(void) {
    Rectangle ctrl = { 10.0f, 10.0f, 940.0f, 32.0f };
    DrawRectangleRec(ctrl, (Color){ 0, 0, 0, 160 });
    DrawRectangleLinesEx(ctrl, 1.0f, RAYWHITE);
    UIText("W/S A/D ESPACIO-f.mano SHIFT-nitro  R-reset  F1-telemetria  ESC-pausa  TAB-modelo  C-color  1-9 pista  PG-UP/DN escala  HOME/END altura  INS/DEL giro",
             18, 17, 15, YELLOW);
    UIText(TextFormat("PISTA %d/%d: %s", TrackCurrent() + 1, TrackCount(), TrackName(TrackCurrent())),
             18, 46, 16, GREEN);
}
