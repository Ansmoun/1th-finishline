#ifndef ECONOMY_H
#define ECONOMY_H

#define ECONOMY_POSITIONS 8

typedef struct {
    int base;
    int position;
    int positionPayout;
    int clean;
    int drift;
    int total;
} EconomyPayout;

void Economy_Add(int amount);
int  Economy_PayoutForPosition(int position);
int  Economy_LapBase(void);
int  Economy_CleanBonus(void);
int  Economy_DriftPerPoint(void);

void Economy_ResetLap(void);
void Economy_NoteWallHit(void);
void Economy_AddDrift(float points);
void Economy_OnLapComplete(float lapTime, int position);
float Economy_DriftPending(void);
/* Desglose del ultimo pago (U7: pantalla de resultados). */
void Economy_LastPayout(EconomyPayout *out);

#endif
