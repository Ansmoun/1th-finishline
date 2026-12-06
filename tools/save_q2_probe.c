/* save_q2_probe: verificacion Q2 (ALFA) — save robusto.
   1) integridad: checksum FNV-1a; un byte corrupto => rechazado, renombrado
      a .corrupt y sesion nueva (proceso hijo "verify" simula el reinicio).
   2) slots: SaveSwitchSlot aislado — el dinero del slot A no aparece en B.
   usage: save_q2_probe [verify]  (verify es el modo interno del hijo) */
#include "raylib.h"
#include "save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void CleanFiles(void)
{
    remove("build/save.ini");
    remove("build/save.ini.corrupt");
    remove("build/save.1.ini");
    remove("build/save.2.ini");
    remove("build/save.meta");
    remove("build/q2_verify_out.txt");
}

static int ReadMoneyFromVerifyOut(void)
{
    FILE *f = fopen("build/q2_verify_out.txt", "r");
    if (!f) return -1;
    char line[256];
    int money = -1;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "verify_money=", 13) == 0) money = atoi(line + 13);
    }
    fclose(f);
    return money;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "verify") == 0) {
        InitWindow(320, 240, "save_q2_probe_verify");
        SaveInit();
        printf("verify_money=%d\n", SaveGetMoney());
        CloseWindow();
        return 0;
    }

    InitWindow(320, 240, "save_q2_probe");
    setenv("1TH_SAVE_NO_MIGRATE", "1", 1);
    CleanFiles();
    bool ok = true;

    /* --- 2: slots aislados --- */
    SaveInit();
    SaveSetMoney(500);
    SaveSwitchSlot(1);
    int moneyB = SaveGetMoney();
    FILE *fb = fopen("build/save.1.ini", "r");
    printf("slot B (aislado): $%d (esperado 0)  archivo propio: %s\n",
           moneyB, fb ? "si" : "no");
    if (fb) fclose(fb);
    ok = ok && moneyB == 0;
    SavePersist();
    fb = fopen("build/save.1.ini", "r");
    printf("slot B persistio su archivo: %s\n", fb ? "si" : "no");
    if (fb) fclose(fb);
    ok = ok && fb != NULL;
    SaveSwitchSlot(0);

    /* --- 1: persistir, corromper 1 byte, reinicio real (proceso hijo) --- */
    SaveSetMoney(7777);
    SavePersist();
    FILE *f = fopen("build/save.ini", "r");
    if (!f) { printf("FALLO: no se creo el save\n"); return 1; }
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    printf("save leido: %zu bytes, ver=%s\n", n, strstr(buf, "ver=1") ? "1" : "?");

    char *m = strstr(buf, "amount=");
    if (m != NULL) m[7] = (m[7] == '9') ? '0' : (char)(m[7] + 1);
    f = fopen("build/save.ini", "w");
    fwrite(buf, 1, n, f);
    fclose(f);

    char cmd[512];
    snprintf(cmd, sizeof(cmd), "%s verify > build/q2_verify_out.txt 2>&1", argv[0]);
    int rc = system(cmd);
    int moneyCorrupt = ReadMoneyFromVerifyOut();
    FILE *fc = fopen("build/save.ini.corrupt", "r");
    printf("tras corrupto (reinicio): $%d (esperado 0, no 7777)  rc=%d  corrupt guardado: %s\n",
           moneyCorrupt, rc, fc ? "si" : "no");
    if (fc) fclose(fc);
    ok = ok && moneyCorrupt == 0 && fc != NULL && rc == 0;

    CleanFiles();
    CloseWindow();
    printf("ok=%d\n", ok);
    return ok ? 0 : 1;
}
