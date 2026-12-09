#ifndef EVENTOS_H
#define EVENTOS_H

#include "raylib.h"
#include <stdbool.h>

/*
 * H2: plantillas de eventos sandbox instanciables por datos
 * (assets/data/eventos.txt). Tipos: duelo (bate el tiempo de un
 * rival), tiempo (reto cronometrado), entrega (vuelta rapida con
 * carga), sprint (J4: punto-a-punto hasta "meta" en progreso 0..1,
 * se arma desde el navegador de EXTRAS), velocidad (H6: checkpoint
 * de velocidad, gate "meta" con "objetivo" en km/h, se arma) y
 * drift (H6: puntos de derrape en una vuelta, objetivo en puntos).
 * Los no-sprint se evaluan al completar vuelta en su pista y pagan
 * recompensa una sola vez ("ev:<id>" en el save).
 */

#define EVENTO_ID_MAX   48
#define EVENTO_DESC_MAX 128
#define EVENTO_MAX      24

typedef struct {
    char id[EVENTO_ID_MAX];
    char tipo[16];          /* duelo | tiempo | entrega */
    char pista[64];
    char desc[EVENTO_DESC_MAX];
    float objetivo;         /* segundos a batir */
    float rivalTime;        /* (duelo) tiempo del rival */
    char rivalName[48];
    int  recompensa;
    float meta;             /* (sprint) progreso de la meta, 0..1 */
    char req[EVENTO_ID_MAX]; /* (F1) id de otro evento: encadenamiento,
                                bloqueado hasta que ese este completado */
    bool done;
} EventoDef;

void EventosLoad(void);
int  EventosCount(void);
const EventoDef *EventosGet(int i);
bool EventosIsDone(const char *id);

/* F1: true si el requisito del evento esta cumplido (sin requisito o
 * con el evento requerido ya completado). Un evento bloqueado no se
 * evalua en los Notify ni se puede armar. */
bool EventosReqCumplido(const EventoDef *e);

/* H6: gate de velocidad del evento "velocidad" ARMADO de esa pista:
 * se completa al cruzar el progreso "meta" con velocidad >= objetivo.
 * Devuelve el evento completado (paga + toast) o NULL. */
const EventoDef *EventosNotifySpeed(const char *trackName, float progress,
                                    float kmh);

/* H6: puntos de derrape de la vuelta (tipo "drift"). Devuelve el
 * evento completado (paga + toast) o NULL. */
const EventoDef *EventosNotifyDrift(const char *trackName, float points);

/* Evalua al completar una vuelta; si completa un evento devuelve su
   def (para el toast) y NULL si no hay novedad. Los eventos tipo
   "duelo" se ignoran aqui: se completan con EventosNotifyDuel.
   "clean" = vuelta sin choques (la entrega lo exige). */
const EventoDef *EventosNotifyLap(const char *trackName, float lapTime, bool clean);

/* Veredicto del duelo real contra el rival de la pista: completa los
   eventos tipo "duelo" de esa pista al ganarlos (paga + toast). */
void EventosNotifyDuel(const char *trackName, bool won);

/* J4: evento sprint armado (se corre uno por carrera, se elige en
   EXTRAS). NULL si no hay ninguno. */
const EventoDef *EventosArmada(void);
void EventosArm(const char *id);
/* Carrera rapida: arma un evento sintetico por datos (no del catalogo). */
void EventosArmFree(const EventoDef *def);
void EventosDisarm(void);
/* A2 (#16): exclusion mutua de modos. true si el evento armado es un
   sprint de ESA pista: la carrera es SPRINT y excluye el duelo SP y el
   contrarreloj. Sin evento armado = carrera libre (duelo o crono). */
bool EventosSprintActivo(const char *trackName);
/* A5 (FEEDBACK P0): true si el evento armado es un drift de ESA pista:
   unico caso en el que el drift convierte puntos en dinero. */
bool EventosDriftActivo(const char *trackName);
/* Evalua el sprint armado al cruzar su meta: completa si bate el
   objetivo (paga + toast) y desarma en cualquier caso. */
const EventoDef *EventosNotifySprint(const char *trackName, float time);
/* J4: punto (y rumbo) de la meta del sprint armado, cacheado por
   evento. false si no hay sprint armado o no se pudo calcular. */
bool EventosSprintMeta(Vector3 *outPos, float *outYaw);

/* Toast de recompensa (4 s), dibujado por el HUD en carrera. */
void EventosToastDraw(void);

#endif
