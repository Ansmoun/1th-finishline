#ifndef ECONOMY_H
#define ECONOMY_H

#define ECONOMY_POSITIONS 8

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

#endif
