/* Test #25/#26 (A5): la personalizacion de pintura por region y de
   "rin desde otro coche" contra el contrato fijo con BRAVO persiste
   en el save, por coche y separada por region. */
#include "save.h"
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

    /* Valores por defecto: 0 = original en ambas regiones, rin propio (0). */
    Check("defecto: pintura cuerpo 0", SaveGetCarPaint("cars/coche1.glb", 0) == 0);
    Check("defecto: pintura interior 0", SaveGetCarPaint("cars/coche1.glb", 1) == 0);
    Check("defecto: rin propio", SaveGetCarWheelFrom("cars/coche1.glb") == 0);

    /* Asignaciones distintas por coche, region y rin. */
    SaveSetCarPaint("cars/coche1.glb", 0, 5);
    SaveSetCarPaint("cars/coche1.glb", 1, 2);
    SaveSetCarWheelFrom("cars/coche1.glb", 3);
    SaveSetCarPaint("cars/coche2.glb", 0, 9);
    SaveSetCarWheelFrom("cars/coche2.glb", 1);
    Check("mismos coches no comparten estado",
          SaveGetCarPaint("cars/coche2.glb", 0) == 9 &&
          SaveGetCarPaint("cars/coche1.glb", 0) == 5);

    /* Persistencia real: guardar, resetear, recargar. */
    SavePersist();
    SaveResetForTest();
    SaveInit();
    Check("reinicio: pintura cuerpo persistida",
          SaveGetCarPaint("cars/coche1.glb", 0) == 5);
    Check("reinicio: pintura interior persistida",
          SaveGetCarPaint("cars/coche1.glb", 1) == 2);
    Check("reinicio: rin desde otro coche persistido",
          SaveGetCarWheelFrom("cars/coche1.glb") == 3);
    Check("reinicio: segundo coche intacto",
          SaveGetCarPaint("cars/coche2.glb", 0) == 9 &&
          SaveGetCarWheelFrom("cars/coche2.glb") == 1);

    /* Region invalida no corrompe nada. */
    SaveSetCarPaint("cars/coche1.glb", 7, 4);
    Check("region invalida ignorada",
          SaveGetCarPaint("cars/coche1.glb", 0) == 5 &&
          SaveGetCarPaint("cars/coche1.glb", 1) == 2);

    /* Volver a original (0) tambien persiste. */
    SaveSetCarPaint("cars/coche1.glb", 0, 0);
    SaveSetCarWheelFrom("cars/coche1.glb", 0);
    SavePersist();
    SaveResetForTest();
    SaveInit();
    Check("volver a original persiste",
          SaveGetCarPaint("cars/coche1.glb", 0) == 0 &&
          SaveGetCarWheelFrom("cars/coche1.glb") == 0);

    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
