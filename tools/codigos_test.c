/* Test de U10: códigos canjeables (src/codigos.c + assets/data/codigos.txt). */
#include "codigos.h"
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

    Check("hay codigos cargados", CodigosCount() >= 3);

    int money = SaveGetMoney();
    char msg[96];
    bool ok = CodigosRedeem("  TOUGE2026 ", msg, sizeof(msg));
    Check("canje TOUGE2026 aceptado", ok);
    Check("mensaje de canje", msg[0] == 'O' && msg[1] == 'K');
    Check("pago aplicado", SaveGetMoney() == money + 500);

    money = SaveGetMoney();
    ok = CodigosRedeem("TOUGE2026", msg, sizeof(msg));
    Check("re-canje rechazado", !ok);
    Check("mensaje ya canjeado", msg[0] == 'Y');
    Check("no re-pago", SaveGetMoney() == money);

    ok = CodigosRedeem("XXXXXXXX", msg, sizeof(msg));
    Check("codigo invalido rechazado", !ok);

    ok = CodigosRedeem("", msg, sizeof(msg));
    Check("vacio rechazado", !ok);

    ok = CodigosRedeem("ftg/drift", msg, sizeof(msg));
    Check("canje sin case-sensitivity", ok);
    Check("pago segundo codigo", SaveGetMoney() == money + 250);

    ok = CodigosRedeem("YOKOHAMA", msg, sizeof(msg));
    Check("codigo informativo aceptado", ok);

    /* Persistencia: tras el flush a disco y recargar la sesion, los
       canjes no se pueden repetir y el dinero sigue. */
    int moneyFinal = SaveGetMoney();
    int doneAntes = CodigosDoneCount();
    SavePersist();
    SaveResetForTest();
    CodigosResetForTest();
    SaveInit();
    (void)CodigosCount();
    Check("canjes persisten entre sesiones",
          CodigosDoneCount() == doneAntes);
    Check("dinero persiste entre sesiones",
          SaveGetMoney() == moneyFinal);
    ok = CodigosRedeem("TOUGE2026", msg, sizeof(msg));
    Check("re-canje tras recarga rechazado", !ok);
    Check("no re-pago tras recarga", SaveGetMoney() == moneyFinal);

    remove("build/save.ini");
    printf(g_fails == 0 ? "\nTODO OK\n" : "\n%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
