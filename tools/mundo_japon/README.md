# Pipeline del mundo Japon (Akagi)

Genera los assets de `assets/mundo_japon/` a partir de datos reales:

- DEM: mosaico de tiles AWS Terrain (Mapzen terrarium) z13, decodificado
  `elev = R*256 + G + B/256 - 32768`.
- Carreteras: Overpass (repositorio crudo en el sandbox de desarrollo) y
  API cruda de OSM para el pueblo de Ogo (Maebashi).
- Trazado principal: 前橋赤城線 (prefectural 4), cadena de 15.0 km del pie
  (602 m) a la cima (1429 m), perfil con media movil 150 m y tope de
  pendiente 12%.

## Uso

```
JPN_DATA_DIR=/tmp/akagi JPN_OUT_DIR=../../assets/mundo_japon python3 build_japon.py
```

El directorio de datos crudos (`mosaic.npy`, `osm_roads_raw.json`,
`akagi_line.json`, `town_raw.osm`, `town2.osm`) vive fuera del repositorio;
los assets generados si se versionan. `meta.json` documenta la ventana,
cotas y conteos; `japon_meta.h` es la cabecera que compila `src/japon.c`.

## Salidas

- `heightmap.u16`: 832x832, 8 m/px, ventana real de 6656x6656 m, u16 lineal
  entre `JPN_HMIN` y `JPN_HMAX`.
- `roads.bin`: ruta principal remuestreada a 8 m (x, z, y, s float32 + flag
  de guardarrail u8).
- `buildings.bin`: huellas de edificios (OSM + procedurales a lo largo de
  calles reales), base y altura float32.
- `ground.png`: textura de suelo 2048² (3.25 m/px) con asfalto, linea
  central discontinua, pads de edificios y tinte por altitud/pendiente.
- `preview.png`: vista aérea con hillshade + trazado, para documentacion.
