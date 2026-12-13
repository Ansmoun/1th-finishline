/* Test A2/J4: continuidad y reglas de pago de eventos. Un evento solo
   se completa en SU pista (los Notify filtran por pista), la entrega
   exige vuelta limpia (H2), el pago es de una sola vez, el duelo solo
   paga con victoria y el sprint exitoso/fallido desarma. Logica pura:
   no abre ventana ni carga texturas (no persiste en disco). */
#include "eventos.h"
#include "qrsetup.h"
#include "save.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static bool FindId(const char *id) {
    for (int i = 0; i < EventosCount(); i++)
        if (strcmp(EventosGet(i)->id, id) == 0) return true;
    return false;
}

int main(void) {
    SaveInit();
    /* Los retos del catalogo viven en runs de historia (queja admin
       2026-12-12: en carrera rapida no hay eventos de ningun tipo). */
    QrSetStoryRun(true);
    /* Estado limpio en memoria para los eventos que usamos (sin tocar
       el save en disco: nada de este test llama a SavePersist). */
    const char *ids[] = { "reto_alpina1", "entrega_ogo", "duelo_rin_mundo",
                          "sprint_mundo_mitad", "sprint_alpina1_mitad",
                          "sprint_akagi_mitad" };
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        char key[64];
        snprintf(key, sizeof(key), "ev:%.47s", ids[i]);
        SaveSetOptionInt(key, 0);
    }
    SaveSetMoney(0);

    Check("catalogo de eventos cargado (>=9)", EventosCount() >= 9);
    Check("ids de prueba presentes", FindId("reto_alpina1") && FindId("entrega_ogo")
          && FindId("duelo_rin_mundo") && FindId("sprint_mundo_mitad"));

    /* Campos coherentes en todo el catalogo. */
    bool campos = true;
    for (int i = 0; i < EventosCount(); i++) {
        const EventoDef *e = EventosGet(i);
        if (e->tipo[0] == '\0' || e->pista[0] == '\0' || e->recompensa <= 0)
            campos = false;
        if (!strcmp(e->tipo, "sprint") && e->meta <= 0.0f) campos = false;
        if ((!strcmp(e->tipo, "tiempo") || !strcmp(e->tipo, "entrega"))
            && e->objetivo <= 0.0f) campos = false;
    }
    Check("campos coherentes en el catalogo", campos);

    /* A2 continuidad: pista equivocada nunca completa. */
    Check("guard lapTime<=0", EventosNotifyLap("Alpina 1 (TORCS)", 0.0f, true) == NULL);
    Check("pista equivocada no completa",
          EventosNotifyLap("pista_que_no_existe", 10.0f, true) == NULL
          && !EventosIsDone("reto_alpina1"));

    /* Reto de tiempo: objetivo y pago unico. */
    Check("vuelta lenta no completa",
          EventosNotifyLap("Alpina 1 (TORCS)", 200.0f, true) == NULL
          && !EventosIsDone("reto_alpina1"));
    SaveSetMoney(0);
    const EventoDef *won = EventosNotifyLap("Alpina 1 (TORCS)", 140.0f, true);
    Check("reto cumplido paga", won != NULL && won->recompensa == 900
          && SaveGetMoney() == 900 && EventosIsDone("reto_alpina1"));
    Check("pago de una sola vez",
          EventosNotifyLap("Alpina 1 (TORCS)", 140.0f, true) == NULL
          && SaveGetMoney() == 900);

    /* H2: la entrega exige vuelta limpia. */
    Check("entrega sucia no paga",
          EventosNotifyLap("Mundo (prototipo)", 60.0f, false) == NULL
          && !EventosIsDone("entrega_ogo"));
    SaveSetMoney(0);
    won = EventosNotifyLap("Mundo (prototipo)", 60.0f, true);
    Check("entrega limpia paga", won != NULL && won->recompensa == 700
          && SaveGetMoney() == 700 && EventosIsDone("entrega_ogo"));

    /* Duelo: pista equivocada y derrota no pagan; victoria si. */
    SaveSetMoney(0);
    EventosNotifyDuel("Alpina 1 (TORCS)", true);
    EventosNotifyDuel("Mundo (prototipo)", false);
    Check("duelo: pista equivocada y derrota no pagan",
          SaveGetMoney() == 0 && !EventosIsDone("duelo_rin_mundo"));
    EventosNotifyDuel("Mundo (prototipo)", true);
    Check("duelo ganado paga una vez", EventosIsDone("duelo_rin_mundo")
          && SaveGetMoney() == 1500);

    /* Sprint: exito desarma y paga; fallo desarma y no paga; el
       armado exige sprint no hecho. */
    SaveSetMoney(0);
    EventosArm("sprint_mundo_mitad");
    Check("sprint armado", EventosArmada() != NULL);
    won = EventosNotifySprint("Mundo (prototipo)", 30.0f);
    Check("sprint exitoso paga y desarma", won != NULL && won->recompensa == 500
          && SaveGetMoney() == 500 && EventosIsDone("sprint_mundo_mitad")
          && EventosArmada() == NULL);
    EventosArm("sprint_mundo_mitad");
    Check("sprint ya hecho no se re-arma", EventosArmada() == NULL);

    EventosArm("sprint_alpina1_mitad");
    Check("sprint fallido desarma sin pagar",
          EventosNotifySprint("Alpina 1 (TORCS)", 96.0f) == NULL
          && !EventosIsDone("sprint_alpina1_mitad")
          && SaveGetMoney() == 500 && EventosArmada() == NULL);

    EventosArm("sprint_akagi_mitad");
    Check("sprint armado en otra pista no completa",
          EventosNotifySprint("Alpina 2 (TORCS)", 10.0f) == NULL
          && !EventosIsDone("sprint_akagi_mitad"));

    EventosArm("id_desconocido");
    Check("armar id desconocido desarma", EventosArmada() == NULL);
    EventosDisarm();
    Check("disarm deja carrera libre", EventosArmada() == NULL);

    /* F1: encadenamiento por requisito. drift_mundo_pro exige
       drift_mundo_touge completado; bloqueado no se evalua ni paga. */
    const EventoDef *pro = NULL;
    SaveSetMoney(0);
    for (int i = 0; i < EventosCount(); i++)
        if (strcmp(EventosGet(i)->id, "drift_mundo_pro") == 0)
            pro = EventosGet(i);
    Check("evento encadenado existe con requisito",
          pro != NULL && strcmp(pro->req, "drift_mundo_touge") == 0);
    Check("req cumplido vacio = true",
          pro != NULL && EventosIsDone("drift_mundo_touge") == false
          && EventosReqCumplido(pro) == false);
    /* 2000 puntos supera tambien el objetivo del touge (1000): el touge
       se completa y paga 900, pero el encadenado sigue bloqueado. */
    {
        const EventoDef *touge = EventosNotifyDrift("Mundo (prototipo)", 2000.0f);
        Check("bloqueado: no completa el encadenado",
              touge != NULL && strcmp(touge->id, "drift_mundo_touge") == 0
              && !EventosIsDone("drift_mundo_pro") && SaveGetMoney() == 900);
    }
    Check("req cumplido tras completar el touge", EventosReqCumplido(pro));
    {
        const EventoDef *won = EventosNotifyDrift("Mundo (prototipo)", 2000.0f);
        Check("desbloqueado: drift alto completa y paga",
              won != NULL && strcmp(won->id, "drift_mundo_pro") == 0
              && EventosIsDone("drift_mundo_pro") && SaveGetMoney() == 2300);
    }

    /* F1: el armado de sprint/velocidad tambien respeta el requisito. */
    SaveSetOptionInt("ev:sprint_mundo_mitad", 0);
    EventosArm("sprint_mundo_pro");
    Check("sprint encadenado bloqueado no se arma", EventosArmada() == NULL);
    SaveSetOptionInt("ev:sprint_mundo_mitad", 1);
    EventosArm("sprint_mundo_pro");
    Check("sprint encadenado desbloqueado se arma",
          EventosArmada() != NULL && strcmp(EventosArmada()->id, "sprint_mundo_pro") == 0);
    EventosDisarm();

    SaveSetOptionInt("ev:velocidad_akagi_mitad", 0);
    EventosArm("velocidad_akagi_final");
    Check("velocidad encadenada bloqueada no se arma", EventosArmada() == NULL);
    SaveSetOptionInt("ev:velocidad_akagi_mitad", 1);
    EventosArm("velocidad_akagi_final");
    Check("velocidad encadenada desbloqueada se arma",
          EventosArmada() != NULL && strcmp(EventosArmada()->id, "velocidad_akagi_final") == 0);
    EventosDisarm();

    /* Queja admin 2026-12-12: en carrera rapida (sin run de historia y
       sin evento del catalogo armado) la vuelta NO completa eventos.
       reto_akagi no se toca antes, asi que sirve para ambos contextos. */
    QrSetStoryRun(false);
    SaveSetMoney(0);
    Check("carrera rapida: la vuelta no completa catalogo",
          EventosNotifyLap("Japon (Akagi)", 50.0f, true) == NULL
          && SaveGetMoney() == 0 && !EventosIsDone("reto_akagi"));
    EventosArm("sprint_akagi_mitad");
    Check("contexto evento: catalogo armado", EventosArmada() != NULL);
    const EventoDef *wonCtx = EventosNotifyLap("Japon (Akagi)", 50.0f, true);
    Check("carrera de eventos (catalogo armado) si completa",
          wonCtx != NULL && EventosIsDone("reto_akagi"));
    EventosDisarm();
    QrSetStoryRun(true);

    printf("eventos_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
