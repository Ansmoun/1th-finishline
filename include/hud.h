#ifndef HUD_H
#define HUD_H

#include "car.h"
#include "economy.h"
#include <stdbool.h>

typedef struct {
    float cur;
    float last;
    float best;
    int   laps;
    bool  cp[3];
} LapHudInfo;

/* U7: datos del panel de resultados al completar una vuelta. */
typedef struct {
    float time;
    float best;
    bool  isRecord;
    float deltaBest;    /* U7: +X.XX sobre el mejor previo (0 = record) */
    float rivalTime;    /* P6: vuelta del rival en el duelo (0 = n/d) */
    EconomyPayout pay;
    bool  clean;
    float driftPoints;
    float clock;
    char  rivalName[48];
    char  rivalFrase[128];
    char  rivalRetrato[96];   /* P6: vrm del rival para el panel */
    bool  beatRival;   /* duelo: el jugador llego antes que el rival */
    bool  sprint;      /* J4: linea de sprint, no de vuelta */
    float objetivo;    /* sprint: tiempo objetivo del evento (0 = n/d) */
    int   evReward;    /* sprint: recompensa del evento (0 = sin premio) */
    bool  evWon;       /* sprint: objetivo batido */
} ResultsInfo;

void DrawCarHUD(const Car *car);
/* J3: batalla TXR - SP del jugador y del rival (0..100), seteado por
   main cada frame y dibujado como dos barras centrales en duelo. */
void HudSetSp(float player, float rival);
void DrawDuelSpHud(void);
void DrawLapHud(const LapHudInfo *info);
void DrawMoneyHud(int money);
void DrawMinimap(const Vector3 *player, float playerYaw);
void DrawRivalHud(const Vector3 *player);
/* Pulido del bucle: objetivo del evento armado siempre visible en carrera
   (sprint: progreso en vivo hacia la meta). */
void DrawEventGoalHud(const Vector3 *player);
/* J3: aviso instantaneo al romperse una SP (won = la del rival);
   t = segundos restantes (fundidos de 0.5 s). */
void DrawSpFlashHud(bool won, float t);
void DrawResultsHud(const ResultsInfo *info);
/* Hito 3: arbol de largada y veredicto (solo en carrera, fase != OFF). */
void DrawArranqueHud(void);

/* Hito 3 (HUD vivo): muelle subamortiguado del HUD (spring-lag colgado
 * del movimiento del coche). SUTIL por CONTRATO-UI: offset acotado y
 * rotacion acotada, nada que impida leer el HUD. */
typedef struct {
    float px, vx;    /* eje X (persigue -G lateral)   */
    float py, vy;    /* eje Y (persigue G long + vaiven + nitro) */
    float pr, vr;    /* rotacion (roll - G lateral)   */
} HudBob;

void  HudBobReset(HudBob *b);
/* G-B: intensidad global configurable (0 = fijo, 1 = default, >1 exagera;
 * se acota a 0..1.5 por CONTRATO-UI). La lee main desde opciones. */
void  HudBobSetIntensity(float k);
float HudBobGetIntensity(void);
/* Avanza el muelle dt segundos; devuelve offset (px) y rotacion (rad).
 * vNorm = |v|/40 (0..1): todo se desvanece parado. nitro = respiracion.
 * heaveV = velocidad vertical del coche (m/s, car.sus_heaveV): baches. */
void  HudBobStep(HudBob *b, float vNorm, float latG, float longG,
                 float roll, float heaveV, bool nitro, float t, float dt,
                 Vector2 *outOff, float *outRot);
/* Acotacion verificable (para el test y la sonda). */
#define HUD_BOB_MAX_OFF  14.0f   /* px de offset maximo por eje      */
#define HUD_BOB_MAX_ROT  0.09f   /* rad de rotacion maxima           */

#endif
