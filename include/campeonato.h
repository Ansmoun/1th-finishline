/* Hito 9: campeonato por puntos. Capa sobre la liga de duelos (J6):
 * las fechas son las pistas CON rival del catalogo (rivales.txt);
 * cada duelo real puntu por puesto (1o=10, 2o=6, 3o=4, resto=2) y la
 * clasificacion persiste en el save (opciones champ:*). Premio final
 * al completar todas las fechas (una sola vez). */
#ifndef CAMPEONATO_H
#define CAMPEONATO_H

#include <stdbool.h>

void ChampLoad(void);
int  ChampFechaCount(void);
/* Puntos del puesto (1-indexed). */
int  ChampPointsForPos(int pos);
/* Registra el resultado del duelo real en esa pista. Devuelve true si
 * la fecha era del campeonato y se puntuo. */
bool ChampNotifyDuel(const char *trackName, int pos);
/* Clasificacion persistente. */
int  ChampFechaPoints(int fecha);
bool ChampFechaDone(int fecha);
int  ChampTotal(void);
int  ChampDoneCount(void);
bool ChampFinished(void);
/* Premio final una sola vez: 3000 + 40*total. Devuelve el premio (0 si
 * ya cobrado o sin terminar). */
int  ChampMaybePrize(void);
/* Mensaje de la ultima fecha puntuada (para el HUD), 0 si no hay. */
const char *ChampMsg(void);
void ChampMsgTick(float dt);

/* Solo tests: borra el estado (opciones champ:* del save). */
void ChampResetForTest(void);

#endif
