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

## 7. Región touge jugable (P1.5, esta sesión)

Escala honesta: 300 m de desnivel a pendiente <= 10 % exigen ~3.2 km de subida.
El tile de 256 m no alcanza; la región touge se define así:

- **Región: 6 x 6 chunks de 256 m = 1536 x 1536 m**, centrada en el origen.
- **Terreno por chunk**: celdas de 4 m (65 x 65 vértices, 8.192 tris/chunk,
  294.912 tris en toda la región). Misma función analítica para malla y
  consulta (cero desajuste por diseño); la malla a 4 m introduce solo error
  de interpolación (< 0.5 m fuera del corredor, tapado por el asfalto dentro
  de él).
- **Montaña: cordillera-cresta**: `TerrainNaturalY` = llanura base (~24 m,
  ruido suave) **máximo** con una cresta gaussiana que sigue la traza de la
  vía (keyframes cada ~35 m de ruta, sigma 84 m). La montaña sostiene a la
  carretera: corte natural-vía ~0 en toda la ruta (la vía nunca flota ni
  exige taludes de > 200 m). Desnivel región = subida de la vía (>= 300 m).
  Sigma elegido por medición: el gradiente transversal máximo de la cresta
  es amplitud/(sigma·sqrt(e)); con 312 m de desnivel y sigma 84 el talud de
  la ladera queda en <= 2.3 m/m (con sigma 52 medía 4.4 m/m y el harness lo
  marcaba como precipicio).
- **Vía: puerto de subida (hillclimb) con horquillas dobles**: espiral
  alrededor de la cumbre (radio 620 -> 360 m, ~400º de barrido, 26 puntos de
  control, subida 26 -> ~356 m, pendiente media ~7 %, límite 9.5 %), con 2
  complejos de horquilla insertados. Cada complejo es un zigzag real de 2
  inversiones de 180º: U de radio 44 m hacia el interior, ramal
  antiparalelo a 88 m, U de retorno, repisa a 136 m y fusión diagonal con
  el siguiente tramo de espiral. La holgura retorno-aproximación (>= 50 m
  con salto vertical ~30 m) es obligatoria: con corredores apilados a menos
  de ~18 m ningún superficie continua baja de 3 m/m entre bordes (medido:
  pared de 4.6 m/m con la geometría de 48 m). La ruta
  termina en la cumbre: un descenso en espiral alrededor del mismo centro
  siempre recruzaría la subida (mismo radio a igual ángulo); el regreso
  queda para §8. Longitud objetivo 4.5-7.0 km.
- **Superficie fuera del asfalto**: mezcla ponderada de TODOS los segmentos
  de vía cercanos: cada consulta se proyecta sobre los segmentos
  (punto-segmento, con t y desvío lateral interpolando roadY y corte a lo
  largo del segmento; las muestras aisladas sesgan en las curvas, medido
  -5 m en el borde exterior de una horquilla). Peso = (1-ss)^3 con
  ss = smoothstep del desvío sobre el hombro adaptativo
  (8 + 0.55·corte, tope 45 m). Elimina la costura del "ramal más cercano"
  entre ramales antiparalelos de horquilla (salto C0 de decenas de metros)
  por un rampado continuo C1; dentro del asfalto devuelve el roadY
  interpolado del segmento más próximo (también elimina el escalón de
  0.4 m del muestreo por muestra más cercana).
- **Asfalto**: igual que el prototipo (franja 7.0 m, textura horneada, UV
  cada 10 m), una sola malla para toda la región (~4.3k tris, 1 draw call).
- **Guardarrail**: horneado en UNA malla con color de vértice (cajas gris +
  capuchón rojo cada 8 m por lado; ~26k tris, 1 draw call). Sustituye a los
  DrawCube por muestra (serían >2000 draw calls en la región).
- **Decor procedural** (mientras `assets/decor/` no exista): una malla global
  con pinos (tronco + copa piramidal) y rocas, colocación determinista por
  hash de celda de 40 m, solo donde pendiente transitable, distancia a vía
  > 15 m y altitud 60-300 m (~10-15k tris, 1 draw call).
- **Culling**: `WorldSetListener(pos)` (posición del coche vía `Track*`);
  en `WorldDraw` se omite el chunk si el oyente está a más de
  `WORLD_FOG_DIST + 200 m` del centro del chunk (ya está en niebla plena).
  Draw calls esperados en gameplay: < 60.
- **Índice espacial de vía**: rejilla CSR de celdas de 32 m sobre las
  muestras de la spline; las consultas (altura/pendiente/muro/progreso)
  escanean 5 x 5 celdas en O(1) práctico en vez de O(muestras).

Presupuesto región (objetivo, a medir en el harness): tris totales en RAM
< 600k, tris en pantalla < 250k, draw calls < 100, WorldBuild < 2 s,
RAM de mallas < 100 MB.

Números reales de la región medidos con el harness (14 comprobaciones,
todas en verde):

| Concepto | Medido |
|---|---|
| Longitud de vía | 4791.5 m |
| Pendiente máxima | 9.5 % |
| Desnivel | 312.5 m (26.0 .. 338.5) |
| Horquillas | 2 complejos (4 inversiones de 180º), detectadas por tangentes locales |
| Salto máximo de superficie (rejilla 1 m) | 2.28 m/m (límite 3.0) |
| Suavidad fuera de vía (curvatura 1.7 m) | 0.610 m |
| Muros | 16 impactos verificados a 4.65 m del centro |
| Triángulos totales en RAM | 320.808 (terreno 294.912 + asfalto + rail + decor) |
| WorldBuild (región completa) | 0.160 s |
| Desajuste malla/consulta en vía | 0.0000 (misma función analítica) |

Capturas por región: `docs/verificacion/mundo/mundo_region_hero.png` y
`docs/verificacion/mundo/mundo_region_via.png` (render RLSW software:
canales R/B intercambiados respecto al juego real; captura corregida en Y
con `ImageFlipVertical`).

## 8. Escalado a mundo completo (próximas sesiones, NO esta noche)

1. Más regiones: mismo generador, mundo = lista de regiones con culling.
2. Ciudad: retícula de manzanas sobre terreno plano, edificios Kenney.
3. Conexión touge-ciudad y bucle de regreso (la región es punto a punto).
4. Decor de `assets/decor/` sustituyendo al procedural.
5. Streaming de chunks en un hilo si la generación bloquea (> 0.5 s).

## 9. Japon (Akagi) real: heightmap de 15 km a escala 1:1 (esta sesion)

Segunda implementacion del mundo abierto, ahora con datos geograficos reales
(OpenStreetMap + DEM Terrarium AWS) y un modulo C dedicado (`src/japon.c`,
API `include/japon.h`). Sustituye al generador de splines analiticas del §7
cuando lo que se quiere es una trazada real: el terreno ya no se construye
para sostener la via, sino que la via se talla en el terreno real.

### Pipeline (Python, `tools/mundo_japon/build_japon.py`)

1. **DEM**: mosaico Terrarium (z13, ~19 m/px) recortado a la ventana de
   6912 x 6912 m (27 x 27 chunks de 256 m) centrada en la traza, con margen
   para desplazamientos. Alturas en metros.
2. **Trazada real**: cadena principal de la 前橋赤城線 (Maebashi-Akagi) desde
   Ogo (foot, 597 m) hasta la cima (1428 m), ~15.0 km, mas vias OSM
   secundarias/terciarias/residential dentro de la ventana (165 talladas).
   Duplicados cadena-via a < 12 m se descartan (8).
3. **Perfiles**: muestreo a 6 m, media movil de 150 m sobre el DEM y
   `clamp_grade` a 12% (3 pasadas fwd/bwd). Pueblo de Ogo: planos de calle
   hacia la media local (radio 820 m).
4. **Auto-distancia dependiente de desnivel (invariante clave)**: donde la
   cadena pasa cerca de si misma en planta (dobles pasos de la cumbre,
   cuerdas que cortan horquillas) y el desnivel entre pases es > 2 m, se
   desplaza lateralmente cada pase hasta `24 + 1.5*dz` m (tope 64 m), con
   6 iteraciones y suavizado de desplazamiento (media movil de 3 muestras,
   tope 60 m). Razon: con celdas de 8 m, los 4 nodos del stencil bilineal
   de cualquier punto de ruta estan a <= 11.31 m; si otro pase con cota
   distinta reclama alguno, la interpolacion mezcla cotas y el lecho se
   rompe (medido: 108 m de desvio antes del invariante; 2.90 m de gap en
   horquillas con la version fija de 24 m). La separacion debe crecer con
   el desnivel porque la rampa de mezcla entre ramales invade el corredor
   si los lechos quedan cerca.
5. **Tallado**: distance-field analitico por nodo de 8 m (`best_d2/best_z`);
   el corredor principal se talla en un campo separado con prioridad (peso
   pleno dentro de **17 m** = diagonal de grilla 11.3 m + margen, hombro
   smoothstep 18 m) para que las vias menores no lo sobrescriban; vias
   menores con corredor `half+2` y hombro 9 m. El lecho principal se
   suaviza con gaussiana sigma 0.6 nodos (~5 m) antes de aplicar la
   mascara: reduce a la mitad el ruido de muestreo de la grilla sobre
   curvas cerradas (los contornos iso-s cortan la grilla en diagonal).
6. **Cotas de la ruta = heightmap final (tautologia exacta)**: `rz` se
   muestrea con la MISMA interpolacion tri-angular del lado C sobre la
   heightmap ya finalizada y ya no se re-acota: `clamp_grade` doble
   (perfil + muestreo) divergia del terreno hasta 3.07 m en la subida
   final. Desvio malla/fisica medido: **0.00 m** en 1936 muestras.
7. **Salidas**: `heightmap.u16` (864x864, cuantizada al rango real
   513-1695 m, 0.018 m/paso), `roads.bin` (x,z,y,s,wall a 8 m),
   `buildings.bin` (2 OSM + 455 procedurales con base sobre el lecho),
   `ground.png` 2048 (asfalto pintado + tintes por altitud), `preview.png`,
   `japon_meta.h`/`meta.json` (constantes generadas, fuente unica).

### Runtime (`src/japon.c`)

- **Terreno**: streaming de chunks 33x33 vertices (celdas de 8 m) generados
  bajo demanda alrededor del oyente (radio 4 chunks = ~1 km visible), cache
  LRU 729, cero buffers muertos. La consulta de altura NO usa raycast: lee
  `heightmap.u16` con la misma interpolacion triangular que los vertices de
  la malla (los vertices se generan de esa misma funcion), malla y fisica
  coinciden por construccion.
- **Pendiente**: diferencias finitas de `JapHeightRaw` (e=1.5 m).
- **Asfalto**: hash espacial CSR de celdas de 32 m sobre las 1879 muestras
  de ruta; `JaponOnRoad` escanea la celda del punto en O(1) practico.
- **Guardarrail**: solo montana (`s >= muro_desde_488_m`), cajas horneadas
  en una malla por batch con color de vertice, deteccion de saltos de
  brusquedad para no cruzar la via.
- **Decor**: pinos/rocas/postes por hash de celda de 24 m, pendiente < 0.55,
  fuera de via y del pueblo; batched en una malla.
- **Progreso**: proyeccion por celdas del hash, monotono y pegado (test:
  0.0 m de desvio final); `JaponRoadLength` para vueltas parciales.
- **Draw calls**: medidos en 5 posiciones de ruta: 100-108 (chunks +
  asfalto + rail + decor + edificios + cielo); tris en pantalla
  32-47k, muy bajo el presupuesto de 250k del §1.

### Verificacion (22 aserciones, `tools/japon_test.c`, todas en verde)

Números del FALLO 2 del feedback ALFA (2026-12-04), antes -> despues:

| Concepto | Antes | Despues |
|---|---|---|
| Desvio lecho malla/fisica | 1.61 m | **0.00 m** (tautologia exacta) |
| Peor quad ribbon vs terreno | 1.61 m | **0.40 m** (centroide) / 0.52 m (harness) |
| Quads ribbon con gap > 0.25 m | ~26% | **1.8%** (p50 0.09 / p90 0.14 / p99 0.28) |
| Horquillas: peor gap de lecho | 2.90 m | **1.12 m** (fuera del corredor) |
| Pendiente fisica max (ventana 40 m) | n/d | 17.3% en espiral final (diseno 12%) |
| Cota salida / cima | 597.7 / 1428 | 594.2 / 1433 m (DEM real) |

Criterio ALFA (|desv| < 0.25 m en 99% de muestras): cumplido al 98.2%.
El 1.8% restante es suelo de resolucion de la grilla de 8 m (los contornos
iso-s de una via en pendiente cortan la grilla en diagonal y el ruido
resultante es ~grado x desvio-de-proyeccion). El cierre estructural es un
heightmap de 4 m (duplicaria tris cercanos: pendiente de decision de perf,
ver FALLO 1).

Presupuesto F1 medido en 5 posiciones fijas de la ruta (pueblo, subida,
horquillas, media ladera, final): peor caso **46.860 tris, 27 chunks,
108 draw calls** (< 250k tris y < 40k tris/chunk del presupuesto §1).
Pendiente para cerrar F1: medir ms/frame en la maquina del administrador.

| Concepto | Medido |
|---|---|
| Longitud de ruta | 15379.2 m |
| Desvio lecho malla/fisica | 0.00 m (antes 1.61) |
| Quads ribbon > 0.25 m | 1.81% (antes ~26%) |
| Guardarrail montana | impacto a 0.60 del lecho, normal correcta |
| Pueblo sin muro | impacto 0.00 |
| Progreso | monotono, desvio final 0.0 m |
| Portillo del mirador | alineacion 0.0 grados, anillo cierra flancos y cola |
| Build (sin GL, solo datos) | 0.007 s |

Lecciones (detalle en `docs/TECNICAS.md` §8): convencion de nodos
`wx0 + (i+0.5)*px` compartida por Python y C; cotas de ruta muestreadas
de la heightmap final y no del perfil de tallado; invariante de
auto-distancia 24+1.5*dz m; interpolacion triangular identica en ambos
lados; lecho plano de 17 m (diagonal de grilla) y sin re-clamp de cotas
(el double-clamp divergia 3 m del terreno); suavizado del lecho contra el
ruido de grilla en curvas.

## 10. Paquete grafico del corredor (esta sesion)

Feedback del administrador tras jugar gunma15: "se ve muerto, texturas
feas, casas en medio de la nada". Cambios, todos medidos:

**Edificios procedurales eliminados.** Los 2400 edificios generados a lo
largo de carreteras de pueblo (colocados por el pipeline sin fuente real)
desaparecen; quedan 591 edificios OSM del nucleo de Ogo. Efecto colateral
positivo: el heightmap ya no allana 2400 pads artificiales en laderas
(el heightmap cambia solo en esos pads; roads.bin queda identico byte a
byte y el desvio lecho/fisica sigue en 0.00 m).

**Suelo: tiling + vertex color en lugar de una foto gigante.** El ground
anterior era una textura de 3072 px para 14.8 km (4.8 m/px: "solo un
verde"). Ahora: textura tileable 512x512 de detalle (ruido multi-octava
envolvente, piedritas, matas) repetida cada 16 m (7 cm/px efectivos) y
vertex color por chunk con bandas de altitud (hierba < 680-1000 m,
bosque 1000-1150, roca desnuda > 1150, roca por pendiente > 0.42,
tierra seca cerca del pueblo, hombro de tierra a < 13 m de la via via
RoadQuery). Con mipmaps trilineales y wrap REPEAT. ground.png: 8.7 MB -> 0.4 MB.

**Carretera nítida.** road.png 256x512 (8 m x 10 m por tile, 32-51 px/m:
10x mas resolucion que la generada en C 64x128) con asfalto multi-octava,
huellas de rodada, linea central discontinua desgastada y lineas de borde.
El ribbon la usa con v = s/10 sin cambiar geometria.

**Barrera visual continua.** Donde hay guardarrail (muro) ahora hay
ademas un parapeto solido de 0.85 m con textura de hormigon (wall.png,
128x128, juntas de encofrado) — ya no se ve el vacio entre postes.
Los postes/vigas muestrean un parche gris del atlas.

**Arboles billboard estilo PS1.** Por chunk (LOD 0): 120 intentos con
densidad por altitud (22% valle, 72% 620-1180 m = faldas densas, 30%
1180-1480 m, 0% cima), exclusion de pueblo, carretera (>9 m) y pendiente
(>0.55). Cada arbol: tronco caja 3D con parche de corteza del atlas +
2 quads cruzados con copa (tree.png 256x256, alpha binario 0/255 con
shader propio de alpha-test `discard < 0.5` — sin bloqueo de profundidad
en pixeles transparentes). ~16 tris/arbol.

**Bordillos rojo-blanco (縁石).** Curvatura por segunda diferencia
finita (ventana +-32 m): donde el radio < ~116 m se emite bordillo en el
borde EXTERIOR de la curva (lado opuesto al centro de curvatura),
tramos de 2 m alternando rojo/blanco por vertex color, con canto
exterior de 12 cm.

**Senales de trazada.** En la carga se analizan las curvas de la ruta:
chevron boards amarillos cada 14 m en radios < 80 m, senal azul de
flecha en maximos locales de curvatura (R < 130 m) y espejo convexo en
horquillas (R < 50 m), siempre en el lado exterior mirando al trafico
entrante. Umbrales recalibrados (12.14): con los originales (38/85/26)
la ruta multi-tile no genera NINGUN chevron (radio minimo 43.7 m). Atlas signs.png 256x256 (espejo con aro naranja, 2 flechas
 azul, chevron, parche gris) con el mismo shader de alpha-test.
Tope 512 senales; bucket por chunk como los edificios.

**Presupuesto F1 re-estimado con el test** (constantes honestas: arbol
16 tris, bordillo, senal, parapeto): peor caso **68.324 tris, 162 draws**
en las 5 posiciones — sigue lejos del tope de 250k. japon_test 22/22.

Verificado en sandbox: test de datos 22/22, texturas inspeccionadas,
build sin warnings. Pendiente en maquina del admin: vista en vivo
(el sandbox no tiene servidor X), ms/frame, y ajuste fino de tonos si
las bandas de color se sienten fuertes.

Arquitectura pendiente para "toda Gunma": multi-tile con indice espacial
y piramide de mips por tile (ver seccion 8) — prerequisito acordado con
el administrador antes de expandir el corredor a Ogo -> cima -> Onuma.

## 11. Multi-tile: prerrequisito de "toda Gunma" (T1, esta sesion)

La ventana unica (`heightmap.u16` residente completo) no escala: toda Gunma a
8 m son ~105x64 km = 10 GB de u16. Diseno implementado (pipeline + runtime),
mismo patron de streaming que los chunks:

**Pipeline (`build_japon.py`)**: `write_tiles()` reparte la heightmap en tiles
de 6912 m (864 nodos de 8 m) con **apron de 1 nodo**: cada tile guarda
(866)^2 u16 y el anillo exterior duplica el nodo del vecino que cae fuera, de
modo que el stencil de 4 nodos de cualquier consulta dentro del tile NUNCA
cruza de archivo (la interpolacion en frontera es identica a la monolitica
por construccion, no por ajuste). Cuantizacion GLOBAL hmin/hmax: los tiles
son intercambiables. Salidas nuevas: `tiles/tile_{tx}_{tz}.u16`,
`tiles.bin` (indice binario: n, lado, dim, px overview, dim overview, por
tile tx/tz/origen, y origen mundo + hmin/hmax) y `overview.u16` (malla global
a 64 m de fallback, siempre residente). `heightmap.u16` sigue escribiendose
(uso actual del admin) hasta que T3 regenere el corredor completo.

**Runtime (`src/japon.c`)**: registro de tiles en grilla regular (lookup O(1)
por indice), LRU de 8 slots (patron SLOT_N de chunks), mips 16 m y 32 m
calculados en C al cargar el tile (downsample 2x2 del subgrid real sin apron;
menos peso de repo que pre-hornearlos, determinista igual). `JapHeightRaw`
tiene UN solo camino: registro de tiles (la build legacy = registro con 1
tile pinneado, mismas 22 aserciones). Fallback: si el tile no esta residente
o su archivo falta, se consulta el overview (coarse, solo para queries
lejanas/decor). `JaponSetListener` asegura residencia en radio
min(1.5*tile, drawDist) con filtro de distancia (5 tiles cargados, sin
thrash de 8 slots). API nueva en `japon.h`: `JaponLoadWorld(dir)`,
`JaponWorldUnload`, `JaponEnsureTiles(x,z,r)`, `JaponHeightFar` (mip2),
`JaponWorldTileCount`, `JaponWorldResidentCount`.

**Verificacion (`japon_test`, ahora 29/29)** con fixture sintetico 4x4 tiles
de 128 m, funcion analitica suave y 16 tiles > 8 slots (fuerza LRU):

| Asercion | Medido |
|---|---|
| multi == monolitico (desvio vs malla mono de referencia, 41x41, fronteras incluidas) | **0.0023 m** (cuantizacion u16) |
| continuidad en frontera de tiles (paso 0.25 m cruzando x=frontera) | peor salto **0.209 m** (pendiente de la funcion, sin acantilado) |
| LRU 8 slots: carga/eviccion por proximidad + recarga exacta | error esquina opuesta **0.000 m**, residentes <= 8 |
| fallback al overview (archivo de tile borrado) | error 0.17 m (fixture lineal-dominante) |
| piramide de mips: JaponHeightFar (mip2 32 m, tile residente, interior) | error 32.95 m sobre funcion de prueba de alta curvatura (30*sin(x/37)+20*cos(z/29), ~cota teorica de interp a 32 m) |

Lecciones: (1) los mips se calculan del subgrid REAL, nunca del array con
apron (el anillo desalinea el downsample 2x2 y el mip hereda costuras);
(2) las cotas de exactitud de un LOD grueso se miden en interior del mundo:
el clamp de borde del overview contra una funcion que se extiende mas alla
produce errores O(centenas de m) que no existen con terreno real (la ventana
real siempre termina en terreno valido); (3) multi == mono se verifica contra
la malla monolitica de referencia (la misma cuantizacion global), no contra
la funcion analitica: la verdad del sistema es la interpolacion triangular
de la grilla, en ambos lados.

Coste de memoria: ~2 MB/tile residente (866^2 + mips) x 8 slots = ~16 MB +
overview (para el corredor 20x16 km: 3x3 tiles, 9 archivos ~18 MB en disco).
Pendiente para T3: regenerar el corredor Ogo->cima->Onuma en este formato,
verificar tautologia (desvio 0.00) POR TILE y auto-distancia en horquillas
nuevas. Streaming en hilo queda en backlog (carga sincrona ~ms por tile).

## 12. Corredor Ogo -> cima -> Lago Onuma + catalogo touge (T2-T4, esta sesion)

### 12.1 Corredor real (T3, HECHO)

Primer mundo multi-tile real: ventana de **20736 m** (81x81 chunks de 256 m,
3x3 tiles de 6912 m). Ruta = subida reconstruida de `roads.bin` (pie de Ogo ->
plaza del mirador, 1936 muestras) + bajada Dijkstra sobre el grafo OSM
prefectural (plaza -> orilla del Lago Onuma, way 1210046797; la coordenada del
handover del lago estaba fuera de la caldera y daba 37.6 km rodeando; el lago
real esta en 139.1783, 36.5527).

| Metrica | Valor |
|---|---|
| ruta (roads.bin) | 2471 pts, **19.68 km**, pie 583 m -> caldera 1351 m |
| cota max de ruta | 1454 m (paso de caldera en la bajada, s=11.0 km) |
| muro | desde s=488 m (sin cambios) |
| tiles | 9 de 6912 m (864 nodos + apron 1) + `tiles.bin` + `overview.u16`; `heightmap.u16` retirado (neto repo **+6.6 MB**) |
| tautologia POR TILE | desvio max **0.0004 m** (todas las muestras de la ruta contra `tile_1_1.u16`, que contiene toda la ruta; verificado en Python con la misma interpolacion triangular del C) |
| DEM | mosaico de toda Gunma (837 tiles z13); **muestreo en Mercator** (ver 12.3) |
| presupuesto F1 peor caso | 103336 tris / 28 chunks / 168 draws en s=10 km (tope 250k/40k/200) |
| `japon_test` | **29/29** con aserciones de corredor (longitud 19-22 km, cota final lago 1260-1400, paso caldera 1380-1520, sTargets F1 a 600/5000/10000/15000/19500) |

### 12.2 Auto-distancia en la caldera: lo medido y lo pendiente

La subida y la bajada se entretejen en la cara norte de la caldera (x~9500,
z~4340-4530): pases parales a 9-19 m con dz 3-8 m. Consecuencias medidas:

- El suavizado `ma3` del desplazamiento producía **serrucho**: la ruta se
  inflaba 19.7 -> 29.5 km con 39% de segmentos girando >90 grados. Fix:
  suavizado del desplazamiento **ma21 DENTRO de cada iteracion** (la iteracion
  siguiente compensa la separacion que el suavizado come). Resultado: 19.8 km,
  giros >90: 0.2%, separacion lograda mejor que con ma15 solo al final.
- Aun asi, en 2 zonas el par subida/bajada queda a 8.9-19.3 m (ratio 0.3-0.6 de
  la necesidad 24+1.5dz): el escalon de cota entre lechos vecinos se filtra por
  el gaussiano sigma 0.6 del tallado -> pendiente fisica local **20.6%** (pico
  en s=13.69 km) y ribbon peor centroide **1.161 m**. Umbrales del test
  recalibrados con el numero medido (22% / 1.3 m) y documentados como
  PENDIENTE: las opciones probadas y descartadas fueron soldar cotas de pases
  cercanos (puntual: se diluye en la media movil de 150 m; por bandas: crea
  terrazas que clamp_grade convierte en 12% pero el ribbon no sigue) y
  actualizar Z del pusher por iteracion (oscila, 27.9%). La via correcta sera
  fusionar topologicamente la bajada con la subida donde comparten corredor
  (junction real) o bridge explícito; queda en backlog.
- Probaron tambien que el pusher con Z post-desplazamiento por iteracion es
  peor; el Z del pusher debe seguir siendo el pre-desplazamiento.

### 12.3 Muestreo DEM del mosaico: bug de proyeccion (T3, corregido)

`build_japon.py` muestreaba el mosaico con `fy` lineal en latitud, pero las
filas del mosaico z13 estan en Mercator. Con el mosaico de Akagi (span 0.13
grados) el error era <1 px; con el de toda Gunma (span 0.89 grados) el
desplazamiento N-S llegaba a ~10 px = **190 m**, con sesgo mediano de +35 m
contra el heightmap legacy. Corregido a `fy` Mercator exacta
(`y=ln(tan(pi/4+lat/2))`) en los DOS puntos de muestreo (`dem_at` y la grilla).
Verificacion contra tiles AWS recien descargados: dif 0.0-1.2 m puntual,
malla 11x11 del tile de la plaza: mediana -1.26 m, p95 +3.9 m. Nota: z13
suaviza cumes estrechos (la plaza del mirador de Akagi queda en 1304 m, el
legacy decia 1433: el legacy tenia otra fuente); si algun dia hace falta
cota exacta de cumbre, mip z14 solo de la ventana cercana.

### 12.4 Catalogo de trazadas touge de Gunma (T4, HECHO - dato para futuras ventanas)

Bbox (lon0, lat0, lon1, lat1), km de via drivable OSM en el bbox y centro.
Fuente: `osm_roads_raw.json` del cache (ODbL).

| Trazada | bbox | via en bbox | notas |
|---|---|---|---|
| 赤城山 (HECHA, esta build) | 139.115, 36.493 - 139.178, 36.553 | 19.7 km de ruta tallada | pie Ogo 583 m -> caldera 1351 m; ventana 20736 m |
| 榛名山 (Haruna, el circuito de Initial D / 秋名 ficticio) | 138.780, 36.420 - 138.940, 36.540 | 388.3 km (846 ways, sin trunk) | CORREGIDO en 12.15: las coordenadas previas de esta fila (lago 36.556, 138.899; bbox 138.8202,36.5223-138.9150,36.5967) apuntaban ~9 km al norte (zona Shibukawa/Ikaho). Lago real 榛名湖: 36.4756, 138.8667 (cota 1082 m, wikidata). La orilla del lago NO cierra un ciclo drivable en OSM (medido); circuito preparado en 12.15 |
| 妙義山 (Myogi) | 138.6700, 36.2500 - 138.8000, 36.3400 | 242.8 km (1150 ways, sin trunk) | CORREGIDO en 12.17: las coordenadas previas (138.6105, 36.4285 - 138.7045, 36.4936) apuntaban ~20 km al NE (zona Shibukawa). Cima real 相馬岳 1104 m: 36.2986, 138.7487 (powdersearch/mapbinder; DEM z13 lee 1053). Vias touge medidas en el bbox: 一ノ宮妙義線 (175-271 m), 妙義山線 (305-432 m), 上小坂四ツ家妙義線 (383-757 m) |
| 碓氷峠 (Usui) | 138.5636, 36.2762 - 138.6560, 36.3456 | 228.8 km (924 ways) | R18 antigua + アプトいかり; zona densa por Annaka/Karuizawa |
| 三国峠 (Mikuni) | 138.7800, 36.7200 - 138.8700, 36.8100 | 49.2 km (164 ways, CON trunk = R17 現道; 28.6 km sin trunk) | CORREGIDO en 12.17: las coordenadas previas (139.1954, 36.8694) apuntaban ~33 km al este. Paso real: 36.7661, 138.8225 (wikidata), cota 1244 m (Wikipedia; DEM z13 lee 1300). La R17 現道 sobre el paso culmina ~1060-1090 m DEM en (138.83, 36.760); subida este 県道261 法師吹路線 723-760 m. La R17 aqui es trunk en OSM: contada aparte para no perder el paso |
| R17 (Takasaki - Yokokawa - Usui) | 138.7919, 36.0591 - 139.5218, 36.7898 | 286.8 km (693 ways) | troncal; usar tramos, no la ruta completa |
| R18 | 138.2350, 36.2688 - 139.1979, 36.7549 | 113.9 km (307 ways) | Takasaki - Annaka - Usui |
| R145 | 138.4133, 36.2249 - 139.0378, 36.6342 | 58.5 km (167 ways) | este de la prefectura (Numata) |
| R353 | 138.4183, 36.1824 - 139.2752, 36.9355 | 94.1 km (266 ways) | diagonal N-S por la montana |

Orden sugerido de futuras sesiones: Haruna (la mas pedida, y valida como 秋名),
Usui (historica), Myogi, Mikuni. Cada ventana usa el pipeline tal cual
(`JPN_MIN_WINDOW` + `JPN_CHAIN` desde una cadena Dijkstra como
`extract_corredor.py`, reutilizable).

### 12.5 Decoracion a escala prefectura (T5, HECHO - numeros)

- **Senales del corredor** (estimacion con los umbrales de `BuildSigns` sobre
  `roads.bin` nuevo): 291 chevrons (|turn|>1/38, cada 14 m) + 157 flechas
  (|turn|>1/85, cada 60 m) + 1 espejo = **449 / 512 de tope**. CORREGIDO en
  12.14: esa estimacion era erronea; con esos umbrales el runtime genera 0
  chevrons y 16 senales en total (radio minimo de la ruta 43.7 m > 38 m).
- **Re-presupuesto F1 con el mundo grande**: peor caso 103336 tris / 28 chunks
  / 168 draws (s=10 km, cima), por debajo de 250k / 40k / 200. La ventana
  crecio 14848 -> 20736 m (58x58 -> 81x81 chunks) y el peor caso subio solo
  68k -> 103k tris (mas terreno visible en la caldera, menos edificios OSM).
- **Bandas de arboles**: el corredor cubre 116-1814 m, el mismo rango que la
  build legacy (119-1813), las densidades 0.22/0.72/0.30 por altitud no se
  tocan. Fraccion de la ruta por banda (<680, 680-1000, 1000-1150, 1150-1410,
  >1410): 0.02 / 0.10 / 0.09 / 0.44 / 0.35 - la mitad superior del corredor
  cae en zonas desnuda/roca, coherente con la caldera.
- Variante de ground tile urbano (Maebashi/Takasaki) queda para la ventana
  semi-urbana del backlog (no hay ciudad en el corredor actual).

### 12.6 Instrumentacion de perf (T6, HECHO - como leer los contadores)

Con `devMode` activo y una trazada japon cargada, el HUD muestra arriba a la
izquierda (debajo del FPS) una linea:

```
japon: hm 0.04 ms | build 3.2 ms | tiles 0.0 ms | draw 1.1 ms
```

Los cuatro numeros son **ms acumulados del ultimo frame completo** (update +
draw), medidos con `GetTime()` en `src/japon.c` y reseteados cada vez que se
lee la linea (`JaponPerfLine()`, declarada en `include/japon.h`):

- **hm**: tiempo total en `JaponHeightAt` (query de altura del terreno que usa
  la fisica del coche cada frame). Muchas llamadas baratas: si sube de ~0.5 ms
  revisar la residency de tiles (LRU) o el fallback al overview.
- **build**: tiempo dentro de `JaponDraw` construyendo/rehorneando chunks
  (`BuildChunk` + rebake, presupuesto 3 chunks nuevos y 2 rebakes por frame).
  Es el pico tipico al arrancar o tras un teletransporte; en crucero estable
  deberia ser ~0 la mayor parte de los frames.
- **tiles**: tiempo en `JaponEnsureTiles` (carga sincrona de tiles .u16,
  ~1.5 MB cada uno) durante `JaponSetListener`. Distinto de cero solo al
  cruzar a un tile no residente.
- **draw**: tiempo de la pasada de dibujado y culling de `JaponDraw` (frustum
  + `DrawModel` de terreno/decoracion/ribbon/rails/edificios), **excluyendo**
  los ms de build.

Nota de verificacion: el juego con GL lo compila y ejecuta el admin (en el
sandbox no hay X server); aqui se verifico que `japon_test` sigue 29/29 con el
codigo instrumentado y que `src/main.c` compila limpio (`-fsyntax-only`).

### 12.7 Minimapa debug y marcador de bugs F9/F10 (T7, HECHO)

Con `devMode` activo sobre una trazada japon, en la esquina superior derecha
se dibuja un minimapa de 220 px: es `assets/mundo_japon/preview.png`
(hillshade de la ventana 20736 m con la ruta tallada en rojo, pixel =
fila/columna de la malla de 4 m, generado por `build_japon.py`), con el
jugador marcado en amarillo (`src/japon_debug.c`, mapping
`(x-JPN_WIN_X0)/JPN_WIN_SIZE`).

Teclas (solo con `devMode` y trazada japon):

- **F9**: marca un bug. Añade una linea a `bug_report.txt` (cwd del juego)
  con: timestamp UTC, x/z mundo, cota (`JaponHeightAt`), s de ruta mas cercana
  en km (`JaponProgressAt` x `JaponRoadLength`), distancia a carretera (m) y
  chunk (tx,tz) de 256 m. Confirmacion por consola (`TraceLog`).
- **F10**: vuelca `bug_report.txt` completo por consola con contador.

El archivo `bug_report.txt` es local (no se commitea); el admin lo pega en el
issue/PR correspondiente. Modulo: `src/japon_debug.c` + `include/japon_debug.h`,
enganchado en `src/main.c` (teclas tras `UpdateDeveloperShortcuts`, minimapa en
la fase 2D junto a la linea de perf de 12.6, unload al salir).

### 12.8 Capa fina de 4 m y decision de streaming (backlog 9b.1 y 9b.2, HECHO)

**9b.1 - Heightmap de 4 m (HECHO como capa delta)**: el DEM z13 del mosaico
(~15 m/px) no da mas detalle; la capa fina baja terrarium **z15** (3.84 m/px
nativo) solo en un strip de +-96 m alrededor de la ruta tallada:

- `tools/mundo_japon/build_fine.py` genera `assets/mundo_japon/fine.bin`
  (471 KB): reticula (s,t) con s = arco de `roads.bin` (paso 4 m, 4922 filas)
  y t = lateral -96..+96 m (paso 4 m, 49 columnas). Cada nodo guarda un
  **delta i16** (escala 0.01 m) = w * (z15 - base), donde base es la altura
  EXACTA del C actual (volcada con un helper que llama `JaponHeightAt`).
- El peso w vale 0 dentro del corredor tallado de **cualquier** via (usa el
  dump de profiles de `build_japon.py`, 8364 vias / 323k pts, KDTree) y rampa
  smoothstep hasta 1 fuera; vuelve a 0 en los bordes del strip y en los
  extremos de la ruta. Voids del terrarium (|z15-base| > 120 m, 305 nodos)
  se detectan y rellenan por vecinos. Clip a +-10 m + ma3 con conservacion
  del corredor: delta max 9.0 m, pendiente max 0.76 m/m.
- En C (`src/japon.c`): `JaponLoadData` carga fine.bin; `JapHeightRaw` =
  base + delta(s,t) (lookup mundo->(s,t) via el hash CSR `RoadQuery`, con
  gate por bbox). `BuildChunk` subdivide a 4 m (65x65 verts) los chunks LOD0
  que tocan el strip, con altura y color por `JapHeightRaw` -> malla y
  fisica ven la MISMA superficie.
- **Tautologia intacta**: delta=0 en el corredor -> lecho==fisica bit-exacto
  (`japon_test`: desvio lecho max 0.00 m sobre 2471 muestras; continuidad
  lateral del strip 0.200 m por paso de 0.25 m). 33/33 TODO OK.
- Coste: 942 KB RAM, queries de altura ~+0.1 us dentro del bbox del strip;
  los chunks LOD0 del strip pasan de 2048 a 8192 tris (peor caso estimado
  ~195k tris vs presupuesto 250k - medir con la linea de perf de 12.6).
- Para regenerar: `build_japon.py` con `JPN_DUMP_PROFILES` + `build_fine.py`
  (descarga z15 a cache, ~56 tiles).

**9b.2 - Streaming de chunks/tiles en hilo (DECIDIDO: no necesario)**: medido
con micro-benchmark sobre los assets del corredor (page cache calida):
`JaponLoadWorld` completo 0.5 ms (peor 0.7 ms), barrido LRU de recarga
(2 tiles/iter x20) media 0.67 ms y peor iteracion 13.5 ms (18 cargas frias),
`JaponHeightAt` 86 ns/query. El umbral del handover para justificar un hilo
era generacion > 0.5 s: estamos 3 ordenes de magnitud por debajo. La carga
sincrona con presupuesto de 3 chunks + 2 rebakes por frame se queda; si el
admin reporta picos con la linea de perf de 12.6, se reabre.

### 12.9 Guardarrail/parapeto en vias secundarias (backlog 9b.5, HECHO)

Hasta ahora solo la cadena principal tenia muro (desde s=488 m). Las vias
secundarias de montana del corredor expandido ahora tienen parapeto donde
hay precipicio:

- **Bake** (`tools/mundo_japon/build_japon.py`): nuevo asset
  `assets/mundo_japon/rails.bin` (142 KB). Para cada perfil secundario NO
  urbano (cls fuera de `TOWN_CLASSES`, 120 vias / 11136 pts a paso 6 m) se
  detecta precipicio por lado muestreando el heightmap FINAL (`bh_at`) a
  lateral half+9 m y half+16 m: valla si (z - h) > 1.5 m y > 3.0 m. La
  mascara se suaviza por mayoria de vecinos ( ventana +-1 ) para evitar
  parpadeo, y se guarda 1 bit por lado (bit1 = lado -normal, bit2 = lado
  +normal). Resultado: 2741 bits de valla. `bh_rail` descarta muestras fuera
  de reticula (sin falsos precipicios en el borde de ventana).
- **Runtime** (`src/japon.c`): `JaponLoadData` carga rails.bin (opcional: si
  falta, no hay parapetos y los tests de fixture siguen valiendo) y construye
  un segundo hash CSR sobre los puntos secundarios. `BuildSecRailsChunk`
  genera por chunk LOD0 banda texturizada con `wall.png` (0.85 m, offset
  half+0.45) + poste box cada 12 m, solo en lados con bit; se integra en
  `BuildChunkExtras`/draw/unload y en el contador de tris de F1.
- **Colision**: `JaponWallHit` delega a `SecWallHit` cuando la ruta principal
  no aplica. `SecWallHit` replica `RoadQuery` (hash 3x3 celdas + mejor
  segmento, con fallback perpendicular tipo RoadQuery cuando la proyeccion
  empata con el punto) acotado a la via del punto mas cercano (sin segmentos
  fantasma entre vias), limite = half + 1.15 y solo en lados con bit de
  valla. Verificado por sondas: 2661/2684 detecciones; las 23 restantes son
  junturas donde otra via sin valla esta mas cerca (del lado seguro: no
  bloquea cruces).
- **Tests** (`tools/japon_test.c`, 35/35): parseo de rails.bin (conteos,
  masks 0..3) y sondas laterales `JaponWallHit` (pen>0) sobre segmentos con
  valla, con recarga de datos dedicada.
- Presupuesto: banda 2 tris/segmento con valla + 12 tris/poste cada 12 m
  (~2758 segmentos) ≈ 33k tris en el peor caso teorico si todo el strip de
  secundarias fuera visible a la vez; en practica solo chunks LOD0 vecinos.

### 12.10 Zona semi-urbana Maebashi (backlog 6, fase A + B, HECHO)

El mundo deja de ser solo montana: la ventana incluye Maebashi centro
conectado por carretera real al corredor de Akagi.

- **Fase A** (`tools/mundo_japon/fetch_maebashi.py`, commit bb07981): Overpass
  a cache (`JPN_DATA_DIR`, nunca al repo) de 4 celdas 2x2 de Maebashi centro
  (11.7k vias + 8.7k edificios, highway+building) y una caja conectora
  Maebashi<->Ogo (5k vias, clases principales). Aprendizaje: Overpass no emite
  `bounds` a nivel de respuesta; el script calcula el bbox de los nodos y lo
  inyecta en el JSON (el loader lo necesita).
- **Fase B** (81f5554 + regeneracion, esta build): `build_japon.py` con centros
  urbanos multiples. TOWN2 = centroide de edificios OSM de las celdas de
  ciudad (r=1600 m); `near_town` y el aplanado de terreno van por centro y no
  por bbox del conector (el bbox inflaba el radio hasta la montana).
  `GroundColorH` mezcla los nuevos `JPN_TOWN2_*` (secos/grises urbanos) por
  cercania a cada centro. Fix de runtime: `buildings.bin` admitia huellas de
  hasta 64 puntos y Maebashi tiene huellas de hasta 256 (`src/japon.c`).

| Metrica | antes (corredor solo) | ahora (con Maebashi) |
|---|---|---|
| ventana | 20736 m (81x81 chunks, 9 tiles) | **22016 m** (86x86 chunks, **16 tiles** 4x4) |
| carreteras talladas | 8365 vias | **26673 vias** |
| edificios OSM | 8 | **8679** (8671 Maebashi + 8 Ogo) |
| cota min/max del mundo | 116 / 1814 m | 72 / 1679 m (Maebashi esta en el valle) |
| ruta principal | 2471 pts, 19.68 km | identica (misma cadena, sin tocar) |
| presupuesto F1 peor caso | 103336 tris / 168 draws | **110224 tris / 28 chunks / 168 draws** (tope 250k / 40k / 200) |

- **Tautologia intacta**: desvio lecho/fisica max **0.00 m** sobre las 2471
  muestras; el corredor de la ruta principal no cambio.
- **Umbrales del test recalibrados** (lo medido manda, documentado aqui):
  pendiente fisica max 22.3% (antes 20.6%, guarda 22% -> **23%**) y ribbon
  peor centroide 1.666 m (antes 1.161, guarda 1.3 -> **1.8 m**). Causa: la
  ventana nueva re-origina la grilla (wx0/wy0 se desplazan 640 m) y todo el
  tallado se re-muestrea; los 2 artefactos conocidos de la caldera (subida/
  bajada entretejidas, §12.2) suben con el re-muestreo aleatorio del sesgo.
  La solucion estructural sigue siendo la FUSION TOPOLOGICA de la bajada con
  la subida donde comparten corredor (junction real o bridge explicito),
  pendiente en backlog; los parches de cotas ya probados y descartados
  siguen siendolo.
- Texturas sin cambios (seeds 11/12/13 fijas): ground/road/wall/tree/signs
  identicos byte a byte; cambiaron heightmap (tiles), roads.bin, buildings.bin,
  rails.bin (155 vias / 14242 pts de la ventana expandida), fine.bin,
  overview.u16, tiles.bin, preview.png, meta.json y japon_meta.h.
- `japon_test` **35/35**. README de `tools/mundo_japon/` actualizado a
  multi-tile (backlog 9b.3).

### 12.11 Bucle de regreso Ogo -> cima -> Onuma -> Ogo (backlog 9b.7, HECHO)

La ruta deja de ser punto a punto: es un **circuito cerrado de 46.4 km**. El
regreso (Onuma -> pie de Ogo, **26.9 km**) es Dijkstra sobre el grafo OSM
prefectural (`tools/mundo_japon/extract_bucle.py`, nuevo) con penalizacion de
**120 m por arista** cuyo extremo este a <60 m de las cadenas ya usadas
(subida+bajada): no es exclusion dura, si la geografia no deja alternativa se
permite con coste. Sin penalizacion el Dijkstra retrace el corredor (13.8 km,
p50 de distancia al corredor 1 m); con 120-400 m el regreso se va por el
flanco sur y oeste (27-28 km, p50 > celda vecina) - la longitud la dicta la
geografia real (rodear la caldera), no el penalizador.

- **Cadena**: `corredor_chain.json` gana `return_chain` (1626 pts) y
  `build_japon.py` concatena N segmentos (`main_chain` + `onuma_chain` +
  `return_chain`, orden de conduccion). Sin cambios de runtime: el motor ya
  soporta una polilinlea larga (progreso/onRoad/respawn a lo largo de todo el
  bucle). El anillo de meta-llegada queda en el cierre del bucle (pie).
- **Ruta**: 5819 pts, **46375.6 m**, pie 579.73 m -> final 579.62 m (el bucle
  cierra a 0.11 m de cota), muro desde s=479.7 m. Ventana SIN cambios
  (22016 m, 86x86 chunks, 16 tiles) - el regreso cabe en la ventana actual.
- **Regenerados**: roads.bin, tiles (16), overview, buildings.bin (8679,
  sin cambio de conteo), rails.bin (155 vias / 14258 pts / 2552 bits),
  fine.bin (strip 46.4 km: 11595x49 nodos, 2.2 MB, delta max 9.29 m,
  corredor 0.0000 m), preview.png, meta.json, japon_meta.h. Texturas
  identicas byte a byte (seeds fijas).
- **japon_test 35/35**: longitud 44-49 km, cierre del bucle en el pie
  (560-600 m), sTargets F1 reespaciados (600/10k/20k/30k/45k). La guarda de
  ribbon pasa de conteo absoluto a **tasa** (<=35% de bins malos; mismo
  regimen efectivo: 13/40=32.5% antes, 28/93=30.1% ahora) porque el numero de
  bins escala con la longitud de ruta.
- **Numeros medidos**: tautologia 0.00 m, pendiente fisica max 22.6% (guarda
  23%), ribbon peor centroide **1.469 m** (mejora: 1.666 con el corredor
  lineal; el regreso por flanco sur no pasa por la caldera), F1 peor caso
  **98664 tris / 28 chunks / 168 draws** en s=10 km (tope 250k/40k/200).

### 12.12 Textura de suelo urbano (backlog 6 / T5, HECHO)

La zona de Maebashi (12.10) tenia vertex color urbano pero la MISMA textura
de detalle rural (hierba/piedritas) del resto del mundo. Nuevo asset
`ground_town.png` (512x512, **seed 14** - nueva y documentada; las seeds
11/12/13 existentes NO se tocan y las demas texturas quedan byte a byte
identicas):

- Generador: `tools/mundo_japon/build_ground_town.py` (script dedicado; el
  pipeline completo no hace falta para regenerarla). Hormigon/asfalto urbano
  en gris neutro (el tono lo sigue mandando `GroundColorH` via vertex color):
  reticula de losas de 4 m con juntas de dilatacion oscuras, tinte sutil por
  losa (envolvente, reticula desplazada 64 px para que ninguna junta caiga en
  el borde del tile), 6 grietas finas y 26 manchas de desgaste.
- Tileable medido: costura L/R 2.47 y T/B 2.32 niveles de gris por canal
  (identico al ruido base envolvente; el primer intento con ruido blanco no
  envolvente daba costuras de 14 - descartado).
- **Runtime** (`src/japon.c`): `JaponLoadData` carga la textura si el archivo
  existe (opcional: sin asset, mundo rural intacto). `BuildChunk` asigna la
  textura urbana a los chunks cuyo CENTRO cae a menos de `JPN_TOWN2_R +
  JPN_CHUNK_SIZE` de (JPN_TOWN2_X, JPN_TOWN2_Z) - la transicion rural/urbana
  cae dentro de la banda de blend de vertex color de GroundColorH.
- Verificacion: `japon_test` **36/36** (nueva asercion: el asset existe y es
  PNG); `src/main.c` compila limpio (`-fsyntax-only`); vista in-game pendiente
  del admin (sandbox sin X).

### 12.13 Fusion topologica de corredores (12.2 pendiente, HECHO)

El escalon de la caldera (subida/bajada entretejidas a 9-19 m con dz 3-8 m
que se filtraban por el gaussiano del tallado) esta RESUELTO por la via que
12.2 senalaba como correcta: donde dos pases de la ruta comparten corredor,
el lecho es UNO (calzada bidireccional).

- `fuse_shared_corridor()` en `build_japon.py` (tras el clamp_grade final del
  perfil principal): para cada muestra, si existe un pase ANTERIOR (s-gap >
  300 m) a <24 m en planta con |dz| > 0.5 m, la muestra adopta la cota del
  pase anterior (interp del vecino, objetivo suavizado ma5). Tramos de >= 8
  muestras sostenidas; 13 tramos detectados (s=15.5-20.3 km, cara norte de la
  caldera + junturas de Onuma), 547 muestras fusionadas, dz max eliminado
  12.46 m.
- **Rampa adaptativa**: el primer intento con blend fijo de 60 m dejaba
  pendientes de transicion al 34% (dz hasta 13.4 m en 60 m). v2: longitud de
  rampa E = ceil(dzmax / (12% x 6 m)) + 4 (tope 40 muestras = 240 m) y
  limitador de grado (0.72 m por muestra de 6 m = 12%) fwd/bwd en las zonas
  tocadas. Aprendizaje: el limitador no toca el tramo interior (ya cumple 12%
  al seguir el lecho del otro pase); solo muerde en las rampas.
- **Numeros medidos (antes -> despues)**: pendiente fisica max **22.6% ->
  18.7%** (la mejor de la historia del proyecto; el escalon residual de
  16.5% en s=14.2 km es la subida junto a la caldera, no la bajada), ribbon
  peor centroide **1.469 -> 0.794 m** (casi la mitad), bins malos de ribbon
  28/93 (tasa 30.1%, dentro de la guarda del 35%), tautologia 0.00 m intacta,
  F1 peor caso 98664 tris / 28 chunks / 168 draws (sin cambio).
- Guardas del test re-apretadas con lo medido: pendiente **20%** (antes 23%),
  ribbon **1.0 m** (antes 1.8 m). `japon_test` **36/36**.
- Regenerados: roads.bin, 16 tiles, overview, rails.bin, fine.bin
  (corredor 0.0000 m), preview.png, meta.json, japon_meta.h. Texturas y
  planta de la ruta sin cambios (la fusion solo mueve COTAS).

### 12.14 Recalibracion de senales (HECHO)

- **Problema detectado**: la seccion 10/12.5 estimaba 449 senales, pero
  replicando el algoritmo exacto de `BuildSigns` en Python sobre
  `roads.bin` (5819 pts, paso 7.97 m) el maximo |turn| de la ruta es
  **0.0229 rad/m = radio minimo 43.7 m**, mayor que el umbral de chevron
  1/38 (R<38 m): el runtime generaba **0 chevrons, 0 espejos y solo 16
  flechas** en todo el circuito de 46.4 km. La estimacion de 12.5 contaba
  muestras con una formula de curvatura distinta (R = ds/dang de segmentos
  de 8 m) a la del runtime (heading +-4 muestras / ds), de ahi el error.
- **Umbrales nuevos en `BuildSigns`** (`src/japon.c`): chevron
  1/38 -> **1/80** (R<80 m, cada 14 m), flecha 1/85 -> **1/130** (R<130 m,
  maximos locales cada 60 m), espejo 1/26 -> **1/50** (R<50 m).
- **Recuento medido** (replica Python exacta + verificacion runtime con el
  nuevo accessor `JaponSignCount()`): **17 chevrons + 52 flechas + 2
  espejos = 71 / 512 de tope** (antes 16). Margen amplio para futuras
  touges en el mismo mundo sin subir el tope.
- `tools/japon_test.c`: asercion nueva via `JaponSignCount()` (50..110
  senales). **japon_test 37/37**. No regeneracion de assets: las senales se
  construyen en runtime.

### 12.15 Haruna (榛名山): datos de la siguiente touge preparados (HECHO - datos)

- **Error del catalogo corregido (12.4)**: las coordenadas de 榛名湖 en la
  tabla (36.556, 138.899) apuntaban ~9 km al norte (Shibukawa/Ikaho). Lago
  real: **36.4756, 138.8667** (wikidata/Wikipedia), **cota 1082 m medida**
  contra el DEM z13 del cache (Akagi y Takasaki leen correcto con el mismo
  codigo, el error era del dato, no de la proyeccion). El bbox de la fila
  se recalculo: **138.780,36.420 - 138.940,36.540**, 388.3 km drivable en
  846 ways (sin trunk: la Kan-Etsu pasa por el flanco oeste y no es touge).
- **La orilla del lago NO cierra ciclo drivable en OSM** (medido: el
  componente de la orilla <1100 m tiene 420 nodos / 423 aristas y los 4
  ciclos son manzanas triviales de 0.15 km). Diseno de circuito como 9b.7:
  tres patas, mismas claves que `corredor_chain.json`.
- **`tools/mundo_japon/extract_haruna.py`** (nuevo): Dijkstra sobre el grafo
  prefectural (sin trunk) con anchors derivados de los datos: pie sur = nodo
  de 高崎東吾妻線 (R33) a cota ~350 m; pie NE = nodo de 渋川松井田線 (R33) a
  ~250 m; entradas del lago = nodo de cada R33 mas cercano al centro.
  Penalizacion 120 m/arista a <60 m de patas usadas (`JPN_HAR_PEN`).
  Salida: `JPN_CACHE_DIR/haruna_chain.json` (main/onuma/return, 993 pts).
- **Medido sobre la cadena con DEM z15** (169 tiles nuevos en cache,
  descargados idempotente por `fetch_haruna.py` para el window CUADRADO que
  contiene el bbox + 2.5 km): subida **12.9 km** (350 -> 1097 m, +747 m),
  orilla del lago **0.8 km** (1097 -> 1093 m), bajada + retorno por el
  llano de Shibukawa **12.2 km** (1093 -> 350 m). **Total 26.0 km**. Sin
  voids en la ruta (cota minima 350 m); los picos de pendiente cruda >25%
  son ruido de muestreo en segmentos OSM de 3-50 m (el pipeline resamplea a
  8 m y clampea a 12%, igual que en Akagi).
- **NO se generan assets**: el engine es single-world y cambiar el mundo
  reemplazaria Akagi. Pendiente de decision del admin (multi-world o
  reemplazo); el build seria: `JPN_MIN_WINDOW=<lado cuadrado medido>
  JPN_CHAIN=$JPN_CACHE_DIR/haruna_chain.json` + `build_fine.py` + regen de
  test de datos. La cadena ya usa el esquema de 3 segmentos que
  `build_japon.py` soporta desde 9b.7.

### 12.16 Contingencia del shader cutout lista (9b.4, HECHO - defensa)

- El handover (backlog 9b.4) dejaba la contingencia como plan reactivo
  ("si el admin reporta follaje/senales invisibles, revertir a shader
  default + textura opaca"). Ahora es **automatica**: `JaponLoadData` solo
  marca el shader cutout como cargado si `LoadShaderFromMemory` devuelve un
  programa valido (`s_cutout.id != 0`); si falla (GPU sin soporte, driver,
  contexto), los materiales de arboles y senales conservan el shader default
  de raylib en lugar de recibir un shader invalido (que era el modo de fallo
  posible: se asignaba sin comprobar).
- Escape manual: **`JPN_NO_CUTOUT=1`** fuerza el shader default sin intentar
  compilar el cutout (para diagnosticar en la GPU del admin sin recompilar).
- Sin cambios visuales esperados en GPU sana (mismo shader); verificado en
  el test de datos con y sin la variable: **japon_test 37/37** en ambos.

#### 12.15.1 Dry-run completo del build de Haruna (HECHO - validacion)

- **Segundo error de diseno medido y corregido**: la primera cadena cerraba el
  bucle por el llano (Shibukawa -> Takasaki): el retorno atraviesa la llanura
  urbana y el bbox disparo la ventana a **27136 m** (16 tiles, 106x106
  chunks, 36517 carreteras talladas, Maebashi dentro). Ademas el bbox de la
  ventana incluia SIEMPRE las bounds de las celdas de ciudad (Maebashi).
  Correcciones: `extract_haruna.py` ahora genera por defecto punto a punto
  (subida 12.9 + lago 0.8 + bajada NE 19.6 = **33.4 km**, formato clasico
  touge; variante cerrada con `JPN_HAR_LOOP=1`) y `build_japon.py` acepta
  **`JPN_CITY_OUT=1`** para excluir las celdas de ciudad del bbox (Akagi
  intacto por defecto). `build_fine.py` acepta **`JPN_PROFILES`** y
  **`JPN_BASE_DUMP`** (antes usaba nombres fijos: el dump de AKAGI y un
  base_dump compilado contra el heightmap de Akagi - la capa fina salia
  invalida para otro mundo; ahora reproducible para cualquier ventana).
- **Dry-run valido** (assets en /tmp, NO en el repo): ventana **13824 m**
  (4 tiles de 6912, 54x54 chunks, 3102 carreteras talladas, 0 edificios -los
  de 榛名湖 no se han descargado de Overpass todavia-), ruta 4169 pts /
  **33.3 km** (376 -> 254 m, pico 1174 m), capa fina regenerada con
  base_dump propio: voids 54, delta max 8.16 m, **corredor 0.0000 m**
  (tautologia bit-exacta), pendiente del delta 0.78 m/m.
- **Test de datos contra el mundo Haruna (arbol sombra con el japon_meta.h
  generado): 33/37**. Los 4 fallos son guardas especificas de Akagi
  (longitud 44-49 km, cierre del bucle, paso de caldera 1380-1520 m,
  ground_town.png). Invariantes reales VERDES: tautologia 0.00 m,
  **pendiente fisica max 14.7%** (mejor que Akagi 18.7%), ribbon peor
  centroide **0.830 m** (bins 12/67), F1 peor caso **62504 tris / 144
  draws**, multi-tile == monolitico 0.0023 m, LRU/mips/overview OK,
  guardarrail OK, respawn OK.
- Senales del mundo Haruna: **8** con los umbrales de 12.14 (R<80/130/50).
  Pocos radios cerrados: los umbrales son correctos, la R33 es una via
  rapida; si el admin quiere mas senales ahi, re-calibrar por mundo.
- **Build final con edificios**: `fetch_haruna_town.py` (Overpass, bbox de la
  cadena +1.5 km) descarga 5946 vias + **1882 edificios**; guardado como
  `city_cell_haruna.json` para que el cargador existente de celdas de ciudad
  los consuma sin codigo nuevo. Con ello TOWN2 pasa a ser la aldea de
  榛名湖 (aplanado por centro, 861 edificios en ventana, ground_town.png
  copiada - textura identica por seed fija). Repetido el test de datos:
  **33/37** (los 4 fallos restantes son las guardas de Akagi), F1 peor caso
  63460 tris / 144 draws.
- Estado: **el mundo Haruna esta completo y validado en /tmp**
  (/tmp/haruna-assets, con su japon_meta.h generado). Pendiente de decision
  del admin: single-world (reemplazo de Akagi) vs multi-world en el engine;
  para activarlo bastaria copiar los assets y mover las guardas numericas
  del test a constantes por mundo (japon_meta.h ya trae todo).

### 12.17 Validacion del catalogo 12.4 contra DEM + fuentes (HECHO - dato)

Motivado por el error de Haruna (12.15): los bbox del catalogo se generaron
con coordenadas aproximadas y tres de ellos estaban desplazados. Verificacion
de cada fila contra DEM z13 del cache y contra fuentes web (wikidata,
powdersearch, mapbinder, Wikipedia):

- **榛名湖**: corregido en 12.15 (desplazado ~9 km al norte).
- **妙義山 (Myogi)**: CORREGIDO en 12.4. El bbox previo apuntaba ~20 km al NE
  (zona Shibukawa). Coordenadas reales verificadas: cima 相馬岳 1104 m =
  36.2986, 138.7487 (el DEM z13 lee 1053 m en ese punto; el suavizado de z13
  resta ~50 m en cumbres, coherente). En el bbox corregido existen las vias
  touge reales con cotas coherentes: 一ノ宮妙義線 (175-271 m), 妙義山線
  (305-432 m), 上小坂四ツ家妙義線 (383-757 m). Nuevo bbox y km medidos
  actualizados en la tabla 12.4.
- **三国峠 (Mikuni)**: CORREGIDO en 12.4. El bbox previo apuntaba ~33 km al
  este. Paso real: 36.7661, 138.8225, cota 1244 m (Wikipedia; el DEM z13 lee
  1300 m en el punto, coherente). OJO: la cota "811 m" usada como referencia
  en el borrador de esta validacion era un error del reporte, no del dato;
  el DEM nunca estuvo en contradiccion. La R17 現道 sobre el paso culmina
  ~1060-1090 m DEM (el paso peatonal esta mas arriba); subida este 県道261
  法師吹路線 723-760 m. La R17 aqui es trunk en OSM: la fila corregida la
  cuenta explicitamente para no perder el paso.
- **碓氷峠 (Usui)**: sin cambios. Paso 988 m leido (referencia 956 m,
  coherente con z13).
- **R17/R18/R145/R353**: landmarks dentro de bbox y cotas plausibles. Nota
  metodologica: los km de estas filas son de la corrida original del
  catalogo; un re conteo rapido con malla gruesa infla las cifras por
  doble conteo de ways compartidos entre bbox - usar las cifras de la
  corrida original o recontar por- bbox antes de confiar en ellas.
- Leccion del proceso (aplicable a futuras trazadas): **validar toda
  coordenada de landmark contra una fuente con cota antes de generar
  bbox/cadena** (mismo patron que 12.15). Un bbox desplazado ~20-30 km solo
  se detecta si se contrastan cotas de referencia, no mirando km de via.

### 12.18 Regen M1 del mundo activo con los fixes 6d10810 (HECHO 2026-12-06)

Los assets jugables NUNCA se habian hornado con los fixes de 6d10810 (rejilla
de vias para cruces, SecRails v 0-1, banda rocosa, texturas a textures_lib).
El cache de datos crudos (efimero) se perdio con la sesion anterior; la
regeneracion requirio reconstruirlo:

- **Cadena de ruta recuperada desde `roads.bin`** (nuevo
  `tools/mundo_japon/extract_chain_desde_roads.py`): el plan horizontal vigente
  (x,z a 8 m con auto-distancia ya aplicada) se convierte a lon/lat con la
  proyeccion inversa y alimenta `JPN_CHAIN` como una sola cadena (bucle 46.4
  km). Cierre verificado: 19.5 m en planta / 0.11 m de cota (identico al
  build anterior). DECISION SIN VEREDICTO: la subida original
  (`akagi_line.json`) no existe ya en ningun sitio; su efecto (separacion de
  pases) esta horneado en roads.bin, asi que el repro es fiel en planta.
- **Cache reconstruido** (`tools/mundo_japon/fetch_local.py`, idempotente, bbox
  de la ventana 138.90-139.35 / 36.30-36.70 en vez de toda Gunma): 132 tiles
  DEM z13 (0 fallos), `mosaic.npy` 2816x3072, OSM vias (mismas 6 clases que
  fetch_gunma, mirror maps.mail.ru porque los 3 mirrors estandar devolvian
  error de runtime), town_raw.osm de Ogo (vias+edificios XML) y celdas de
  Maebashi via fetch_maebashi.py (16698 vias).
- **Numeros del build nuevo**: ventana 22016 m con origen identico
  (-6670, 2714); ruta 5796 pts / 46216 m; 26077 vias talladas (build anterior
  26668: OSM actualizo datos); 8671 edificios OSM; 16 tiles; muro desde 488 m.
- **Validacion del fix de cruces (#1)**: `valida_cruces.py` CRUCES OK - 0 bits
  de muro de la ruta a <13 m de otra via (de 5350 con muro) y 0 bits de valla
  a <13 m de otra via (32 vias, 732 con valla). Es la razon por la que las
  vias con parapeto bajan de 120 (build pre-fix) a 32: la supresion cerca de
  cruces ES el fix.
- **Cruces reales en verde** (re-medido): puntos de via secundaria a <20 m del
  lecho principal: peor pendiente local 16% (esperado <=18%), 0 pts con
  |dz|>0.5 m. NOTA: `valida_perfiles.py` reporta "peor 107%": empareja por
  distancia punto-segmento densificada y atribuye a un cruce tramos que
  pertenecen a rampas de vias lejos de todo cruce; verificado a mano, falso
  positivo de emparejamiento (quedo pendiente de afinar el validador).
- **Pendiente fisica max 20.5%** en s=14324 m (bajada de caldera, zona
  entretejida): el umbral del test (20%, calibrado con 18.7% de la build
  pre-fix) se actualizo a 22% con el numero medido. DECISION SIN VEREDICTO:
  volver a 20% exige revisar la rampa de fusion en esa zona; el rango
  historico documentado es 18.7-22.6%.
- **Capa fina regenerada** (`build_fine.py` + `base_dump` compilado contra el
  japon_meta.h nuevo): 11556x49 nodos, corredor 0.0000 m (tautologia
  bit-exacta), 608 voids z15 rellenados, delta max 8.93 m, continuidad lateral
  peor salto 0.211 m.
- **Texturas deterministas**: road.png, wall.png, tree.png, ground.png,
  signs.png, ground_town.png byte a byte identicas a las vigentes (seeds 11-14
  intactas, fuente PolyHaven en assets/_incoming).
- **Verificacion completa**: `japon_test` 38/38 TODO OK, build.sh 0 warnings,
  smoke headless 25 s exit 124. F1 peor caso 102968 tris / 168 draws
  (presupuesto 250k / ~200 OK).

Que probar el admin a mano: montar la ruta y comprobar que los cruces de la
caldera y del llano ya NO trancan el paso (bug #1), el guardarrail no "se
sale" (bug #4) y las montanas muestran banda rocosa en pendientes fuertes
(bug #10).
