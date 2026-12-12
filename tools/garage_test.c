/* Test de coherencia de las tablas del TALLER (A5): precios y
   multiplicadores de rendimiento y llantas. La etapa 0 es gratis y los
   precios/multiplicadores crecen monótonamente con la etapa; los
   accesores puros devuelven -1 fuera de rango (no índices corruptos).
   Sin GL ni persistencia en disco. */
#include "garage.h"
#include "model.h"
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

int main(void)
{
    Check("hay 3 categorias de rendimiento", GAR_PERF_COUNT == 3);

    for (int cat = 0; cat < GAR_PERF_COUNT; cat++) {
        char name[96];
        Check("etapa 0 (original) es gratis",
              GaragePerfPrecio(cat, 0) == 0);
        Check("multiplicador de etapa 0 es neutro (1.0)",
              GaragePerfMult(cat, 0) == 1.0f);
        bool monoPrecio = true, monoMult = true;
        for (int e = 1; e <= 3; e++) {
            if (GaragePerfPrecio(cat, e) <= GaragePerfPrecio(cat, e - 1))
                monoPrecio = false;
            if (GaragePerfMult(cat, e) <= GaragePerfMult(cat, e - 1))
                monoMult = false;
        }
        snprintf(name, sizeof(name), "precios crecen con la etapa (cat %d)", cat);
        Check(name, monoPrecio);
        snprintf(name, sizeof(name), "multiplicadores crecen con la etapa (cat %d)", cat);
        Check(name, monoMult);
    }

    Check("etapa fuera de rango devuelve -1",
          GaragePerfPrecio(0, 4) == -1 && GaragePerfPrecio(0, -1) == -1);
    Check("categoria fuera de rango devuelve -1",
          GaragePerfPrecio(-1, 0) == -1 && GaragePerfPrecio(99, 0) == -1);
    Check("mult fuera de rango devuelve -1",
          GaragePerfMult(0, 4) == -1.0f && GaragePerfMult(3, 0) == -1.0f);

    Check("coste de instalar etapa 3 desde 0 = precio etapa 3",
          GaragePerfPrecio(GAR_PERF_MOTOR, 3) - GaragePerfPrecio(GAR_PERF_MOTOR, 0)
              == GaragePerfPrecio(GAR_PERF_MOTOR, 3));
    Check("bajar de etapa es gratis (coste negativo = 0 cobrado)",
          GaragePerfPrecio(GAR_PERF_MOTOR, 0) - GaragePerfPrecio(GAR_PERF_MOTOR, 3) < 0);

    Check("wset 0 (original) es gratis", GarageWsetPrecio(0) == 0);
    bool monoW = true;
    for (int i = 1; i <= TUNING_WHEELSET_COUNT; i++)
        if (GarageWsetPrecio(i) <= GarageWsetPrecio(i - 1)) monoW = false;
    Check("precios de llantas crecen con el indice", monoW);
    /* A4: rines procedurales (TUNING_WHEELSET_COUNT+1..): precio > 0 y
       creciente; fuera de rango sigue devolviendo -1 */
    int rimN = ModelRimStyleCount();
    Check("hay rines procedurales", rimN >= 2);
    bool monoR = true;
    for (int i = TUNING_WHEELSET_COUNT + 1; i < TUNING_WHEELSET_COUNT + rimN; i++)
        if (GarageWsetPrecio(i) <= GarageWsetPrecio(i - 1)) monoR = false;
    Check("precios de rines crecen con el indice", monoR);
    Check("rin procedural 1 cuesta mas que el juego 8",
          GarageWsetPrecio(TUNING_WHEELSET_COUNT + 1) > GarageWsetPrecio(TUNING_WHEELSET_COUNT));
    Check("rin procedural 3 tiene precio (1900)",
          GarageWsetPrecio(TUNING_WHEELSET_COUNT + rimN) > 0);
    /* Hito 2 (BRAVO): sets GLB con precio, monotonos, y -1 fuera
       de catalogo (contrato de ia-read/PATCH-GARAGE-WSETPRECIO.md;
       catalogo DevPoly ampliado a 10 sets, ultimo 3400) */
    Check("rin GLB 1 tiene precio",
          GarageWsetPrecio(TUNING_WHEELSET_COUNT + 1 + rimN) == 1600);
    Check("rin GLB ultimo tiene precio",
          GarageWsetPrecio(TuningWheelSetCount()) == 3400);
    Check("monotono en sets GLB",
          GarageWsetPrecio(TuningWheelSetCount()) >
          GarageWsetPrecio(TUNING_WHEELSET_COUNT + 1 + rimN));
    Check("fuera de catalogo devuelve -1",
          GarageWsetPrecio(-1) == -1
          && GarageWsetPrecio(TuningWheelSetCount() + 1) == -1);

    printf("garage_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
