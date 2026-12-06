#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdbool.h>

/*
 * H2: plantillas de eventos sandbox instanciables por datos
 * (assets/data/eventos.txt). Tipos: duelo (bate el tiempo de un
 * rival), tiempo (reto cronometrado), entrega (vuelta rapida con
 * carga). Todos se evaluan al completar vuelta en su pista y pagan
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
    bool done;
} EventoDef;

void EventosLoad(void);
int  EventosCount(void);
const EventoDef *EventosGet(int i);
bool EventosIsDone(const char *id);

/* Evalua al completar una vuelta; si completa un evento devuelve su
   def (para el toast) y NULL si no hay novedad. Los eventos tipo
   "duelo" se ignoran aqui: se completan con EventosNotifyDuel. */
const EventoDef *EventosNotifyLap(const char *trackName, float lapTime);

/* Veredicto del duelo real contra el rival de la pista: completa los
   eventos tipo "duelo" de esa pista al ganarlos (paga + toast). */
void EventosNotifyDuel(const char *trackName, bool won);

/* Toast de recompensa (4 s), dibujado por el HUD en carrera. */
void EventosToastDraw(void);

#endif
