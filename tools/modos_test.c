/* Test A2 (#16): exclusion mutua de modos de carrera. Un solo modo por
   carrera: el sprint armado dicta el modo en su pista (EventosSprintActivo,
   que main.c usa para arrancar sin rival SP); sin evento = carrera libre.
   H6: checkpoint de velocidad (gate armado) y drift (puntos por vuelta). */
#include "eventos.h"
#include "save.h"
#include <stdio.h>
#include <string.h>

extern void SaveResetForTest(void);

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void) {
    remove("build/save.ini");
    SaveResetForTest();
    SaveInit();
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

    /* H6: checkpoint de velocidad - el gate se ARMA y se cruza en vivo. */
    const EventoDef *vel = NULL;
    for (int i = 0; i < EventosCount(); i++) {
        if (strcmp(EventosGet(i)->tipo, "velocidad") == 0) { vel = EventosGet(i); break; }
    }
    if (vel != NULL) {
        EventosArm(vel->id);
        Check("velocidad armada", EventosArmada() != NULL
              && strcmp(EventosArmada()->tipo, "velocidad") == 0);
        Check("gate antes de meta: no completa",
              EventosNotifySpeed(vel->pista, vel->meta * 0.5f, 999.0f) == NULL);
        Check("gate en meta sin velocidad: no completa",
              EventosNotifySpeed(vel->pista, vel->meta, vel->objetivo - 1.0f) == NULL);
        Check("gate en otra pista: no completa",
              EventosNotifySpeed("pista_que_no_existe", vel->meta, 999.0f) == NULL);
        const EventoDef *ok = EventosNotifySpeed(vel->pista, vel->meta,
                                                 vel->objetivo + 5.0f);
        Check("gate cruzado con velocidad: completa", ok != NULL);
        Check("checkpoint pagado una sola vez",
              EventosNotifySpeed(vel->pista, vel->meta, 999.0f) == NULL
              && EventosIsDone(vel->id));
        Check("tras completar el gate se desarma", EventosArmada() == NULL);
    } else {
        Check("hay evento de velocidad en el catalogo", false);
    }

    /* H6: drift - puntos de derrape de una vuelta, sin armado. */
    const EventoDef *drv = NULL;
    for (int i = 0; i < EventosCount(); i++) {
        if (strcmp(EventosGet(i)->tipo, "drift") == 0) { drv = EventosGet(i); break; }
    }
    if (drv != NULL) {
        Check("drift por debajo de objetivo: no completa",
              EventosNotifyDrift(drv->pista, drv->objetivo - 1.0f) == NULL);
        Check("drift en otra pista: no completa",
              EventosNotifyDrift("pista_que_no_existe", 99999.0f) == NULL);
        const EventoDef *okd = EventosNotifyDrift(drv->pista, drv->objetivo + 1.0f);
        Check("drift con puntos suficientes: completa", okd != NULL);
        const EventoDef *again = EventosNotifyDrift(drv->pista, 99999.0f);
        Check("drift pagado una sola vez",
              (again == NULL || strcmp(again->id, drv->id) != 0)
              && EventosIsDone(drv->id));
    } else {
        Check("hay evento de drift en el catalogo", false);
    }

    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails != 0;
}
