#ifndef SELECT_H
#define SELECT_H

#include "common.h"
#include "model.h"

void UpdateTrackSelectState(GameState *state);
void DrawTrackSelectState(void);

/* F2: aplica hora/clima de la carrera rapida (opciones persistidas
 * hora_sel/clima_sel) via la API de japon.h. Llamar al arrancar carrera. */
void SelectApplyRaceAmbience(void);

/* Hito 6 (BRAVO): acceso de solo lectura a las tarjetas del selector.
 * El mapeo tarjeta i <-> pista i (kTracks de track.c) es por posicion. */
int SelectTrackCardCount(void);
const char *SelectTrackCardName(int idx);
const char *SelectTrackCardThumb(int idx);
/* Fija la tarjeta enfocada y centra el carrete en ella (para QA/capturas). */
void SelectTrackCardFocus(int idx);
/* Gancho de test (solo lectura): escribe en out[] los indices de tarjeta
 * visibles en el carrusel, en orden; devuelve cuantos caben. Las secciones
 * de depuracion japonesas (4..9) estan ocultas salvo SHAKOTAN_SECCIONES. */
int SelectVisibleCards(int *out, int max);

void UpdateCarSelectState(GameState *state, ModelSlot *slots, int *curSlot, float dt);
void DrawCarSelectScene(const ModelSlot *slots, int curSlot);
void DrawCarSelectOverlay(int curSlot, const ModelSlot *slots);

#endif
