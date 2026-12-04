# Mundo abierto — diseño (BRAVO)

Documento de diseño del primer mundo abierto jugable. Regla de oro del plan
BRAVO: **nada se escala hasta que el prototipo de 1 tile funcione end-to-end**
(coche recorre 400 m sin atravesar el suelo ni flotar).

## 1. Objetivo y presupuesto de hardware

Máquina objetivo: Celeron 847 (2 núcleos, 1.1 GHz), 2 GB RAM, Intel HD 2000
(OpenGL 3.3). Restricciones del proyecto: C puro + raylib, geometría por
código, texturas horneadas (una difusa por material), cero PBR, cero
postproceso.

Presupuesto por frame (estimado inicial, **a medir** en el prototipo):

| Concepto | Presupuesto |
|---|---|
| Triángulos totales en pantalla | < 250.000 |
| Triángulos por chunk visible | < 40.000 |
| Draw calls por frame | < 100 |
| RAM de mallas del mundo | < 150 MB |
| FPS mínimos aceptables | 30 (60 deseable) |

## 2. Regiones

1. **Touge** (montaña): passes con horquillas, desnivel 300-600 m, taludes y
   muros. Vía de asfalto: **7.0 m**. ALFA confirmó escala final de coches
   (issue coord- #7): largo 4.4 m, ancho 1.79-1.98 m (mediana ~1.86 m) y
   recomienda 5.4-5.6 m para 2 carriles; se mantienen 7.0 m como margen
   generoso (coche cabe con ~2.5 m de aire por lado).
2. **Ciudad**: retícula de manzanas, calles de **8.0 m**. Queda para la
   siguiente sesión (retícula de manzanas no entra en el prototipo).
3. **Conexión**: la carretera de la touge desemboca en el anillo urbano.

Margen de colisión de muros: 1.15 m desde el borde del asfalto (mismo margen
que las pistas-GLB actuales).

## 3. Chunking

- Chunk = **256 x 256 m** de terreno (1 tile del prototipo = 1 chunk).
- Malla de terreno por chunk: rejilla de **2 m** por celda (129 x 129 vértices,
  32.768 triángulos). Coste asumido: el terreno es la geometría dominante.
- Cada chunk es un `Mesh` independiente con su `Model` (una textura de terreno
  compartida + color de vértice para niebla/tono). Descarga y carga bajo
  demanda cuando exista más de un chunk; en el prototipo hay uno solo.
- La carretera se genera **tallada en el terreno**: la spline de centro de vía
  (Catmull-Rom) define una elevación lisa `roadY(s)`; el terreno se deforma
  hacia esa elevación en un radio de 3.5 m (ancho de vía /2) y mezcla con el
  terreno natural en un hombrera de 8 m (smoothstep).
- Decorado por chunk: postes/guardarraíles cada 8 m (geometría por código) y
  lo que extraiga ALFA a `assets/decor/`.

## 4. Niebla y límite de vista

- Sin postproceso y sin shader propio: la niebla se hornea en **color de
  vértice** (mezcla hacia el color del cielo con la distancia, ~600 m de
  alcance). `ClearBackground(SKYBLUE)` ya usa ese cielo en gameplay.
- El chunk fuera del alcance de niebla no se dibuja (culling por distancia del
  chunk al coche) cuando haya más de uno.

## 5. Prototipo de 1 tile (alcance de esta sesión)

1 tile de 256 x 256 m con una touge corta de ~525 m transitable (objetivo
del plan eran ~400 m; la spline con 13 puntos de control y pendiente <= 7 %
entre ellos da 524.5 m, dentro del rango de aceptación 400-560 m):

- Terreno analítico: `h(x,z)` suma de senos suaves (colinas) + hombrera
  tallada por la carretera. La altura de juego se consulta con la **misma
  función analítica** que genera la malla (cero raycast: el coche no puede
  atravesar el suelo ni flotar por desajuste malla/consulta).
- Spline de vía: Catmull-Rom con horquillas suaves, elevación `roadY(s)` con
  pendiente máxima medida **10.4 %** en un tramo corto (límite de diseño 11 %).
- Asfalto: franja de quads a lo largo de la spline con textura de asfalto
  generada por código (ruido gris + línea central discontinua), UVs
  tileadas cada 10 m.
- Muros: colisión funcional por distancia lateral al centro de vía (radio
  4.65 m = 3.5 + 1.15), con guardarraíl visual de postes cada 8 m.
- Integrado como pista **"Mundo (prototipo)"** (tecla 0 / entrada 10 en el
  selector), reutilizando la API `Track*` existente: spawn sobre el asfalto
  orientado al sentido de la vía, altura/pendiente por la función analítica.
- Regresión cero: las 9 pistas TORCS y todos los estados del juego quedan
  intactos; el mundo es una pista nueva.

## 6. Presupuesto medido del prototipo

Números reales medidos en sandbox con el harness `tools/world_test.c`
(10 comprobaciones, todas en verde; WorldBuild cronometrado con `GetTime`):

| Concepto | Medido |
|---|---|
| Longitud de vía | 524.5 m (177 muestras cada 2 m) |
| Pendiente máxima | 10.4 % |
| Terreno (129 x 129 celdas de 2 m) | 32.768 triángulos |
| Asfalto (franja de 524.5 m) | 352 triángulos |
| Guardarraíl (postes cada 8 m, DrawCube) | ~130 cubos (12 tris/cubo) |
| **Total tile** | **33.120 triángulos de malla** |
| WorldBuild (generación completa) | 0.005 s |
| Desajuste malla/consulta de altura | 0.0000 (misma función analítica) |
| Muros | 11 impactos verificados a 4.65 m del centro |

Captura hero: `docs/verificacion/mundo/mundo_tile_hero.png` (render RLSW
software: canales R/B intercambiados respecto al juego real; captura corregida
en Y con `ImageFlipVertical`).

Cabezal: la generación completa del tile es 5 ms en sandbox (medición de
`WorldBuild`), sin asignaciones en caliente durante gameplay: `WorldHeightAt`
es O(N muestras de spline) por consulta con N ~ 177, ~6 consultas por frame.

## 7. Escalado a mundo completo (próximas sesiones, NO esta noche)

1. Más chunks: mismo generador, mundo = lista de chunks con culling.
2. Ciudad: retícula de manzanas sobre terreno plano, edificios Kenney.
3. Conexión touge-ciudad y bucle de regreso (el prototipo es punto a punto).
4. Decor de `assets/decor/` instanciado por chunk.
5. Streaming de chunks en un hilo si la generación bloquea (> 0.5 s).
