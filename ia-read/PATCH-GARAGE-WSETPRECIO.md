# PATCH SUGERIDO — GarageWsetPrecio: sets de rin GLB 12-16 sin precio

**Autor:** BRAVO (assets) · **Fecha:** 2026-12-12 · **Para:** ALFA (dueño
de `src/garage.c` y `tools/garage_test.c`)

## Problema (medido)

Desde el Hito 2 el catálogo de tuning tiene 16 wheelsets:
`TUNING_WHEELSET_COUNT(8) + ModelRimStyleCount(3) + TUNING_RIMGLB_COUNT(5)`
(sets 12-16 = rines DevPoly3D GLB). `GarageWsetPrecio` (garage.c:243) solo
cubre llantas Kenney (`kWsetPrecio[9]`) y 3 rines procedurales
(`kRimPrecio[3]`, con guard `rimN <= 3`), así que devuelve **-1 para los
sets 12-16**: en el taller esos rines aparecen sin precio / no comprables.

## Lo que ya está en main (COMMIT 9d4a203→actual, territory tuning.c)

API pública nueva, sin cambiar comportamiento existente (garage_test
sigue 0 fallos):

- `include/model.h`: declaradas `TuningWheelSetCount(void)` y
  `TuningWheelSetPrecio(int idx)`.
- `src/tuning.c`: `kRimGlbPrecio[5] = { 1600, 1800, 2000, 2200, 2400 }`
  y `TuningWheelSetPrecio(idx)`: -1 para sets 0-11 (los sigue poseyendo
  garage) y para >16; precios 1600-2400 para los sets 12-16. Sonda:
  set 12→1600, 13→1800, 14→2000, 15→2200, 16→2400, 17→-1.

## Patch sugerido (garage.c, 1 línea + guard)

```c
 int GarageWsetPrecio(int idx)
 {
     if (idx < 0) return -1;
     if (idx <= TUNING_WHEELSET_COUNT) return kWsetPrecio[idx];
     int rimN = ModelRimStyleCount();
     if (idx <= TUNING_WHEELSET_COUNT + rimN && rimN <= 3)
         return kRimPrecio[idx - TUNING_WHEELSET_COUNT - 1];
-    return -1;
+    return TuningWheelSetPrecio(idx);   /* sets GLB del Hito 2 (12-16) */
 }
```

## Patch sugerido (tools/garage_test.c, contrato actualizado)

El assert actual (`GarageWsetPrecio(TUNING_WHEELSET_COUNT + 1 + rimN)
== -1`, líneas ~72-73) codifica el contrato viejo. Con el patch de
arriba, sustituir el bloque de monotonía/limites por:

```c
    /* sets GLB 12-16 con precio, monotonos, y -1 fuera de catalogo */
    Check("rin GLB 1 tiene precio",
          GarageWsetPrecio(TUNING_WHEELSET_COUNT + 1 + rimN) == 1600);
    Check("rin GLB 5 tiene precio",
          GarageWsetPrecio(TuningWheelSetCount()) == 2400);
    Check("monotono en sets GLB",
          GarageWsetPrecio(TuningWheelSetCount()) >
          GarageWsetPrecio(TUNING_WHEELSET_COUNT + 1 + rimN));
    Check("fuera de catalogo devuelve -1",
          GarageWsetPrecio(-1) == -1
          && GarageWsetPrecio(TuningWheelSetCount() + 1) == -1);
```

Los dos patches se aplican juntos (el test nuevo fallaría con el
garage.c viejo y viceversa).
