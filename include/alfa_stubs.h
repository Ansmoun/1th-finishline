#ifndef ALFA_STUBS_H
#define ALFA_STUBS_H

/* A5 (#24/#25/#26): CONTRATO FIJO con BRAVO (ORDEN-ALFA-2026-12-07 §2).
   BRAVO implementara estas firmas exactas en SU model.h (su rama). ALFA
   codifica su UI/save contra este prototipo y compila con los stubs
   provisionales de src/alfa_stubs.c (tinte global como placeholder).
   En la integracion se borra el stub y enlaza la real de BRAVO; si BRAVO
   no llego, la UI sigue funcionando con el placeholder y la dependencia
   queda registrada en la entrega. El guard evita el choque de definicion
   cuando BRAVO anada el enum a model.h. */

#include "raylib.h"

#ifndef MODEL_REGION_BODY
enum {
    MODEL_REGION_BODY = 0,
    MODEL_REGION_INTERIOR,
    MODEL_REGION_GLASS,
    MODEL_REGION_WHEELS,
    MODEL_REGION_COUNT
};
#endif

/* Pinta UNA region del coche (por mascara, no tinte global). */
void ModelSetPaintRegion(int carId, int region, Color c);

/* Aplica un vinilo del catalogo a una region. 0 = fallo. */
int  ModelApplyVinyl(int carId, int vinylId, float escala, int region);

/* Monta las ruedas del coche srcCarId (set wheelSet) en carId. 0 = fallo. */
int  ModelSetWheelFrom(int carId, int srcCarId, int wheelSet);

#endif
