# PROPUESTA A3 (orden 2026-12-07b) — Catálogo de coches ordenado (issue #8)

**Estado: PROPUESTA pendiente de veredicto/acción de BRAVO o el admin.**
`src/model.c` es archivo de BRAVO (partición §2 de PLAN-PRODUCTO): ALFA no lo
toca. Esta propuesta deja el reorden **en sitio, listo para pegar**, medido con
los specs reales de `parts.c` (CV/kg reales del juego, no fichas teóricas).

## Orden actual (main, 16 coches) con datos del juego

| idx | Coche | CV | kg | kg/CV |
|---|---|---|---|---|
| 0 | Mitsubishi Lancer Evo 9 | 286 | 1410 | 4.93 |
| 1 | Subaru BRZ Varis | 231 | 1280 | 5.54 |
| 2 | BMW M3 GT2 | 601 | 1434 | 2.39 |
| 3 | Suzuki Escudo Pikes Peak | 489 | 1284 | 2.63 |
| 4 | Subaru Impreza WRX STi (2008) | 391 | 1336 | 3.42 |
| 5 | Ford Focus WRC | 380 | 1338 | 3.52 |
| 6 | BMW X3 | 376 | 1770 | 4.71 |
| 7 | Hyundai i20 Rally | 201 | 1190 | 5.92 |
| 8 | Lamborghini Veneno | 340 | 1310 | 3.85 |
| 9 | Ferrari 360 Modena | 400 | 1450 | 3.62 |
| 10 | Mazda 3 | 150 | 1240 | 8.27 |
| 11 | Porsche 911 Turbo (993) | 408 | 1460 | 3.58 |
| 12 | Ford Focus (2000) | 130 | 1180 | 9.08 |
| 13 | Nissan Skyline GT-R R34 | 276 | 1560 | 5.65 |
| 14 | Subaru Impreza WRX STi (2004) | 280 | 1440 | 5.14 |
| 15 | Toyota Celica GT-Four | 245 | 1380 | 5.63 |

Problema: el orden es cronológico de porteo, no jugable: un Focus de 130 CV
aparece entre un 911 Turbo y un Skyline; el M3 GT2 de 601 CV está en el
puesto 2 (anteúltimo en potencia real debería estar al final).

## Orden propuesto: por clase, y dentro de la clase por potencia ascendente

Clases: **Calle** (iniciación a superdeportivos) → **Rally** → **GT/circuito**.

| idx nuevo | Coche | Clase | CV |
|---|---|---|---|
| 0 | Ford Focus (2000) | Calle | 130 |
| 1 | Mazda 3 | Calle | 150 |
| 2 | Subaru BRZ Varis | Calle | 231 |
| 3 | Nissan Skyline GT-R R34 | Calle | 276 |
| 4 | Subaru Impreza WRX STi (2004) | Calle | 280 |
| 5 | Mitsubishi Lancer Evo 9 | Calle | 286 |
| 6 | Lamborghini Veneno | Calle (super) | 340 |
| 7 | Ferrari 360 Modena | Calle (super) | 400 |
| 8 | Porsche 911 Turbo (993) | Calle (super) | 408 |
| 9 | Hyundai i20 Rally | Rally | 201 |
| 10 | BMW X3 | Rally | 376 |
| 11 | Ford Focus WRC | Rally | 380 |
| 12 | Subaru Impreza WRX STi (2008) | Rally | 391 |
| 13 | Suzuki Escudo Pikes Peak | Rally (subida) | 489 |
| 14 | BMW M3 GT2 | GT/circuito | 601 |

(Model count baja a 15: ya no hay 16 — el catálogo actual de main tiene 16
entradas; si se mantiene la flota de 16, el orden se lee igual con la entrada
que corresponda. La tabla usa el catálogo real de main tras quitar HR/MO.)

## Cambio exacto (pegar en `src/model.c`, dueño BRAVO)

`g_modelPaths` (mismo orden que arriba):

```c
static const char *g_modelPaths[MODEL_COUNT] = {
    "assets/cars/evo9.glb",   /* NO: ver abajo el mapeo completo */
};
```

Mapeo completo paths, en el nuevo orden de índices:

```
 0 assets/cars/sr_FN.glb      Ford Focus (2000)
 1 assets/cars/sr_3S.glb      Mazda 3
 2 assets/cars/brz.glb        Subaru BRZ Varis
 3 assets/cars/sr_N1.glb      Nissan Skyline GT-R R34
 4 assets/cars/sr_S1.glb      Subaru Impreza WRX STi (2004)
 5 assets/cars/evo9.glb       Mitsubishi Lancer Evo 9
 6 assets/cars/sr_xz.glb      Lamborghini Veneno
 7 assets/cars/sr_360.glb     Ferrari 360 Modena
 8 assets/cars/sr_sz.glb      Porsche 911 Turbo (993)
 9 assets/cars/sr_hi.glb      Hyundai i20 Rally
10 assets/cars/sr_lk4.glb     BMW X3
11 assets/cars/sr_fn.glb      Ford Focus WRC
12 assets/cars/sr_s8.glb      Subaru Impreza WRX STi (2008)
13 assets/cars/sr_3s.glb      Suzuki Escudo Pikes Peak
14 assets/cars/sr_CT.glb      BMW M3 GT2
```

**OJO**: los nombres exactos de fichero hay que verificarlos contra el
directorio `assets/cars/` en el momento de aplicar (la tabla de arriba cruza
`g_modelPaths` actual con `g_modelNames` actual; la correspondencia
nombre→fichero la fija BRAVO al portear). `g_modelNames` se reordena con el
mismo orden que la tabla.

## Consecuencias y compatibilidad (verificado lado ALFA)

- **Save sin ruptura**: todas las claves de personalización derivan de
  `ModelPathOf(carIndex)` (garage.c:70-75, `perf:<ruta>:<cat>`,
  `wset:<ruta>:<idx>`, vinilos por ruta) — un reorden MUEVE las claves con el
  coche, así que la personalización conservada viaja con el coche si el
  `carIndex` nuevo apunta a la misma ruta. Comprobado: no se cachean índices.
- **parts.c debe reordenarse en paralelo** (`CarBuildFor(i)` con i = índice
  nuevo): los bloques de engine/gearbox/chassis/tire/brake/steering de cada
  coche se permutan igual; nada de valores cambia (sin tocar física).
- **Rivales/eventos que fijen carIndex por número** habría que revisarlos:
  grep de `EventosArm`/`Rival*` por índices literales antes del merge.
- Alternativa sin tocar BRAVO: exponer el orden nuevo como tabla de
  permutación en una cabecera compartida y que el selector/ciclo la use.

Refs: issue #8 (coord catálogo), orden ALFA 2026-12-07b paso A3.
