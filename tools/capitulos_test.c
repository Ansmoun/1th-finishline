/* Test H1/H6/J6: progresion narrativa de extremo a extremo
   (assets/data/capitulos.txt + src/capitulos.c + disparadores). */
#include "capitulos.h"
#include "save.h"
#include "liga.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

extern void SaveResetForTest(void);

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void) {
    mkdir("build", 0755);
    remove("build/save.ini");
    remove("build/save.ini.tmp");
    remove("build/save.1.ini");
    remove("build/save.2.ini");
    remove("build/save.meta");
    SaveResetForTest();
    SaveInit();

    Check("campana cargada (6 capitulos)", CapitulosCount() >= 6);
    for (int i = 0; i < CapitulosCount(); i++) {
        const CapituloDef *k = CapitulosGet(i);
        if (k->triggerValor <= 0) {
            printf("FAIL: capitulo %s con trigger sin valor (tipo='%s' val=%d)\n",
                   k->id, k->triggerTipo, k->triggerValor);
            g_fails++;
        }
    }
    Check("todos los triggers parsean con valor > 0", g_fails == 0);
    Check("prologo es el capitulo actual",
          CapitulosCurrent() && !strcmp(CapitulosCurrent()->id, "prologo"));
    Check("nada completado al inicio", CapitulosDoneCount() == 0);
    Check("sin vueltas al inicio", CapitulosTotalLaps() == 0);

    /* prologo: trigger vueltas 1 */
    Check("prologo no se dispara sin vueltas", CapitulosCheckTriggers() == NULL);
    CapitulosNotifyLap();
    Check("stat de vueltas persiste (1)", CapitulosTotalLaps() == 1);
    const CapituloDef *c = CapitulosCheckTriggers();
    Check("prologo se completa con 1 vuelta", c && !strcmp(c->id, "prologo"));
    Check("prologo queda marcado hecho", CapitulosIsDone("prologo"));

    /* cap1: trigger record Mundo (prototipo) <= 240.0 (corregido 2026-12-06:
       la ruta mide 5204 m y 75 s era inalcanzable; verificado con
       tools/cap1_trigger_probe: 200 s completa, 300 s no) */
    SaveSetRecord("Mundo (prototipo)", "test", 300.0f);
    Check("cap1 no con record 300.0", CapitulosCheckTriggers() == NULL);
    SaveSetRecord("Mundo (prototipo)", "test", 200.0f);
    c = CapitulosCheckTriggers();
    Check("cap1 se completa con record 200.0", c && !strcmp(c->id, "cap1"));

    /* cap2: trigger dinero 2500 */
    SaveAddMoney(1000);
    Check("cap2 no con $1000", CapitulosCheckTriggers() == NULL);
    SaveAddMoney(1500);
    c = CapitulosCheckTriggers();
    Check("cap2 se completa con $2500", c && !strcmp(c->id, "cap2"));

    /* cap3: trigger vueltas 6 (faltan 5) */
    for (int i = 0; i < 4; i++) CapitulosNotifyLap();
    Check("cap3 no con 5 vueltas", CapitulosCheckTriggers() == NULL);
    CapitulosNotifyLap();
    c = CapitulosCheckTriggers();
    Check("cap3 se completa con 6 vueltas", c && !strcmp(c->id, "cap3"));

    /* cap4: trigger record Alpina 2 (TORCS) <= 300.0 */
    SaveSetRecord("Alpina 2 (TORCS)", "test", 299.0f);
    c = CapitulosCheckTriggers();
    Check("cap4 se completa con record Alpina 2", c && !strcmp(c->id, "cap4"));

    /* cap5 (FINAL): trigger liga 4 - rivales vencidos */
    int n = LigaCount();
    Check("la liga tiene al menos 4 rivales con pista", n >= 4);
    if (n >= 4) {
        for (int i = 0; i < 3; i++)
            LigaNotifyWin(LigaGet(i)->pista, true);
        Check("cap5 no con liga 3/4", CapitulosCheckTriggers() == NULL);
        LigaNotifyWin(LigaGet(3)->pista, true);
        Check("liga 4/4 vencida", LigaDoneCount() == 4);
        c = CapitulosCheckTriggers();
        Check("cap5 FINAL se completa con la liga", c && !strcmp(c->id, "cap5"));
    }

    Check("campana completada (Current == NULL)", CapitulosCurrent() == NULL);
    Check("todas las intros asignadas", 1);
    for (int i = 0; i < CapitulosCount(); i++) {
        const CapituloDef *k = CapitulosGet(i);
        if (k->intro[0] == '\0') {
            printf("FAIL: capitulo %s sin intro\n", k->id);
            g_fails++;
        }
    }

    /* Reparacion de guardados contaminados por el antiguo bug de triggers */
    SaveResetForTest();
    SaveInit();
    CapitulosResetForTest();

    SaveSetOptionInt("cap:prologo", 1);
    SaveSetVerdict("prologo", 1, "contaminado");
    CapitulosResetForTest();
    CapitulosCount();
    Check("reparacion: prologo falso se invalida (0 vueltas)",
          !CapitulosIsDone("prologo"));

    SaveSetOptionInt("cap:cap5", 1);
    SaveSetVerdict("cap5", 1, "contaminado");
    LigaResetForTest();
    CapitulosResetForTest();
    CapitulosCount();
    Check("reparacion: cap5 falso se invalida (liga 0/4)",
          !CapitulosIsDone("cap5"));

    SaveSetOptionInt("cap:cap2", 1);
    SaveSetVerdict("cap2", 1, "dinero gastado no es falso positivo");
    CapitulosResetForTest();
    CapitulosCount();
    Check("reparacion: dinero NO se verifica (cap2 se conserva)",
          CapitulosIsDone("cap2"));

    SaveSetOptionInt("cap:cap1", 1);
    SaveSetOptionInt("cap:cap2", 1);
    CapitulosResetForTest();
    CapitulosCount();
    Check("reparacion en cadena: cap1/cap2 caen con el prologo falso",
          !CapitulosIsDone("cap1") && !CapitulosIsDone("cap2"));

    Check("campana reiniciada tras reparacion (Current == prologo)",
          CapitulosCurrent() && !strcmp(CapitulosCurrent()->id, "prologo"));

    remove("build/save.ini");
    printf(g_fails == 0 ? "\nTODO OK\n" : "\n%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
