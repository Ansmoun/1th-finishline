#ifndef HUD_H
#define HUD_H

#include "car.h"
#include <stdbool.h>

typedef struct {
    float cur;
    float last;
    float best;
    int   laps;
    bool  cp[3];
} LapHudInfo;

void DrawCarHUD(const Car *car);
void DrawTrackStrip(void);
void DrawLapHud(const LapHudInfo *info);
void DrawMoneyHud(int money);

#endif
