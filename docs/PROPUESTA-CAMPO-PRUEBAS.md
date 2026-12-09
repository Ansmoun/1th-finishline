# Propuesta: Campo de pruebas (aprobada por el admin, en espera)

Fecha: 2026-12-12. Estado: **DOCUMENTADA, NO IMPLEMENTAR TODAVIA** (el admin la
aprueba como rumbo; el trabajo inmediato son features pequenas).

## Problema

- El mundo abierto (Akagi) es un amplificador de bugs: 16 tiles de terreno,
  86x86 chunks con streaming, rehorneado dia/noche, trafico, edificios y
  secciones urbanas. Cada feature nueva se prueba contra todo eso a la vez.
- Iterar generacion de terreno sobre Akagi exige re-descargar los datos crudos
  (DEM/OSM viven fuera del repo, en `JPN_DATA_DIR`/`JPN_CACHE_DIR`).
- El costo de mantener el mundo jugable consume tiempo que las features
  necesitan.

## Decision

Retirar TEMPORALMENTE las rutas de la seleccion de mapas y construir un campo
de pruebas pequeno, procedural y sin datos externos. No es un borrado: es una
ocultacion reversible.

### 1. Ocultar rutas, no borrarlas

La seleccion es una tabla (`kTracks[]` en `src/track.c`). Se comentan las
entradas de Japon + S1-S6 (y "Mundo (prototipo)" si procede) detras de un
flag de compilacion. Codigo, assets y pipeline quedan intactos; reactivar es
una linea. Los eventos que apuntan a esas pistas simplemente no se arman.

### 2. Campo de pruebas = evolucion del "Mundo (prototipo)"

Base: `src/world.c` (terreno procedural pequeno, sin DEM ni OSM,
`WorldBuild/WorldHeightAt/WorldWallHit`). Secciones aisladas, estilo pista de
pruebas de fabricante:

| Seccion | Que aislamiento permite |
|---|---|
| Recta de frenada con marcas de distancia | Frenadas, ABS, reparto de freno |
| Skidpad circular | Drift: radio y angulo sostenido, circular de friccion |
| Slalom + chicane | Respuesta de volante, transferencia de carga |
| Tramo de montana corto con pendiente + carve de lecho | Prototipo barato de la logica de carve de `build_japon.py` (DEM procedural, sin datos externos) |
| Rampa/baches | Suspension (el caso que ya mide `phys_test`) |

### 3. Regla de flujo

Toda feature nueva se estrena en el campo; solo cuando pasa ahi se toca
Akagi. Akagi pasa a ser "release candidate", no banco de pruebas.

## Costos estimados

- Ocultar rutas: ~media hora.
- Campo version minima (recta + skidpad + carve): 1 jornada.
- Campo completo (5 secciones): 2 jornadas. Sin dependencias nuevas.

## Investigacion de soporte (por que el costo es bajo)

- El mundo NUNCA se pre-renderiza: los chunks se construyen proceduralmente
  en runtime desde los bins (streaming, 2 rehorneados/chunk/frame). Cambiar
  datos = el juego solo lo renderiza.
- Las rutas S1-S6 son fracciones del mismo bucle (`JaponSetSectionFrac`);
  cambiar gameplay de rutas no regenera nada.
- De los assets de Akagi, solo `roads.bin` y el carve del terreno dependen de
  la geometria de la ruta; edificios, vias secundarias y texturas son
  independientes.
- Precedente de rutas nuevas sin Akagi: `extract_haruna.py`/`fetch_haruna.py`
  (Haruna, circuito cerrado de 3 patas) ya escritos, sin assets construidos.
