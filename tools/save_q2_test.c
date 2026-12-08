#include "save.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
extern void SaveResetForTest(void);
int main(void) {
    system("rm -f build/save.ini build/save.ini.tmp build/save.1.ini build/save.1.ini.tmp build/save.2.ini build/save.ini.corrupt build/save.meta");
    int fallos = 0;
    #define CHECK(cond, msg) do { printf(cond ? "OK  : %s\n" : "FALLO: %s\n", msg); if (!(cond)) fallos++; } while (0)
    SaveResetForTest();
    SaveInit();
    SaveAddMoney(1234);
    SavePersist();
    /* corromper DENTRO del cuerpo: cambiar el amount */
    FILE *f = fopen("build/save.ini", "r+b");
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    char *m = strstr(buf, "amount=");
    m[7] = '9'; m[8] = '9'; m[9] = '9';
    f = fopen("build/save.ini", "wb");
    fwrite(buf, 1, n, f);
    fclose(f);
    SaveResetForTest();
    SaveInit();
    CHECK(SaveGetMoney() == 0, "corrupcion detectada (dinero 0)");
    f = fopen("build/save.ini.corrupt", "r");
    CHECK(f != NULL, "backup .corrupt creado");
    if (f) fclose(f);
    SaveAddMoney(500);
    SaveSwitchSlot(1);
    CHECK(SaveGetSlot() == 1, "switch a slot 1");
    CHECK(SaveGetMoney() == 0, "slot 1 vacio");
    SaveAddMoney(77);
    SavePersist();
    SaveSwitchSlot(0);
    CHECK(SaveGetMoney() == 500, "slot 0 conserva su partida");
    SaveSwitchSlot(1);
    CHECK(SaveGetMoney() == 77, "slot 1 conserva su partida");
    printf(fallos ? "\n%d fallos\n" : "\nTODO OK (0 fallos)\n", fallos);
    return fallos;
}
