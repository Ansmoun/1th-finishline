# Pipeline del mundo Japon (Akagi)

Genera los assets de `assets/mundo_japon/` a partir de datos reales:

- DEM: mosaico de tiles AWS Terrain (Mapzen terrarium) z13, decodificado
  `elev = R*256 + G + B/256 - 32768`.
- Carreteras: Overpass (repositorio crudo en el sandbox de desarrollo) y
  API cruda de OSM para el pueblo de Ogo (Maebashi).
- Trazado principal: 前橋赤城線 (prefectural 4), cadena de ~15.0 km del pie
  de Ogo (594 m) a la cima (1433 m), perfil con media movil 150 m y tope de
  pendiente 12%.

## Uso

```
JPN_DATA_DIR=/tmp/akagi JPN_OUT_DIR=../../assets/mundo_japon python3 build_japon.py
```

El directorio de datos crudos (`mosaic.npy`, `mosaic_meta.json`,
`osm_roads_raw.json`, `akagi_line.json`, `town_raw.osm`, `town2.osm`) vive
fuera del repositorio; los assets generados si se versionan. `meta.json`
documenta la ventana, cotas y conteos; `japon_meta.h` es la cabecera que
compila `src/japon.c`. La fuente de verdad de cualquier constante es el
codigo y `meta.json`, no este README.

## Salidas

- `tiles/tile_{tx}_{tz}.u16` (multi-tile, MUNDO_ABIERTO §11): tiles de 6912 m
  (864 nodos de 8 m + apron de 1 nodo), cuantizacion u16 GLOBAL entre
  `JPN_HMIN/JPN_HMAX`. Build actual: 16 tiles (4x4) para la ventana de
  22016 m (86x86 chunks) que incluye el corredor Akagi + Maebashi. La
  ventana NO es fija — `build_japon.py` la calcula del bbox de la ruta
  (minimo del codigo: 9216 m, `JPN_MIN_WINDOW`).
- `tiles.bin`: indice binario de tiles (n, lado, dim, px overview, por tile
  tx/tz/origen, origen mundo + hmin/hmax) y `overview.u16`: malla global de
  fallback a 64 m. `heightmap.u16` monolitico fue retirado (T3).
- `roads.bin`: ruta principal remuestreada a 8 m (x, z, y, s float32 + flag
  de guardarrail u8).
- `buildings.bin`: huellas de edificios OSM (8679 en la build actual:
  8671 de Maebashi + 8 del nucleo de Ogo), base y altura float32. Los
  edificios procedurales fueron eliminados (paquete grafico,
  docs/MUNDO_ABIERTO.md §10).
- `ground.png`: textura de suelo 512² TILEABLE (ruido por repeat + blur
  circular); el color por altitud/pendiente se aplica en runtime como vertex
  color (`GroundColor` en src/japon.c), no en la textura.
- `road.png` 256x512 (asfalto + rodadas + linea central + bordes),
  `wall.png` 128² (parapeto de hormigon), `tree.png` 256² RGBA (atlas de
  arbol billboard), `signs.png` 256² RGBA (atlas de senales: espejo,
  flechas, chevron).
- `preview.png`: vista aerea con hillshade + trazado, para documentacion.
- `meta.json`: ventana, cotas, conteos y campo `texturas`.

- `rails.bin` (2026-12-05): polilineas de vias secundarias de montana con
  mascara de precipicio por lado (bit1 = -normal, bit2 = +normal) para el
  parapeto runtime; formato: u32 nroads, por via u32 npts + f32 half, y por
  punto f32 x/f32 z/f32 y + u8 mask. Ver MUNDO_ABIERTO §12.9.

## Scripts de extraccion (datos fuera del repo)

- `extract_corredor.py` / `extract_bucle.py`: cadena del corredor Akagi +
  bucle de regreso (Dijkstra sobre OSM prefectural) ->
  `JPN_CACHE_DIR/corredor_chain.json`.
- `extract_haruna.py` (2026-12-05): touge de Haruna (榛名山) como circuito
  cerrado de 3 patas (subida R33 sur -> orilla del lago -> bajada R33 NE ->
  retorno por el llano) -> `JPN_CACHE_DIR/haruna_chain.json` (mismo esquema
  main/onuma/return). Excluye trunk/motorway (Kan-Etsu). No toca los assets
  de Akagi. Ver MUNDO_ABIERTO 12.15.
- `fetch_haruna.py` (2026-12-05): descarga idempotente de tiles DEM z15 del
  window cuadrado de Haruna (169 tiles, bbox de la cadena + margen 2.5 km)
  -> `JPN_CACHE_DIR/dem15/`.
