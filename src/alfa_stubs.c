/* A5 (#24/#25/#26): STUBS provisionales del contrato fijo con BRAVO
   (ORDEN-ALFA-2026-12-07 §2). Implementacion trivial: el "pintado por
   region" se reduce a un registro; el placeholder visual real lo pondra
   BRAVO con las mascaras de model.c. En integracion este archivo se
   borra y enlaza la implementacion de BRAVO (model.c/model.h). */
#include "alfa_stubs.h"
#include <stdio.h>

void ModelSetPaintRegion(int carId, int region, Color c)
{
    if (region < 0 || region >= MODEL_REGION_COUNT) return;
    fprintf(stderr, "ALFA-STUB: ModelSetPaintRegion(coche %d, region %d, #%02X%02X%02X) placeholder\n",
            carId, region, c.r, c.g, c.b);
}

int ModelApplyVinyl(int carId, int vinylId, float escala, int region)
{
    fprintf(stderr, "ALFA-STUB: ModelApplyVinyl(coche %d, vinilo %d, escala %.2f, region %d) placeholder\n",
            carId, vinylId, escala, region);
    return 1;
}

int ModelSetWheelFrom(int carId, int srcCarId, int wheelSet)
{
    fprintf(stderr, "ALFA-STUB: ModelSetWheelFrom(coche %d, desde coche %d, set %d) placeholder\n",
            carId, srcCarId, wheelSet);
    return 1;
}
