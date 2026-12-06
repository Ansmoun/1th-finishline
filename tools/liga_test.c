/* Test de J6: liga nocturna (src/liga.c + rivales con pista). */
#include "liga.h"
#include "save.h"
#include <stdio.h>
#include <sys/stat.h>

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

    int n = LigaCount();
    Check("hay rivales con pista en la liga", n >= 3);
    Check("ninguno vencido al inicio", LigaDoneCount() == 0);

    LigaNotifyWin("Japon (Akagi)", true);
    Check("victoria en Akagi marca al rival", LigaDoneCount() == 1);
    Check("primer rival de la liga es de Akagi vencido", LigaGet(0) && LigaGet(0)->done);

    LigaNotifyWin("Japon (Akagi)", false);
    Check("derrota no cambia el estado", LigaDoneCount() == 1);

    LigaNotifyWin("Japon (Akagi)", true);
    Check("re-victoria no duplica", LigaDoneCount() == 1);

    for (int i = 1; i < n; i++)
        LigaNotifyWin(LigaGet(i)->pista, true);
    Check("liga completa", LigaDoneCount() == n);

    remove("build/save.ini");
    printf(g_fails == 0 ? "\nTODO OK\n" : "\n%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
