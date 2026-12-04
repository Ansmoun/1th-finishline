#include "economy.h"
#include "save.h"

static const int kPositionPayout[ECONOMY_POSITIONS] = { 500, 300, 200, 150, 100, 80, 60, 40 };

static const float kDriftCreditsPerPoint = 2.0f;

static float s_driftPoints;
static bool  s_cleanLap;

void Economy_Add(int amount)
{
    if (amount <= 0) return;
    SaveAddMoney(amount);
}

int Economy_LapBase(void)
{
    return 100;
}

int Economy_CleanBonus(void)
{
    return 50;
}

int Economy_DriftPerPoint(void)
{
    return (int)kDriftCreditsPerPoint;
}

int Economy_PayoutForPosition(int position)
{
    if (position < 1) position = 1;
    if (position > ECONOMY_POSITIONS) position = ECONOMY_POSITIONS;
    return kPositionPayout[position - 1];
}

void Economy_ResetLap(void)
{
    s_driftPoints = 0.0f;
    s_cleanLap = true;
}

void Economy_NoteWallHit(void)
{
    s_cleanLap = false;
}

void Economy_AddDrift(float points)
{
    if (points <= 0.0f) return;
    if (s_driftPoints > 5000.0f) return;
    s_driftPoints += points;
}

float Economy_DriftPending(void)
{
    return s_driftPoints;
}

void Economy_OnLapComplete(float lapTime, int position)
{
    (void)lapTime;
    int total = Economy_LapBase() + Economy_PayoutForPosition(position);
    if (s_cleanLap) total += Economy_CleanBonus();
    total += (int)(s_driftPoints * kDriftCreditsPerPoint);
    Economy_Add(total);
    Economy_ResetLap();
}
