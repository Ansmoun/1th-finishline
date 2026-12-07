/* Test A4 (#31): tienda de vinilos del catalogo integrado. Escaneo de
   assets/vinilos, categorias por prefijo, precios, compra con dinero y
   persistencia de la propiedad; el ciclo rapido solo aplica lo comprado. */
#include "save.h"
#include "vinyl.h"
#include <stdio.h>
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
}

int main(void) {
    mkdir("build", 0755);
    WipeSave();
    SaveResetForTest();
    SaveInit();

    Check("catalogo escaneado (assets/vinilos)", VinylScan() && VinylCount() >= 7);

    int tienda = -1, gratis = -1;
    for (int i = 0; i < VinylCount(); i++) {
        if (tienda < 0 && VinylEsTienda(i)) tienda = i;
        if (gratis < 0 && !VinylEsTienda(i)) gratis = i;
    }
    Check("hay decal de tienda en el catalogo", tienda >= 0);

    if (tienda >= 0) {
        Check("categoria = prefijo del nombre",
              strcmp(VinylCatOf(tienda), "llama") == 0
              || strcmp(VinylCatOf(tienda), "tribal") == 0
              || strcmp(VinylCatOf(tienda), "franjas") == 0
              || strcmp(VinylCatOf(tienda), "sol") == 0
              || strcmp(VinylCatOf(tienda), "racing") == 0
              || strcmp(VinylCatOf(tienda), "kamon") == 0
              || strcmp(VinylCatOf(tienda), "rayo") == 0);
        Check("precio positivo", VinylPrecio(tienda) > 0);
        Check("decal de tienda no comprado al empezar", !VinylComprado(tienda));

        /* Sin dinero no se compra. */
        SaveSetMoney(0);
        Check("compra sin dinero falla", !VinylComprar(tienda));
        Check("sigue sin comprar", !VinylComprado(tienda));

        /* Con dinero: compra + persistencia entre sesiones. */
        SaveAddMoney(VinylPrecio(tienda));
        Check("compra con dinero suficiente", VinylComprar(tienda));
        Check("dinero descontado exacto", SaveGetMoney() == 0);
        Check("marcado como comprado", VinylComprado(tienda));
        SavePersist();
        SaveResetForTest();
        SaveInit();
        Check("propiedad persistida tras recargar", VinylComprado(tienda));
    }

    Check("decal del jugador (si existe) es gratis",
          gratis < 0 || VinylPrecio(gratis) == 0);

    if (g_fails == 0) printf("TODO OK\n");
    else printf("%d FALLOS\n", g_fails);
    return g_fails != 0;
}
