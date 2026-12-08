#include "economy.h"
#include "save.h"

static const int kPositionPayout[ECONOMY_POSITIONS] = { 500, 300, 200, 150, 100, 80, 60, 40 };

static const float kDriftCreditsPerPoint = 2.0f;

static float s_driftPoints;
static bool  s_cleanLap;
static EconomyPayout s_lastPayout;

/* A5 (FEEDBACK P0): los puntos de drift solo se convierten en dinero en
   eventos de modo drift; el resto de modos los conserva como puntuacion. */
static bool s_driftPays = false;

/* A7 (#29): cadena de derrape. Tramos separados <=1 s encadenan y el
   multiplicador crece con el tiempo total de la cadena (x1 a x3 en 6 s). */
static float s_driftChainTime;
static float s_driftGap = 1e9f;
static int   s_driftChainSegs;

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

void Economy_SetDriftPaysMoney(bool on)
{
    s_driftPays = on;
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
    s_driftChainTime = 0.0f;
    s_driftGap = 1e9f;
    s_driftChainSegs = 0;
}

void Economy_DriftTick(bool drifting, float dt, float basePoints)
{
    if (drifting) {
        if (s_driftGap > 1.0f) {
            s_driftChainSegs++;
            s_driftChainTime = 0.0f;
        }
        s_driftGap = 0.0f;
        s_driftChainTime += dt;
        if (basePoints > 0.0f) Economy_AddDrift(basePoints * Economy_DriftMult());
    } else {
        s_driftGap += dt;
    }
}

float Economy_DriftMult(void)
{
    if (s_driftGap > 1.0f) return 1.0f;
    float t = s_driftChainTime;
    if (t > 6.0f) t = 6.0f;
    return 1.0f + t * (2.0f / 6.0f);
}

int Economy_DriftChainSegs(void)
{
    return s_driftGap > 1.0f ? 0 : s_driftChainSegs;
}

float Economy_DriftChainTime(void)
{
    return s_driftGap > 1.0f ? 0.0f : s_driftChainTime;
}

int Economy_DriftBanked(void)
{
    return (int)(s_driftPoints * kDriftCreditsPerPoint);
}

void Economy_LastPayout(EconomyPayout *out)
{
    if (out == 0) return;
    *out = s_lastPayout;
}

void Economy_NoteWallHit(void)
{
    s_cleanLap = false;
}

void Economy_AddDrift(float points)
{
    if (points <= 0.0f) return;
    /* H4: techo duro de puntos pendientes (antes solo bloqueaba cuando ya
       se habia pasado, y una adicion grande lo saltaba) */
    if (s_driftPoints + points > 5000.0f) {
        s_driftPoints = 5000.0f;
        return;
    }
    s_driftPoints += points;
}

float Economy_DriftPending(void)
{
    return s_driftPoints;
}

void Economy_OnLapComplete(float lapTime, int position)
{
    (void)lapTime;
    if (position < 1) position = 1;
    if (position > ECONOMY_POSITIONS) position = ECONOMY_POSITIONS;
    int posPay = Economy_PayoutForPosition(position);
    int clean = s_cleanLap ? Economy_CleanBonus() : 0;
    int drift = s_driftPays ? (int)(s_driftPoints * kDriftCreditsPerPoint) : 0;
    int total = Economy_LapBase() + posPay + clean + drift;
    s_lastPayout.base = Economy_LapBase();
    s_lastPayout.position = position;
    s_lastPayout.positionPayout = posPay;
    s_lastPayout.clean = clean;
    s_lastPayout.drift = drift;
    s_lastPayout.total = total;
    Economy_Add(total);
    Economy_ResetLap();
}
