#ifndef QRSETUP_H
#define QRSETUP_H

#include "common.h"
#include <stdbool.h>

/*
 * Carrera rapida en cascada (patron Ridge Racer/Forza Horizon, una
 * decision por pantalla): MODO -> PISTA -> CONDICIONES -> COCHE.
 * Los modos del catalogo (REFERENCIA-EVENTOS-PATRON.md sec.2.7) se
 * separan por QUE se mide; sprint/velocidad/drift arman un evento
 * sintetico por datos (EventosArmFree) y circuito/contrarreloj/SP-VS
 * reusan el modo J1 ("modo" 0/1) sin armar nada.
 */

typedef struct {
    const char *nombre;   /* etiqueta del selector */
    const char *desc;     /* que se mide (una linea) */
    const char *tipo;     /* tipo de evento a armar; NULL = no arma */
    int   modoOpt;        /* opcion J1 "modo": 0 duelo/carrera, 1 crono */
    float objetivo;       /* s (sprint), km/h (velocidad), puntos (drift) */
    float meta;           /* progreso 0..1 del gate/meta */
    int   recompensa;     /* $ del evento sintetico */
} QrModo;

const QrModo *QrModos(void);
int  QrModoCount(void);

/* Modo elegido en el selector (persistido en "qr_modo"). */
void QrSetModo(int idx);
int  QrGetModo(void);
/* true si el modo actual arma un evento sintetico al confirmar pista. */
bool QrArmaEvento(void);

/* Run de historia: los capitulos, la liga y el HUD de dinero solo
   progresan/muestran cuando la carrera sale del MODO HISTORIA; en
   carrera rapida (selector de modo, extras) el run es puro racing. */
void QrSetStoryRun(bool on);
bool QrStoryRun(void);

void UpdateModeSelectState(GameState *state);
void DrawModeSelectState(void);

void UpdateEventSetupState(GameState *state);
void DrawEventSetupState(void);

/* Al confirmar condiciones: persiste modo J1, arma el evento sintetico
   del modo (si aplica) y deja el save listo para SelectApplyRaceAmbience
   (que main.c ya aplica al arrancar carrera). */
void QrConfirmTrack(int trackIdx);

/* Condiciones (fila: 0 hora, 1 clima, 2 trafico) para que la seleccion
   de pista muestre la linea de ambiente sin duplicar tablas. */
const char *QrCondNombre(int fila, int i);
int  QrCondCount(int fila);

#endif
