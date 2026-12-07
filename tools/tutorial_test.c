/* Test #32 (A1): el tutorial se muestra UNA sola vez. El flag
   "tutorial_done" del save debe persistir entre sesiones y las
   siguientes selecciones de pista no vuelven a armar el tutorial. */
#include "save.h"
#include "tutorial.h"
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

extern void SaveResetForTest(void);

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static void WipeSave(void) {
    remove("build/save.ini");
    remove("build/save.ini.tmp");
    remove("build/save.1.ini");
    remove("build/save.2.ini");
    remove("build/save.meta");
}

int main(void) {
    mkdir("build", 0755);
    WipeSave();
    SaveResetForTest();
    SaveInit();

    /* Primera partida: tutorial activo. */
    TutorialReset();
    Check("primera partida: tutorial activo", TutorialActive());

    /* El jugador lo completa (TutorialFinish: flag en save). */
    SaveSetOptionInt("tutorial_done", 1);
    TutorialReset();
    Check("misma sesion: sin tutorial tras completarlo", !TutorialActive());

    /* Reinicio del juego: el flag persiste y no reaparece. */
    SavePersist();
    SaveResetForTest();
    SaveInit();
    Check("reinicio: flag persistido", SaveGetOptionInt("tutorial_done", 0) == 1);

    /* 3 selecciones de pista tras la primera partida: 0 tutoriales. */
    for (int i = 0; i < 3; i++) {
        TutorialReset();
        char name[64];
        snprintf(name, sizeof(name), "seleccion %d tras 1a partida: sin tutorial", i + 1);
        Check(name, !TutorialActive());
    }

    /* Partida nueva en otro slot: ahi SI vuelve (cada slot es otro jugador). */
    SaveResetForTest();
    WipeSave();
    SaveInit();
    TutorialReset();
    Check("slot recien creado: tutorial activo", TutorialActive());

    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails != 0;
}
