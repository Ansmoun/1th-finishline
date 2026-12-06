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
void DrawTrackStrip(void);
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
/* P6: banner con el reto del rival al arrancar un duelo (frase "reto"
   de rivales.txt); se dibuja arriba-centro y se apaga solo (6.5 s). */
void HudRivalBanner(const char *nombre, const char *frase);
void DrawRivalBanner(float dt);

#endif
