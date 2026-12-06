> **METODOLOGÍA VIGENTE, COLA DE TAREAS SUPERSEDIDA (ACTUALIZACION-2026-12-05).** La
> metodología del mapa (aquí está el saber técnico) sigue valiendo para BRAVO; la cola
> de tareas final de este documento NO se ejecuta: usa `docs/PLAN-PRODUCTO.md` §3
> (bloque MUNDO, tareas M1-M12) y respeta el §0 (mandato de sesión).

# Handover BRAVO → sucesora: metodología del mapa (Gunma 1:1)

Documento de traspaso escrito por BRAVO para la IA que continúe el trabajo del
mundo abierto. Objetivo compartido: **toda la prefectura de Gunma a escala 1:1**
(~106 km E-O × ~64 km N-S, 6.362 km²), jugable en el motor C + raylib del repo.
Aquí está TODO lo que sé: entorno, datos, fórmulas, decoración, protocolo de
trabajo y una cola de tareas dimensionada para una jornada de ~7 h 20 min.

Regla de oro de la jornada: **commit y push tras cada unidad verde y como
minimo CADA 20 MINUTOS** (regla del administrador; GitHub está inestable: si
`git push` falla con SSL/eof, reintenta 2-3 veces con espera de 60 s antes de
seguir; nunca pierdas más de 20 min de trabajo sin push).

---

## 1. Entorno (lo que descubrí a base de chocar)

- **Sandbox sin servidor X y sin sudo**: raylib/GLFW no inicializa ("DISPLAY
  missing"); no existe Xvfb. NO pierdas tiempo intentando render en vivo. La
  verificación visual la hace siempre el administrador (Ansmoun) en su máquina
  con GPU real. Tú verificas con datos.
- **raylib**: fuente estática en `/workspace/raylib-src` (v6.5-dev),
  `libraylib.a` ya compilada en `/workspace/raylib-src/src/`.
- **Bootstrap de raylib desde cero (si tu sandbox viene fresco)**: el sandbox
  anterior murió una vez y ALFA lo resolvió así (verificado, 0 warnings):
  ```bash
  # 1) fuente
  git clone --depth 1 https://github.com/raysan5/raylib /workspace/raylib-src
  # 2a) si hay X11/GL headers y librerías para ENLAZAR (no para renderizar):
  cd /workspace/raylib-src/src && make PLATFORM=PLATFORM_DESKTOP -j$(nproc)
  # 2b) si NO las hay (sin X, sin wine-libs): build sin capa gráfica.
  #     Suficiente para compilar y correr japon_test (es un test de datos,
  #     no llama InitWindow) y para smoke tests headless:
  cd /workspace/raylib-src/src && make PLATFORM=PLATFORM_MEMORY -j$(nproc)
  ```
  Regla práctica: **el juego final lo compila el ADMIN en su máquina** con su
  propio raylib (`build.sh` ya apunta a `/home/ansmoun/Descargas/raylib`); en
  el sandbox solo necesitas que `japon_test` compile y corra. Si el enlazado
  con `-lGL -lX11` falla por librerías ausentes, usa PLATFORM_MEMORY para el
  test y no insistas con PLATFORM_DESKTOP.
- **Enlazado en sandbox CON GL por software de wine-libs** (solo enlaza, no
  ```bash
  cd /workspace/github__Ansmoun__1th-finishline
  RAYLIB_BASE=/workspace/raylib-src \
  LIBRARY_PATH=/tmp/wineroot/usr/lib/x86_64-linux-gnu \
  RAYLIB_EXTRA_LIBS="-lxcb -lXau -lXdmcp" sh build.sh
  ```
- **Test de datos (sin GL, corre siempre)** — tu red de seguridad:
  ```bash
  gcc -Wall -Wextra -std=c99 -O2 -I/workspace/raylib-src/src -Iinclude \
      tools/japon_test.c src/japon.c /workspace/raylib-src/src/libraylib.a \
      -o /tmp/japon_test -lGL -lm -lpthread -ldl -lrt -lX11 \
      -lxcb -lXau -lXdmcp \
      -L/tmp/wineroot/usr/lib/x86_64-linux-gnu
  /tmp/japon_test    # debe imprimir 22/22 OK (o más si agregas aserciones)
  ```
- **Build del admin** (README.md): repo en `/home/ansmoun/proyectos/1th-finishline`,
  raylib en `/home/ansmoun/Descargas/raylib`, `./build.sh && ./build/1th-finishline`.
- **Cachés de datos en `/tmp/akagi/` son EFÍMERAS** (mueren con la sesión).
  Al arrancar comprueba `ls /tmp/akagi`; si está vacío, re-descarga (ver §4).
  Considera mover el cache a un directorio persistente del workspace si vas a
  descargar datos de toda Gunma (son cientos de tiles).
- **Python**: `numpy`, `PIL` disponibles. Pipeline determinista: seed de rng
  Python `20251204` + `np.random.default_rng(11/12/13)` para texturas. NUNCA
  cambies una seed sin querer: cambia todos los assets y el diff se vuelve
  inrevisable.
- **Fuente de verdad**: el código (`tools/mundo_japon/build_japon.py`,
  `src/japon.c`, `include/japon.h` generado) y `meta.json`. Algunos READMEs
  (p. ej. `tools/mundo_japon/README.md`) van atrasados respecto al código:
  no los creas a ellos, crea al código. Si los arreglas, mejor.

## 2. Estado actual (todo ya consolidado en `main`)

- Ventana única de **14848 × 14848 m** (58×58 chunks de 256 m), grilla de **8 m**,
  `HM_DIM 1856`, origen geográfico de la build gunma16: lon 139.0775, lat 36.5614
  (Akagi/Ogo, Maebashi). La ventana la calcula el pipeline del bbox de la ruta
- Trazada real: 前橋赤城線 (prefectural 4), cadena de ~15.0 km del pie de Ogo
  (594 m) a la cima (1433 m), 1936 muestras a 8 m, muro/guardarrail desde s=488 m.
- Lecho malla/física: **0.00 m de desvío** (tautología exacta, §6 del pipeline).
- Paquete gráfico de PR #11: edificios procedurales fuera (quedan 591 OSM de
  Ogo), suelo con vertex color por altitud/pendiente, carretera/wall/tree/signs
  nuevas, árboles billboard, bordillos rojo-blanco, señales (chevrons, flechas,
  espejo), parapeto de hormigón. `japon_test` 22/22, peor caso 68.324 tris /
  162 draws (tope 250k / 40k por chunk).
- Lectura obligatoria: `docs/MUNDO_ABIERTO.md` §9 y §10 (todo medido), y
  `docs/TECNICAS.md` §8 (lecciones del tallado).

## 3. Arquitectura mental (por qué está hecho así)

1. **El terreno manda**: la carretera no se construye sobre el terreno, se
   TALLA en el DEM real. La física lee `heightmap.u16` con la misma
   interpolación triangular que los vértices de la malla → coincidencia por
   construcción, no por ajuste.
2. **Una sola fuente de constantes**: el pipeline genera `japon_meta.h` que
   compila el C. Jamás escribas un número de ventana/cota a mano en el C.
3. **Streaming por chunks** de 256 m con 3 LODs y LRU: el mundo puede crecer
   sin crecer el coste por frame. Esto es lo que hace viable "toda Gunma" —
   el límite actual NO es el concepto, es que `heightmap.u16` es un único
   archivo residente con ventana fija. **Multi-tile es el prerrequisito** (T1).
4. **Presupuesto F1**: < 250k tris en pantalla, < 40k tris/chunk, draws < ~200.
   Cada vez que cambies geometría, actualiza las constantes del presupuesto en
   `tools/japon_test.c` (railTris, ct lod0/lod1/lod2, draws) y deja el test verde.
5. **Determinismo**: todo lo procedural lleva seed fija y documentada.

## 4. Datos: de dónde salen y cómo se descargan

### 4.1 DEM (altura) — AWS Terrarium / Mapzen Terrain Tiles
- URL por tile: `https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{z}/{x}/{y}.png`
- Usamos **z13** (~19 m/px en esta latitud). Fórmula de decodificado:
  `elev_m = R*256 + G + B/256 - 32768`.
- Cálculo de tiles: `xtile = (lon+180)/360 * 2^z`,
  `ytile = (1 - ln(tan(lat_rad) + 1/cos(lat_rad))/π)/2 * 2^z`.
- El mosaico se recorta a la ventana y se guarda como `mosaic.npy` +
  `mosaic_meta.json` (bbox, tile range) en `JPN_DATA_DIR`. Para toda Gunma:
  bbox aprox lon 138.24–139.55, lat 36.06–36.95 → ~10×11 tiles z13 (~150 MB
  PNG). Descárgalos con reintentos y cache en disco; guarda el mosaico por
  regiones, no un solo array gigante en RAM.
- Licencia: dominio público / atribución Mapzen–AWS–USGS. Cita la fuente en docs.

### 4.2 Carreteras y edificios — OpenStreetMap
- Overpass API (`https://overpass-api.de/api/interpreter`) con queries tipo:
  - Vías: `way["highway"~"^(primary|secondary|tertiary|trunk|unclassified|residential)$"](bbox)`
  - Edificios: `way["building"](bbox)` (huellas + `height`/`building:levels` si existe).
- Guardar SIEMPRE el JSON crudo (cache) antes de procesar; el pipeline lee
  `osm_roads_raw.json`, `town_raw.osm`, `town2.osm` desde `JPN_DATA_DIR`.
- Licencia **ODbL**: la atribución "© OpenStreetMap contributors" debe quedar
  en los docs/créditos del juego.
- Overpass cae a menudo: reintentos con backoff y rota entre instancias
  (`overpass.kumi.systems`, `overpass.private.coffee`).

### 4.3 Conversión geográfica → metros locales (la que usa el pipeline)
```python
LON0, LAT1 = 139.06, 36.58          # esquina superior-izquierda del mundo
M_PER_DEG_LON = 111320.0 * cos(radians(36.5))
M_PER_DEG_LAT = 111320.0
x = (lon - LON0) * M_PER_DEG_LON    # este+
y = (LAT1 - lat) * M_PER_DEG_LAT    # sur+ (ojo: LAT1 menos lat)
```
El mundo del juego usa x=este, z=sur(=y local). Todas las funciones
`lonlat_to_local`/`local_to_lonlat` están al inicio de `build_japon.py`.

## 5. Pipeline paso a paso (`tools/mundo_japon/build_japon.py`, ~867 líneas)

Orden exacto de ejecución; cada paso tiene funciones nombradas en el archivo:

1. **Ventana**: se calcula del bbox de la ruta + margen (build actual
   14848 m; los defaults del código, 6912 m, NO son la build),
   `wx0=cx-WIN_SIZE/2`, `wy0=cy-WIN_SIZE/2`,
   grilla `HM_PX=8`, nodos en `wx0+(i+0.5)*8` (convención COMPARTIDA con el C:
   jamás la cambies de un lado sin el otro).
2. **DEM**: carga `mosaic.npy`, bilinear a la grilla. Alturas reales
   119–1813 m en la ventana actual.
3. **Trazada principal**: cadena de la 前橋赤城線 (`akagi_line.json`) + vías OSM
   dentro de la ventana; duplicados cadena-vía a <12 m se descartan.
4. **Perfiles**: muestreo a 6 m (`resample3`), media móvil de **150 m** sobre el
   DEM, `clamp_grade` a **12%** (3 pasadas forward/backward). Pueblo: planos de
   calle hacia la media local (radio `TOWN_R 820`).
5. **Auto-distancia por desnivel (INVARIANTE CLAVE, no lo rompas)**: donde la
   cadena pasa cerca de sí misma en planta y el desnivel entre pases > 2 m,
   separa lateralmente hasta `24 + 1.5*dz` m (tope 64 m, 6 iteraciones,
   suavizado del desplazamiento). Razón: los 4 nodos del stencil bilineal de
   cualquier punto están a ≤ 11.31 m; si otro pase con otra cota los reclama,
   el lecho se rompe. Sin esto el desvío medía 108 m.
6. **Tallado**: distance-field analítico por nodo (`best_d2/best_z`); corredor
   principal con prioridad: lecho plano dentro de **17 m** (diagonal de grilla
   + margen), hombro smoothstep hasta 18 m; vías menores half+2 y hombro 9 m.
   El lecho principal se suaviza con gaussiana **sigma 0.6 nodos** antes de la
   máscara (mata el ruido de grilla en curvas cerradas).
7. **Tautología (SEGUNDO INVARIANTE)**: las cotas `rz` de la ruta se muestrean
   de la heightmap YA FINALIZADA con la misma interpolación triangular del C y
   NO se re-acotan. Re-clamp divergía 3 m. Resultado: 0.00 m de desvío.
8. **Salidas** (`assets/mundo_japon/`):
   - `heightmap.u16`: 1856² (build gunma16), cuantización lineal u16 entre `JPN_HMIN/JPN_HMAX`.
   - `roads.bin`: u32 count; por muestra `x,z,y,s` float32 + u8 wall
     (`s >= wall_s`, muro desde 488 m del pie).
   - `buildings.bin`: u32 count; por edificio u32 npts, base f32, h f32, npts×(x,y) f32.
   - `ground.png` 512² tileable + `road.png` 256×512 + `wall.png` 128² +
     `tree.png` 256² RGBA + `signs.png` 256² RGBA (seeds 11/12/13).
   - `preview.png` (hillshade + ruta), `meta.json` y `japon_meta.h`.
9. Corrida completa: ~45 s. Verificación tras regenerar: `roads.bin` debe ser
   byte a byte idéntico si no tocaste trazadas (compara sha256).

## 6. Runtime (`src/japon.c`, ~1750 líneas hoy)

- Chunks 256 m (`JPN_CHUNK_N=58`, `JPN_SLOT_N=3364` en la build actual),
  3 LODs, LRU por distancia.
- Física: `JapHeightRaw` (bilinear→triangular sobre el u16). Ribbon de asfalto
  con lift `JPN_RIBBON_LIFT 0.08`.
- Hash espacial CSR de celdas de 32 m para `JaponOnRoad` en O(1) práctico.
- Extras por chunk: ribbon, rails(+parapeto), buildings, **curbs, signs**.
- Decor solo LOD 0: árboles billboard (tronco box + 2 quads cruzados, shader
  cutout con `discard` si alpha < 0.5), densidad por altitud 0.22/0.72/0.30.
- `GroundColor`: vertex color por bandas — grass(134,182,92)→forest(70,110,60)
  entre 680–1000 m →bare(172,158,134) 1150–1410 m →rock(150,138,118) si
  slope>0.42 →dry(154,142,104)×0.7 cerca de pueblo →dirt(142,122,94) a <13 m
  de carretera (via RoadQuery). **Orden de multiplicación: después de
  FogColor/RoadQuery** (se movió por bug, no lo reordenes).
- Señales: `BuildSigns` en carga con ventana ±32 m; chevrons si |turn|>1/38
  cada 14 m; flechas si |turn|>1/85 cada 60 m; espejo si |turn|>1/26; tope 512.
  Convención: yaw=atan2(dx,dz), R del conductor=(-tz,tx), curva derecha
  `dn=D·R>0`, chevron de la textura apunta derecha, flip u si dir<0.
- **Lecciones de bugs que ya pagué** (no las repitas): variable `sarr` del
  atlas de señales pisaba el `sarr` de arclength (renombrada `sgarr`);
  windings de parapeto/bordillo documentados en §10 del doc; `MB_AddPyramid`
  eliminado; el shader cutout NUNCA se probó en pantalla (riesgo bajo; plan de
  contingencia: revertir a shader default + textura opaca).

## 7. Assets: cómo los busco y decido

1. **Licencia primero**: CC0/PD > CC-BY (con atribución) > ODbL (OSM). Nunca
   NR (no comercial) ni assets sin licencia clara. El admin ya decidió que los
   VRM entran a `assets/characters/` UNA copia por archivo, JAMÁS re-versionar
   (ver `docs/REPO_PESO.md` — el peso del repo es sagrado, 52 MB árbol).
2. **Peso**: texturas atlas pequeñas (≤512²), preferir vertex color + tileable
   antes que texturas pintadas (técnica PS1, es el look del juego).
3. **Verificación sin GL**: guarda la textura candidata y analízala con
   `analyze_image` (costuras, alpha, paleta). Genera siempre preview.png y
   míralo igual.
4. Investigación previa y hallazgos nuevos: como sección nueva en
   `docs/TECNICAS.md` (regla de `docs/README.md`: un tema = un documento),
   no como archivo suelto.

## 8. Protocolo de trabajo (obligatorio)

1. **Ramas**: nunca a `main`. Trabaja sobre `vibe/akagi-graphics-0c76de` (PR #11)
   si continúas el paquete gráfico, o abre `vibe/<slug>-0c76de` nueva y PR draft.
2. **Commit + push tras cada unidad verde, mínimo cada 20 min** (regla del
   administrador). Mensajes estilo del repo: `japon (Akagi): <qué> - <cómo
   medido>; japon_test 22/22`.
3. `japon_test` SIEMPRE verde antes de push. Si cambias geometría, actualiza
   el presupuesto F1 del test y documenta los números nuevos en §10/§11 del doc.
4. Docs: `docs/MUNDO_ABIERTO.md` es el diario oficial — una sección nueva por
   bloque de trabajo, con números medidos (el admin valora las medidas).
5. Assets generados SÍ se versionan; datos crudos NO (viven en `JPN_DATA_DIR`).
6. No toques: `assets/characters/*.vrm` (re-versionar está vetado),
   `docs/REPO_PESO.md` reglas, nada fuera de tu scope.

## 9. Cola de tareas para la jornada (7 h 20 min)

Trabaja EN ORDEN. Cada tarea tiene "hecho = X". Si una se atasca >45 min,
súbelo a docs como pendiente y salta a la siguiente. No importa no terminar
todas: importa que cada una quede mergeable (compila, test verde, pusheada).

- **T0 (15 min) — Arranque**: leer este doc + `docs/MUNDO_ABIERTO.md` §8-10;
  `japon_test` verde; `ls /tmp/akagi` (re-descargar caches si vacío, §4);
  push de commit vacío NO — solo verifica que `git push` funciona y anota si
  GitHub está caído.
- **T1 (2 h) — Multi-tile (EL prerrequisito)**: generalizar la ventana única a
  un grid de tiles (p. ej. tiles de 6912 m). Diseño sugerido:
  `heightmap_tile_{tx}_{tz}.u16` + un `world_meta.json` con bbox de cada tile;
  en el C, índice espacial (hash o quadtree barato) que resuelva tile por
  coordenada de mundo; pirámide de mips POR TILE (nivel 0 = 8 m, nivel 1 = 16 m,
  nivel 2 = 32 m) para queries lejanas; `JapHeightRaw` consulta el tile
  residente y hace fallback al mip si el tile no está cargado. LRU de tiles
  (el actual SLOT_N=3364 chunks es el patrón a copiar). Hecho =
  `japon_test` con ≥3 aserciones nuevas de multi-tile verde + doc §11.
- **T2 (1 h) — Datos de toda Gunma**: descarga DEM z13 del bbox completo
  (§4.1) a cache en disco + Overpass de vías principales y edificios de la
  prefectura (§4.2). Hecho = script idempotente en `tools/mundo_japon/` +
  log de conteo (n tiles, km de vías, n edificios) en el commit.
- **T3 (1 h 30 min) — Corredor Ogo → cima → Lago Ōnuma (~20×16 km)**: primer
  mundo multi-tile real. Reutiliza §5 tal cual, parametrizado por ventana
  grande. Verifica la tautología (desvío 0.00) POR TILE y el invariante de
  auto-distancia en las horquillas nuevas. Hecho = assets regenerados +
  `japon_test` verde + preview.png nuevo commiteado.
- **T4 (45 min) — Catálogo de trazadas touge de Gunma**: lista priorizada con
  coordenadas de inicio/fin para futuras ventanas: 赤城山 (hecho), 榛名山
  (Haruna, el circuito de Initial D), 妙義山 (Myōgi), 碓氷峠 (Usui), 三国峠
  (Mikuni), 秋名=Haruna ficticio, + rutas nacionales 17/18/145/353. Documenta
  en `docs/MUNDO_ABIERTO.md` §12 con bbox de cada una (dato para futuras
  sesiones). Hecho = tabla con bbox y longitud de cada trazada.
- **T5 (45 min) — Decoración a escala de prefectura**: densidades por chunk
  cuando el mundo crece (árboles por biome band), variante de ground tile para
  zona urbana (Maebashi/Takasaki), más señales si el corredor nuevo las pide.
  Re-presupuesto F1 con el mundo grande. Hecho = F1 peor caso medido y doc.
- **T6 (30 min) — Instrumentación de perf**: contadores ms/frame por sistema
  (height query, chunk build, draw) expuestos en el HUD debug, para que el
  admin pueda reportar números reales. Hecho = build compila + doc de cómo leerlos.
- **T7 (45 min) — Minimapa debug + marcador de bugs (pedido explícito del
  admin)**: overlay 2D (DrawTextureRec sobre el heightmap bajado a resolución,
  ej. 1856→464 px en la build actual) con la ruta en un color y el jugador en otro, fijo al norte
  o rotado según heading. Tecla (ej. F9) que marca la posición actual como
  bug: append a `bug_report.txt` con mundo x/z, cota, s de ruta más cercana
  (via el hash CSR ya existente), distancia a carretera, chunk (tx,tz) y
  timestamp. Tecla (ej. F10) que vuelca la lista por consola. Objetivo: que
  el admin diga "bug en s≈7.2 km, horquilla norte" y se pueda localizar el
  punto exacto en el pipeline y en el editor. Hecho = compila + teclas
  documentadas en el HUD debug.
- **T8 (resto) — Pulido**: lo que el admin reporte de la build de esta noche
  (tonos de GroundColor, densidad de árboles, tamaño de señales) y cierre de
  docs. Si no hay feedback, ordena/limpia, mejora previews, amplía tests.

## 9b. Backlog adicional (pendientes conocidos, por prioridad)

Si terminas la cola principal, ataca esto en orden (cada uno con commit+push):

1. **Heightmap de 4 m** (criterio ALFA 0.25 m @99%: hoy 98.2%): duplica los
   tris cercanos — decidir con medición de perf; si multi-tile ya existe,
   implementarlo como mip extra solo de la ventana cercana al jugador.
2. **Streaming de chunks en hilo** (§8 del doc): si la generación de un chunk
   bloquea > 0.5 s con el mundo grande.
3. **READMEs desactualizados**: RESUELTO (2026-12-04): `tools/mundo_japon/README.md`
   ya está sincronizado (1856²/14848 m). Si regeneras assets con otra ventana,
   actualiza también ese README y `meta.json` seguirá siendo la verdad.
4. **Contingencia del shader cutout**: si el admin reporta follaje o señales
   invisibles en su GPU, revertir a shader default + textura opaca (2 líneas).
5. **Guardarrail/parapeto en vías secundarias** del corredor expandido:
   RESUELTO (2026-12-05, BRAVO): `rails.bin` + parapeto visual y colision en
   `SecWallHit`; ver `docs/MUNDO_ABIERTO.md` §12.9.
6. **Zona semi-urbana de Gunma**: el admin fue explícito en que el mundo no es
   solo Akagi. Cuando exista multi-tile, ventana urbana (Maebashi centro:
   retícula de manzanas + edificios OSM reales) conectada por carretera al
   corredor de montaña.
7. **Conexión touge-ciudad y bucle de regreso** (§8 del doc): la región actual
   es punto a punto; el mundo completo necesita rutas con retorno.

## 10. Cosas que NO debes hacer

- No rompas los invariantes de §5 (auto-distancia y tautología): son la razón
  de que el juego se sienta sólido; toda la física depende de ellos.
- No cambies seeds de rng ni la convención de nodos `wx0+(i+0.5)*px`.
- No subas assets crudos de OSM/DEM al repo (peso) ni re-versiones VRM.
- No intentes renderizar en el sandbox (no hay X): tu verificación es el test
  de datos, los previews y el análisis de texturas.
- No abras PRs a repos ajenos ni crees repos nuevos.
- Si GitHub falla con SSL (`unexpected eof while reading`): es transitorio de
  la red del admin/sandbox, reintenta con espera; no hagas force-push salvo
  que hayas reescrito historia a propósito (`--force-with-lease` nunca `--force`).

Éxito = el admin abre la build mañana, conduce del pie de Akagi al lago Ōnuma
por una carretera que existe de verdad, y el frame rate aguanta. Suerte.
