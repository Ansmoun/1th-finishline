#ifndef ECONOMY_H
#define ECONOMY_H

#include <stdbool.h>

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
/* A5 (FEEDBACK P0): el drift NO paga dinero fuera del modo drift. Por
   defecto false; solo el evento armado tipo drift lo activa al arrancar
   la carrera. Los puntos siguen acumulandose como puntuacion siempre. */
void Economy_SetDriftPaysMoney(bool on);

void Economy_ResetLap(void);
void Economy_NoteWallHit(void);
void Economy_AddDrift(float points);
void Economy_OnLapComplete(float lapTime, int position);
float Economy_DriftPending(void);
/* A7 (#29): cadena de derrape visible en el HUD. DriftTick alimenta la
   cadena desde el bucle (derrapes separados <=1 s encadenan) y aplica el
   multiplicador x1..x3 al ritmo de puntos. Banco = creditos que entran al
   liquidarse la vuelta. */
void  Economy_DriftTick(bool drifting, float dt, float basePoints);
float Economy_DriftMult(void);
int   Economy_DriftChainSegs(void);
float Economy_DriftChainTime(void);
int   Economy_DriftBanked(void);
/* Desglose del ultimo pago (U7: pantalla de resultados). */
void Economy_LastPayout(EconomyPayout *out);

#endif
