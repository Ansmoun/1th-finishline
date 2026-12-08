/* Test M4: motor de dialogos. Dos partes: (1) integridad de las escenas
   reales de assets/dialogos/ (todas cargan y todo siguiente/opcion resuelve
   a un nodo existente o a "fin"); (2) comportamiento del motor con una
   escena temporal (cadena siguiente, set de banderas, opciones con cond,
   opcion sin flecha -> fin, salto a id desconocido, retratos). Logica pura,
   sin GL. */
#include "dialog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static bool TargetResuelve(const DialogScene *sc, const char *target) {
    if (target[0] == '\0' || strcmp(target, "fin") == 0) return true;
    for (int i = 0; i < sc->nodeCount; i++)
        if (strcmp(sc->nodes[i].id, target) == 0) return true;
    return false;
}

static bool IntegridadEscena(const char *path) {
    DialogState d;
    if (!DialogSceneLoad(path, &d)) return false;
    for (int i = 0; i < d.scene.nodeCount; i++) {
        const DialogNode *n = &d.scene.nodes[i];
        if (!TargetResuelve(&d.scene, n->next)) return false;
        for (int k = 0; k < n->optionCount; k++)
            if (!TargetResuelve(&d.scene, n->options[k].target)) return false;
    }
    DialogUnload(&d);
    return true;
}

int main(void) {
    /* (1) escenas reales */
    const char *escenas[] = {
        "assets/dialogos/intro.txt", "assets/dialogos/cap1.txt",
        "assets/dialogos/cap2.txt",  "assets/dialogos/cap3.txt",
        "assets/dialogos/cap4.txt",  "assets/dialogos/cap5.txt",
    };
    for (int i = 0; i < 6; i++) {
        char nombre[128];
        snprintf(nombre, sizeof(nombre), "escena real carga y enlaces %s",
                 escenas[i]);
        Check(nombre, IntegridadEscena(escenas[i]));
    }

    /* (2) escena temporal */
    FILE *f = fopen("build/dialogo_test_escena.txt", "w");
    if (f == NULL) { printf("FAIL: no se puede escribir escena temporal\n"); return 1; }
    fprintf(f,
        "[retrato rio]\n"
        "vrm = 123456\n"
        "\n"
        "[a]\n"
        "hablante = rio\n"
        "texto = Hola!\n"
        "siguiente = b\n"
        "\n"
        "[b]\n"
        "hablante = rio\n"
        "texto = Elige.\n"
        "opcion = Oculta -> rama_oculta\n"
        "cond bandera_ausente\n"
        "opcion = Visible -> rama_set\n"
        "\n"
        "[rama_oculta]\n"
        "hablante = rio\n"
        "texto = nunca deberia verse\n"
        "\n"
        "[rama_set]\n"
        "hablante = rio\n"
        "texto = con bandera\n"
        "set = bandera_activa\n"
        "siguiente = sin_flecha\n"
        "\n"
        "[sin_flecha]\n"
        "hablante = rio\n"
        "texto = fin implicito\n"
        "opcion = Adios\n");
    fclose(f);

    DialogState d;
    Check("escena temporal carga", DialogSceneLoad("build/dialogo_test_escena.txt", &d));
    Check("nodos de la escena temporal", d.scene.nodeCount == 5);
    Check("retrato resuelve vrm",
          DialogPortraitVrm(&d, "rio") != NULL
          && strcmp(DialogPortraitVrm(&d, "rio"), "123456") == 0);
    Check("retrato desconocido da NULL", DialogPortraitVrm(&d, "kai") == NULL);

    DialogJump(&d, "a");
    Check("salto a nodo inicial", d.cur == 0 && !d.finished);
    Check("texto parseado", strcmp(DialogCurrent(&d)->text, "Hola!") == 0);
    DialogAdvance(&d);
    Check("cadena por siguiente", DialogCurrent(&d) != NULL
          && strcmp(DialogCurrent(&d)->id, "b") == 0);

    /* la opcion 0 tiene cond inactiva: la navegacion solo puede caer en la
       visible (comportamiento actual; el disparo directo de ENTER sobre una
       opcion oculta es un pendiente documentado en la ENTREGA) */
    DialogMoveSelection(&d, 1);
    Check("seleccion salta la opcion oculta por cond", d.selected == 1);
    DialogMoveSelection(&d, 1);
    Check("seleccion cicla solo entre visibles", d.selected == 1);
    DialogMoveSelection(&d, -1);
    Check("seleccion hacia atras tambien", d.selected == 1);

    DialogJump(&d, "rama_set");
    Check("set activa bandera al entrar", DialogFlagActive(&d, "bandera_activa"));
    DialogJump(&d, "sin_flecha");
    Check("opcion sin flecha apunta a fin", DialogCurrent(&d)->optionCount == 1
          && strcmp(DialogCurrent(&d)->options[0].target, "fin") == 0);
    DialogAdvance(&d);
    Check("avanzar sobre fin cierra", d.finished && d.cur == -1);

    DialogJump(&d, "id_que_no_existe");
    Check("salto a id desconocido cierra sin colgar", d.finished);

    DialogJump(&d, "a");
    Check("flag ausente no activa", !DialogFlagActive(&d, "bandera_ausente"));
    Check("flag vacia cuenta como activa", DialogFlagActive(&d, ""));

    DialogUnload(&d);
    remove("build/dialogo_test_escena.txt");
    printf("dialog_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
