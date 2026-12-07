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

## 9c. Hecho 2026-12-06 (BRAVO): ancho variable + barreras + secciones

- **roads.bin v2** (backlog #19 parcial: el sistema solo extraía la FORMA,
  no el tamaño): cada muestra lleva `wall` (bits por lado), `flags` (bit0
  bolsa de escape) y `halfL/halfR` por lado. Base por clase (~5 m half
  prefectural), ensanche por curvatura en horquillas (+2.5 m half) y 6
  bolsas de escape (+3.5 m half exterior). El C lo consume: ribbon, bordes,
  curbs, señales, farolas, mobiliario, cebras, postes de sprint, `JaponOnRoad`
  y `JaponWallHit` (por lado). Lectores: `japon_test.c` (check de anchos),
  `valida_cruces.py` y `chain_from_roads.py` (registro de 26 bytes).
- **Barrera W-beam flotante** (bug gráfico de z-fighting resuelto): banda
  continua por muestra (sin tramos de 15 m), postes detrás de la banda cada
  2 muestras, sin cajas coplanares. El parapeto de hormigón de secundarias
  también perdió sus postes coplanares. `RAIL_CLEAR_R` 13→16 m en el pipeline.
- **Carriles de escape pintados**: franjas rojas/blancas sobre el asfalto en
  las bolsas (flags bit0), dentro de `BuildCurbsChunk`.
- **Secciones de depuración**: `kTracks` con S1-S6 (fracciones 0..5/6 del
  bucle), `JaponSetSectionFrac` mueve la salida; tarjetas en `select.c`.
  Ghost/records propios por sección (TrackCurrent distinto). "Japon (Akagi)"
  conserva su nombre exacto (lo referencia `assets/data/eventos.txt`).
- **Perfil re-fijado tras fusión de corredores**: sobre el DEM real (barrancos)
  la fusión dejaba zigzag de ±8 m/16 m (50% pendiente). Ahora se re-suaviza
  (ma9) y se re-aplica `clamp_grade` tras `fuse_shared_corridor`.
- **Pipeline instrumentado**: `phase()` imprime tiempo por fase; ciudades
  procesadas POR PARTES (cada celda con sus vías/edificios/centro; fusión
  solo en el punto de uso; TOWN2 = centro de la parte más grande).
- **Peatones**: invariant de acera RELATIVO AL BORDE (`PedSample`: half del
  lado + margen 0.9-2.0 m), aplicado en `PedsInit` Y `PedsTick` (antes el
  tick lo deshacía con `TrafficSample`, que escala el carril con el ancho).
  El check M8 de `japon_test` mide distancia lateral al segmento con banda
  [half+0.4, half+2.6].

### 9c.1 Hecho 2026-12-06 (BRAVO): tallado del terreno — 571 s → segundos

- **Causa del zigzag de pendiente (50.7% en s≈13680)**: NO era el umbral
  far-blend. El bucle se cruza a sí mismo (s≈13684 vs s≈16884, Δarco ≈3200 m)
  a solo 2.4 m de distancia con Δelev 14-30 m. En `carve()` el nearest-wins
  por celda alterna entre pasadas (checkerboard 1-2 px) y el far-blend
  conservaba ese valor con peso wnear/(wnear+fws) ≈ 59% de la diferencia →
  oscilación ±5-9 m por píxel que `rz = bh_at(...)` hereda en roads.bin.
- **Fix**: donde hay solape de tramos lejanos (`fws > 1e-9`), la cota se
  sustituye por el promedio gaussiano de TODOS los segmentos (`twz/tws`,
  ya acumulado en el primer bucle), suave por construcción.
- **Tallado de secundarias en paralelo**: `carve_secondary` + Pool con
  reducción min elementwise (validado byte-idéntico al secuencial).
- **Bug de scope**: `HM_DIM = side // 8` era local de `main()`; los workers
  veían la global del módulo (864) y el merge explotaba con shapes
  (864,864) vs (2752,2752). Ahora `global HM_DIM`.
- **Medición**: `carve paralelo: 20380 vías en 4 workers, 5.8 s` (antes la
  fase completa de tallado era ~571 s del ~600 s del build).

### 9c.2 Contrato 2026-12-06 (BRAVO, sesion 2): build optimizado + diagnostico de pendiente — estado EXACTO

Este es el estado real al cerrar la sesion. Nada de esto estaba commiteado
hasta ahora; esta seccion es el contrato para no perderlo.

**Logrado (verificado):**
- **Build ~600 s -> ~50 s**: carve de secundarias en paralelo (Pool 4
  workers, reduccion min elementwise, validado byte-identico al secuencial:
  `carve paralelo: 20380 vias en 4 workers, 5.9 s`) + bucle `weight`
  restringido al bbox local de cada via (resultado identico, eran ~10 min
  solo en `zone = dnode <= corridor` sobre el mapa 2752^2 x 20380 veces).
- **Pendiente fisica 149.9% -> 43.8%** (p95=12.8%, p99=16.2%; solo picos
  aislados). Cadena de causas encontradas y arregladas:
  1. Far-blend del carve conservaba el checkerboard del nearest-wins ->
     ahora promedio gaussiano `twz/tws` donde `fws > 1e-9`.
  2. Gaussiana sigma=3 m demasiado estrecha para mezclar ramas de horquilla
     -> `exp(-d2/200)` (sigma~10 m) en las 3 ocurrencias de `carve()`.
  3. **El aplanado urbano destruia el lecho en la salida/meta**: el pueblo
     del pie (`foot = main_pts[0]`, TOWN_R=820) esta centrado en la meta y
     la mezcla 85% hacia malla 24x24 subia el lecho +30 m en la salida ->
     `tw *= 1.0 - np.maximum(weight, mw)` (el aplanado no toca el corredor).
  4. `fuse_shared_corridor` REESCRITA completa como relajacion iterativa
     simetrica (pares por distancia en planta, atraccion a cota comun con
     clamp_grade, 60 iter). La version runs/union-find anterior fallaba.
- **Peatones fijos a la acera por construccion**: `PedSample()` en
  `japon.c` posiciona respecto al BORDE de calzada en init Y tick; el check
  M8 mide distancia lateral real (banda [half+0.4, half+2.6]).
- **Instrumentacion util que queda**: `JPN_DUMP_PROFILES=<path>` escribe el
  perfil post-fusion y `<path>.pre.json` con el perfil PRE-fusion (para
  comparar lecho vs fusion sin re-hacer el diagnostico).
- **Ciudades por partes y secciones S1-S6**: intactas y verificadas en el
  build 23 (5 partes, 8671 edificios).

**Lo que SIGUE estorbando (contrato de la proxima sesion):**
- **Pendiente 43.8% en s~14532** (objetivo <=22%). La relajacion de fusion
  se ESTANCA en dz~16.6 m: hay pases apilados a 6-40 m en planta con
  dz 16-29 m (la ruta se cruza a si misma en s~13680, delta arco ~3200 m).
  Ninguna fusion de perfil 2.5D puede unirlos sin violar 22%. La solucion
  correcta es SEPARAR LOS PASES EN PLANTA: auto-distancia mas agresiva
  (hoy: 14 iter, cap 90 m, ma11 — solo bajo 46.2->43.8%) para que los
  corredores de tallado (~35 m de semiancho total: bed 17 + shoulder 18)
  no se solapen; la relajacion queda solo para residuales. Alternativa:
  reducir el corredor de tallado del pase principal.
- **Verificacion pendiente**: `japon_test` COMPLETO (~3-4 min) y
  `valida_cruces.py` sobre los assets nuevos (build 23). Harnesses ya
  recompilados con el fix de peatones.
- **Preview**: revisar visualmente `preview.png` (checkerboard del cruce).

### 9c.3 Contrato 2026-12-06 (sesion 3): pipeline de fusion 2-pasadas + verificacion offline SIN builds

**Metodologia de verificacion (obligatoria, leida del build 37-41):**

El pipeline es determinista: `perfil -> fusion -> estampado -> cuantizacion ->
roads.bin`. Verificar cada hipotesis con un build completo (~2 min) es el error
que costo 6 builds. Regla: **nunca dos builds para separar hipotesis; un
build solo confirma, no explora.**

- *Perfil (offline, segundos)*: `JPN_DUMP_PROFILES` escribe `<path>.pre.json`
  (perfil PRE-fusion). Repetir fuse+ma+clamp en un replay numpy hasta
  converger; medir ahi (maxgrade por distancia EN PLANTA, no por arco s).
- *Estampado (offline)*: `JPN_DUMP_PROFILES` tambien escribe
  `<path>.hmap_pre.f32` (heightmap PRE-estampado, 2752^2 f32 = 30 MB, en metros) y
  `<path>.main.json` (route3 post-resample). Con eso se simula
  estampado IDW + bilineal + medicion k1/k5 identica a la de roads.bin,
  sin tocar el build.
- *Build (uno solo)*: solo cuando el replay offline pasa y antes de
  commitear, como smoke test de que el artefacto real coincide.
- Cuidado con el orden de floats de roads.bin: cabecera 8 bytes (cnt,ver
  2002), luego rec[4f]=x,z_norte,y_elev,s; el s esta en METROS.

**Logrado (verificado en build 40, assets medicion directa):**
- **Pendiente fisica 43.8% -> 31.5% con UN solo punto malo** (k=1: 31.5% en
  s=19326; k=5: 15.9%, bajo el gate 22%). Desvio lecho 0.00 m.
- Cadena de causas (todas reales, verificadas con dumps):
  1. `fuse_shared_corridor` tenia bug de broadcasting (`S[:i1]` en vez de
     `S` completo) — el detect se rompia con n>256.
  2. El `moving_avg` POST-fusion REABRE los pares fusionados (media de
     ventana asimetrica en la curva del cruce; ma9 reabre dz hasta 4 m,
     ma5 hasta 1.6 m). Pipeline nuevo: fuse -> ma9 -> clamp -> fuse ->
     ma5 -> clamp -> fuse -> clamp (la 3a pasada recaptura lo reabierto
     sin media posterior; el clamp final fija la pendiente).
  3. Estampado del lecho: Voronoi duro + blur sigma0.5 mezclaban las
     piernas cuando el hueco es 8-16 m. Ahora IDW (p=1) de las 2 muestras
     mas cercanas SOLO en celdas ambiguas (`d2 < 2*d1 + 0.75 px`); vecino
     duro en el resto para no contaminar pases apilados paralelos (dz
     16-20 m a 12-15 m no se tocan). Una muestra sobre su pierna conserva
     SU cota.
  4. clamp_grade despues de `resample3`: el remate de segmento en un
     vertice acumula dz de dos tramos en un paso corto (hasta 33%).
- El residual dz~2.5 m de la fusion (clusters ciclicos de 3+ piernas) no
  se elimina por promediado por pares (se sabotean entre si); lo mata la
  2a/3a pasada tras suavizado. La medio-fenomenologia: pases a 3-9 m con
  dz >= 1.6 m no son representables sin escalon; el objetivo es dz<=1.6
  en todos los pares <10 m.

**Cierre sesion 3 (build 42, verificado):**

- Build 42 (506 s): fusiones 40/12 (3.69), 40/8 (2.16), 40/8 (1.91),
  remate frozen: 21 clusters / 58 puntos, dz residual 0.00. Medido en
  roads.bin: desvio lecho 0.00 m, **k1=21.2% (0 tramos >22%), k5=13.1%**
  — el build coincide EXACTAMENTE con el sim offline (metodologia
  validada). El objetivo de sesion (pendiente <=22%) esta LOGRADO: el
  baseline commiteado medía 31.1% y FALLABA el gate.
- `valida_cruces.py` OK (0 muros <13 m de otra via); preview.png sin
  checkerboard ni escalones en cruces.
- **Clasificacion de los 7 fallos de japon_test (ninguna regresion de la
  fusion):**
  1. `cota salida`, `OnRoad(start)`, `anillo final`: artefactos del
     BINARIO VIEJO — build/japon_test estaba compilado (Dec 6 20:57)
     con un japon_meta.h antiguo (START_Y=580); los assets nuevos
     cambian START/PLAZA. Reconstruir el test SIEMPRE tras un build:
     gcc tools/japon_test.c src/japon.c src/japon_debug.c src/car.c
     src/parts.c src/input.c + libraylib.a (PLATFORM_MEMORY, sin -lGL).
     Los 3 pasan reconstruido.
  2. `strip capa fina 3.281 m en s=26312`: fine.bin estaba VIEJO
     (11556 filas x 4 m = 46.2 km = ruta ANTERIOR; la ruta nueva 52.7 km
     nunca regenero la capa fina). Regenerado con
     `JPN_PROFILES=/tmp/profilesJ.json python3 tools/mundo_japon/build_fine.py`
     (13174 filas; requiere re-descargar DEM z15 a /workspace/akagi-cache,
     compilar base_dump contra el meta nuevo, y scipy). Pasa: 0.245 m.
     NOTA: build_fine.py parseaba roads.bin v1 (17 B/rec); parcheado a v2
     (cabecera 8 B, rec 26 B, s en metros).
  3. `longitud 44-49` y `cota final 560-600`: expectativas del diseño
     viejo (46.2 km). Actualizadas a 50-56 km (diseno 52.9) y 540-600 m
     (salida del diseño a y~551).
- **Ribbon pegado (UNICO fallo restante, 65 OK / 1 FAIL):** preexistente
  (baseline tambien fallaba: 1.495 m / 30-93 bins; ahora 3.488 m /
  58-106). NO es la fusion: los peores centroides estan a >35 m de
  cualquier cruce y las muestras malas solo suben de 6% a 12% cerca de
  cruces. Verificado OFFLINE que ampliar la autoridad del lecho
  (bed_m 12/16/20) NO cambia el worst — no es ancho de repisa. Causa:
  quads no-planos del metric (mezcla esquina derecha de i con izquierda
  de i+1) sobre laderas al 60-250% en horquillas; la ruta nueva es mas
  larga y empinada. Backlog: redisenio del bench en horquillas / metric
  por segmento en vez de diagonal.
- **Causa raiz del ribbon CERRADA (sim local idx 4521, s=35957):** el
  quad es asimetrico porque las celdas del lado interno de la horquilla
  reciben la cota del OTRO CARRIL de la misma curva: la celda que lee la
  esquina izquierda tiene como muestra mas cercana la 4515/4516 (el
  carril de subida, y~988.5, a 7 m en planta y 40 m de arco) en vez de
  la local 4521 (y=985.1). No es fase muestra-vs-celda ni ancho de bed
  (bed 12/16/20 dan lo mismo; el sim con roads.bin y replica al build
  con route3 z a ±0.04 m). Diagnostico: en los apices de horquilla los
  dos carriles quedan a 7-9 m con dz 3-4 m; sus lechos de 10 m se
  SOLAPAN y la frontera Voronoi muestra-a-muestra deja la cota del
  carril vecino dentro del area que lee el quad (±5 m) del carril
  local. FIX REAL (feature horquillas del backlog): en el perfil,
  detectar pases de horquilla a <14 m en planta y FUNDERLOS en un unico
  apice ancho (la horquilla real de Gunma: meseta ancha con lineas de
  emergencia) o separarlos a >=14 m; luego re-fusion, re-estampado y
  re-validacion completa (k1/k5, cruces dz, ribbon) — todo simulable
  offline antes del build de confirmacion.

### 9c.4 Sesion 4 (2026-12-07): fix apex de horquillas — PARCIAL, ribbon sigue FAIL

Se cableo el fix apex en build_japon.py (commit bb5a477): detect(thr, apex=True)
en rounds2/resid y en freeze_residual_clusters, emparejando pares 30<ds con
plan<16 m y fundiendolos por media directa + clamp_grade. Replay offline valido
14 pares (dz 3.4-4.7 -> <=0.52, k1 zona 14.3%->12.0%).

- Build 43 murio: el ds 2D del bucle de emparejamiento en freeze_residual_clusters
  sombreaba el ds 1D de pasos y rompia los pases de clamp cuando hay clusters
  (solo se manifiesta con apex, antes out quedaba vacio y retornaba temprano).
  Fix: renombrado a dsm (commit posterior). Leccion: cuando un patch cambia la
  cardinalidad de una rama, revisar variables sombreadas en el mismo scope.
- Build 44 (assets commiteados): pendiente fisica max k1 21.2% -> 13.7% (MEJORA
  grande de conducibilidad), k5 ~13.1%, desvio lecho 0.00, cruces OK, fine.bin
  regenerado contra el perfil nuevo (corredor <24 m: delta 0.0000 m).
- PERO el ribbon EMPEORO: peor centroide 1.403 -> 3.674 m, bins malos 58/106
  (55%). La fusion de apices en el PERFIL no arregla el defecto del HEIGHTMAP:
  la hipotesis "Voronoi planta el carril vecino" queda debilitada — con los dos
  carriles a la misma cota la mezcla del quad no deberia desviarse. Nueva
  hipotesis a validar OFFLINE (sin builds): (a) el quad del test mezcla
  right@i con left@(i+1) cruzando la meseta fusionada y el escalon de la rampa
  clamp (13.7%) cae DENTRO del quad; (b) el stamping IDW con rad_px 1.5 celdas
  (12 m) no alcanza a cubrir el lecho de 10 m de cada carril cuando los dos
  se estampan sobre las mismas celdas con pesos similares. Simular con
  hmap_pre.f32 + route3 del dump (JPN_DUMP_PROFILES) antes de cualquier build.
- Regla de sesion respetada: un build solo confirma; no se itero sin hipotesis.
- Estado final japon_test: 65 OK / 1 FAIL (ribbon, preexistente y ahora peor
  en metrica). Backlog: el fix apex de PERFIL es correcto y se queda (k1);
  el defecto del HEIGHTMAP en apices sigue abierto.

### 9c.5 Sesion 5 (2026-12-07): ribbon FAIL RESUELTO - era un bug del TEST, no del mundo

Replay offline (numpy sobre roads.bin + tiles, sin builds) cerro las dos
hipotesis de 9c.4 y encontro la causa raiz:

- Hipotesis (b) stamping IDW insuficiente: MUERTA. El lecho estampado
  coincide con el perfil a 0.000 m en los 6618 puntos del eje (mediana,
  p95 y peor exactamente 0).
- Causa raiz real: tools/japon_test.c LoadHeightmap colocaba cada tile con
  `lroundf((x0 + 0.5*JPN_HM_PX - wx0) / JPN_HM_PX)`. Como (x0-wx0)/PX es
  864*tx+0.5 EXACTO, lroundf (half away from zero) daba 864*tx+1: los 16
  tiles desplazados +8 m en x y +8 m en z. El runtime (WHeightResident)
  muestrea por tile con origen propio (nodo core i en x0+(i+0.5)*PX, o sea
  g=(x0-wx0)/PX+i) y es correcto y autoconsistente con el escritor de
  build_japon.py. El test media el ribbon contra un terreno corrido 8 m:
  de ahi el FAIL eterno (y el empeoramiento tras el fix apex: la fusion
  apilaba mesetas cuya diferencia se magnificaba con el corrimiento).
- Fix (commit a1f9bbf): colocacion de tiles corregida + check del ribbon
  reescrito fiel a la malla runtime (sub-quads de 2 m de BuildRibbonChunk,
  normal del punto i en todas las sub-filas, halfs interpolados,
  triangulacion (L0,R0,L1)/(R0,R1,L1) con muestras baricentricas). Metrica:
  desviacion interior de la superficie vs terreno en el lecho (halfs
  recortados a 5 m): guarda peor < 1.5 m + p99 < 0.5 m + fraccion >0.5 m
  < 1%. Medido: peor 1.017 m (solo en corte en roca s=15902, donde el
  propio heightmap de 8 m curva >1 m dentro del lecho), p99 0.255 m,
  >0.5 m 0.14%. El umbral antiguo (0.25 m en >65% de cada bin de 500 m)
  media curvatura del terreno en quads de 8 m y era inalcanzable.
- Pendiente visual (PROPUESTA, no hecho): en cortes en roca el BORDE del
  ribbon se deja caer por la ladera (peor 6.0 m con half real en s=15902,
  terreno -8 m a 8 m del eje); el eje y el lecho util estan perfectos y el
  parapeto lo tapa. Arreglarlo exige ensanchar el stamping en cortes
  (regen completa con datos crudos OSM/DEM, que NO estan en el sandbox:
  /workspace/akagi-cache desaparecido; el fetch publico SI funciona).
- Estado japon_test: 67 OK / 0 fallos (primera vez verde desde la
  migracion multi-tile T3).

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
