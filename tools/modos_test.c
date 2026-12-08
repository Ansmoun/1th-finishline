/* Test A2 (#16): exclusion mutua de modos de carrera. Un solo modo por
   carrera: el sprint armado dicta el modo en su pista (EventosSprintActivo,
   que main.c usa para arrancar sin rival SP); sin evento = carrera libre. */
#include "eventos.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void) {
    EventosLoad();
    Check("catalogo de eventos cargado", EventosCount() > 0);
    Check("sin evento armado: carrera libre (sin sprint)", !EventosSprintActivo("alpina1"));

    /* Armar un sprint: dicta el modo en SU pista. */
    const EventoDef *ev = NULL;
    for (int i = 0; i < EventosCount(); i++) {
        if (strcmp(EventosGet(i)->tipo, "sprint") == 0) { ev = EventosGet(i); break; }
    }
    if (ev == NULL) {
        printf("FAIL: no hay sprint en el catalogo\n");
        return 1;
    }
    EventosArm(ev->id);
    Check("sprint armado: activo en su pista", EventosSprintActivo(ev->pista));
    Check("sprint armado: NO activo en otra pista", !EventosSprintActivo("pista_que_no_existe"));

    /* El armado solo admite sprints (un duelo/tiempo/entrega no se arma). */
    const EventoDef *noSprint = NULL;
    for (int i = 0; i < EventosCount(); i++) {
        if (strcmp(EventosGet(i)->tipo, "sprint") != 0) { noSprint = EventosGet(i); break; }
    }
    if (noSprint != NULL) {
        EventosArm(noSprint->id);
        Check("evento no-sprint no se arma", EventosArmada() == NULL);
        Check("evento no-sprint: sin sprint activo", !EventosSprintActivo(noSprint->pista));
    }

    /* Desarmar: vuelta a carrera libre. */
    EventosArm(ev->id);
    EventosDisarm();
    Check("desarmado: carrera libre en todas las pistas", !EventosSprintActivo(ev->pista));

    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails != 0;
}
