#include "save.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    remove("build/cars_verdicts.txt");
}

int main(void) {
    mkdir("build", 0755);
    WipeSave();
    SaveResetForTest();

    SaveInit();
    Check("primera ejecucion: dinero a 0", SaveGetMoney() == 0);
    Check("primera ejecucion: opcion por defecto", SaveGetOptionInt("resolution", -1) == -1);
    Check("primera ejecucion: record inexistente", SaveGetRecord("alpina1", "cosmo/coupe.glb") == 0.0f);
    Check("primera ejecucion: color por defecto", SaveGetCarColor("cosmo/coupe.glb") == 0);

    SaveAddMoney(1500);
    SaveAddMoney(-200);
    Check("economia suma y resta", SaveGetMoney() == 1300);
    SaveAddMoney(-9999);
    Check("dinero nunca negativo", SaveGetMoney() == 0);

    SaveSetOptionInt("resolution", 1);
    SaveSetOptionInt("vsync", 0);
    SaveSetOptionInt("volume", 2);
    SaveSetOptionInt("volume", 9);      /* fuera de rango: el loader lo guarda igual, options.c clampea al leer */
    SaveSetActionKey(0, 72);
    SaveSetActionKey(5, 341);
    SaveSetRecord("alpina1", "cosmo/coupe.glb", 83.42f);
    SaveSetCarColor("cosmo/coupe.glb", 3);
    SaveSetCarTuning("cosmo/coupe.glb", 2, 1, 5);
    SaveSetCarTuning("nuevo/coche.glb", 1, 3, 8);
    SaveSetCarVinyl("cosmo/coupe.glb", "llama.png", 0.5f, 0.25f, 0.8f, 1, 1);
    SaveSetCarVinyl("nuevo/coche.glb", "", 0.0f, 0.0f, 0.0f, 0, 0);   /* no-op */
    SaveSetVerdict("cosmo/coupe.glb", 1, "mustang dorado");
    SavePersist();

    Check("archivo creado", access("build/save.ini", F_OK) == 0);
    Check("tmp eliminado tras persist", access("build/save.ini.tmp", F_OK) != 0);

    SaveResetForTest();
    SaveInit();
    Check("recarga: dinero persistido", SaveGetMoney() == 0);
    Check("recarga: opciones", SaveGetOptionInt("resolution", -1) == 1 && SaveGetOptionInt("vsync", -1) == 0);
    Check("recarga: volumen persistido", SaveGetOptionInt("volume", -1) == 9);
    Check("recarga: remapeo", SaveGetActionKey(0) == 72 && SaveGetActionKey(5) == 341);
    Check("recarga: record", SaveGetRecord("alpina1", "cosmo/coupe.glb") > 83.0f);
    Check("record solo mejora", (SaveSetRecord("alpina1", "cosmo/coupe.glb", 90.0f), SavePersist(), true));
    Check("recarga: record sigue siendo 83", SaveGetRecord("alpina1", "cosmo/coupe.glb") > 83.0f);
    Check("recarga: color de coche", SaveGetCarColor("cosmo/coupe.glb") == 3);
    {
        int sp = -1, sc = -1, ws = -1;
        SaveGetCarTuning("cosmo/coupe.glb", &sp, &sc, &ws);
        Check("recarga: tuning de coche", sp == 2 && sc == 1 && ws == 5);
        SaveGetCarTuning("nuevo/coche.glb", &sp, &sc, &ws);
        Check("recarga: tuning de segundo coche", sp == 1 && sc == 3 && ws == 8);
        SaveGetCarTuning("inexistente.glb", &sp, &sc, &ws);
        Check("tuning de coche inexistente a 0", sp == 0 && sc == 0 && ws == 0);
        char vn[64];
        float vx = -1, vy = -1, vsc = -1;
        int vr = -1, vf = -1;
        Check("recarga: vinilo de coche",
              SaveGetCarVinyl("cosmo/coupe.glb", vn, sizeof(vn), &vx, &vy, &vsc, &vr, &vf)
              && strcmp(vn, "llama.png") == 0 && vx == 0.5f && vy == 0.25f
              && vsc == 0.8f && vr == 1 && vf == 1);
        Check("vinilo de coche sin entrada: false",
              !SaveGetCarVinyl("inexistente.glb", vn, sizeof(vn), &vx, &vy, &vsc, &vr, &vf));
    }
    Check("recarga: dictamen", SaveGetVerdict("cosmo/coupe.glb") == 1);
    Check("recarga: nota dictamen", strcmp(SaveGetVerdictNote("cosmo/coupe.glb"), "mustang dorado") == 0);

    FILE *f = fopen("build/save.ini", "r");
    Check("save legible", f != NULL);
    if (f) {
        char buf[256];
        bool hasVer = false, hasMoney = false;
        while (fgets(buf, sizeof(buf), f)) {
            if (strncmp(buf, "ver=1", 5) == 0) hasVer = true;
            if (strncmp(buf, "[money]", 7) == 0) hasMoney = true;
        }
        fclose(f);
        Check("save versionado ver=1", hasVer);
        Check("seccion money presente", hasMoney);
    }

    f = fopen("build/save.ini", "w");
    fprintf(f, "esto no es un ini===\n[seccion sin cerrar\nbasura=%%\n");
    fclose(f);
    SaveResetForTest();
    SaveInit();
    SaveAddMoney(500);
    Check("save corrupto no tira el juego", SaveGetMoney() >= 0);
    SavePersist();
    Check("rescate tras corrupto", access("build/save.ini", F_OK) == 0);

    f = fopen("build/cars_verdicts.txt", "w");
    fprintf(f, "cosmo/italia.glb\tPASA\tnota migrada\nboggle/coupe.glb\tNO\t");
    fclose(f);
    remove("build/save.ini");
    SaveResetForTest();
    SaveInit();
    Check("migracion dictamenes del visor", SaveVerdictCount() == 2);
    Check("migracion: valor PASA", SaveGetVerdict("cosmo/italia.glb") == 1);
    Check("migracion: valor NO", SaveGetVerdict("boggle/coupe.glb") == 2);
    Check("migracion: nota", strcmp(SaveGetVerdictNote("cosmo/italia.glb"), "nota migrada") == 0);
    Check("migracion marca dirty", SaveIsDirty());
    SavePersist();
    Check("migracion persistida", access("build/save.ini", F_OK) == 0);

    WipeSave();

    Check("mejor record pista vacia", SaveGetBestRecordForTrack("Alpina 1 (TORCS)") == 0.0f);
    SaveSetRecord("Alpina 1 (TORCS)", "coche/a.glb", 61.5f);
    SaveSetRecord("Alpina 1 (TORCS)", "coche/b.glb", 59.2f);
    SaveSetRecord("Alpina 2 (TORCS)", "coche/a.glb", 70.0f);
    Check("mejor record pista elige minimo", fabsf(SaveGetBestRecordForTrack("Alpina 1 (TORCS)") - 59.2f) < 0.001f);
    Check("mejor record pista separa pistas", fabsf(SaveGetBestRecordForTrack("Alpina 2 (TORCS)") - 70.0f) < 0.001f);
    SavePersist();
    SaveResetForTest();
    SaveInit();
    Check("mejor record pista persiste", fabsf(SaveGetBestRecordForTrack("Alpina 1 (TORCS)") - 59.2f) < 0.001f);

    WipeSave();
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails == 0 ? 0 : 1;
}
