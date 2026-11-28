#include "hud.h"
#include "track.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

static const float gearMaxSpeeds[5] = { 11.0f, 20.0f, 30.0f, 41.0f, 56.0f };

void DrawCarHUD(const Car *car) {
    if (car == NULL) return;

    int speedKmh = (int)(fabsf(car->t_vF) * 3.6f);
    int hudX = GetScreenWidth() - 230;
    int hudY = GetScreenHeight() - 150;

    DrawRectangle(hudX, hudY, 210, 130, Fade(BLACK, 0.65f));
    DrawRectangleLines(hudX, hudY, 210, 130, DARKGRAY);

    char gearStr[2] = "N";
    int gear = 0;
    float rpm = 900.0f;
    if (car->t_vF < -0.1f) {
        gearStr[0] = 'R';
        rpm = 900.0f + 6600.0f * (fabsf(car->t_vF) / 12.0f);
    } else if (fabsf(car->t_vF) < 0.1f) {
        gearStr[0] = 'N';
    } else {
        while (gear < 4 && car->t_vF > gearMaxSpeeds[gear]) gear++;
        float lo = (gear == 0) ? 0.0f : gearMaxSpeeds[gear - 1];
        float span = gearMaxSpeeds[gear] - lo;
        rpm = 900.0f + 6600.0f * ((car->t_vF - lo) / span);
        gearStr[0] = (char)('1' + gear);
    }
    if (rpm > 7500.0f) rpm = 7500.0f;
    if (rpm < 900.0f) rpm = 900.0f;

    DrawText(gearStr, hudX + 22, hudY + 22, 52, BLACK);
    DrawText(gearStr, hudX + 20, hudY + 20, 52, ORANGE);
    DrawText(TextFormat("%03d", speedKmh), hudX + 85, hudY + 25, 38, RAYWHITE);
    DrawText("km/h", hudX + 160, hudY + 45, 12, LIGHTGRAY);

    int barWidth = 170;
    int barHeight = 10;
    int barX = hudX + 20;
    int barY = hudY + 85;
    DrawRectangle(barX, barY, barWidth, barHeight, GRAY);

    float rpmRatio = rpm / 7500.0f;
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
    DrawText(TextFormat("RPM: %d", (int)rpm), barX, barY + 16, 11, LIGHTGRAY);

    if (car->drifting && (((int)(GetTime() * 5.0f)) % 2) == 0) {
        DrawRectangle(hudX, hudY - 28, 210, 22, RED);
        DrawText("DRIFT", hudX + 82, hudY - 24, 12, RAYWHITE);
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
    DrawText(TextFormat("NITRO %3.0f%%%s", car->nitro, nlabel),
             (int)nb.x + 12, (int)nb.y + 5, 16, RAYWHITE);
}

void DrawTrackStrip(void) {
    Rectangle ctrl = { 10.0f, 10.0f, 940.0f, 32.0f };
    DrawRectangleRec(ctrl, (Color){ 0, 0, 0, 160 });
    DrawRectangleLinesEx(ctrl, 1.0f, RAYWHITE);
    DrawText("W/S A/D ESPACIO-f.mano SHIFT-nitro  R-reset  F1-telemetria  ESC-pausa  TAB-modelo  1/2/3-pista  PG-UP/DN escala  HOME/END altura  INS/DEL giro",
             18, 17, 15, YELLOW);
    DrawText(TextFormat("PISTA %d/%d: %s", TrackCurrent() + 1, TrackCount(), TrackName(TrackCurrent())),
             18, 46, 16, GREEN);
}
