#ifndef RACE_H
#define RACE_H

#include "raylib.h"
#include "car.h"

typedef enum RacePhase {
    RACE_GRID,
    RACE_COUNTDOWN,
    RACE_RUNNING
} RacePhase;

typedef struct Race {
    RacePhase phase;
    float phaseTime;
    int   lightsOn;
    float goHold;
    float rev;
    float clock;
    float lapStart;
    float lastLap;
    float bestLap;
    int   laps;
    float prevProg;
    float launchGripTimer;
    float launchGripMul;
    float messageTimer;
    const char *message;
} Race;

void RaceReset(Race *r, Car *c);
void RaceUpdate(Race *r, Car *c, float dt);
void RaceDraw(const Race *r);

#endif
