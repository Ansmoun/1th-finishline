# Inventario de los 21 VRM integrados (assets/characters/)

Generado 2026-12-05 (noche, ALFA) con `tools/chars/vrm_inspect.py`:

`python3 tools/chars/vrm_inspect.py assets/characters/*.vrm > inventario.tsv`

Verificacion NUMERICA (sin abrir el juego): morfologia, esqueleto y
expresiones de cada modelo para la eleccion del modelo padre y el plantel.
Todos son spec VRM 0.x (ninguno declara VRMC_vrm 1.x; hay guardia en
tools/chars/vrm_loader.h por si aparece uno).

| title | file | meshes | verts | tris | bones | morphs | blendshapes | spring_bones | gzip | MB |
|---|---|---|---|---|---|---|---|---|---|---|
| (sin metadatos) | `7844655845838998885.vrm` | 3 | 96206 | 30985 | 67 | 57 | 14 | 5 | True | 9.7 |
| 1323 | `8292392264913500438.vrm` | 3 | 85919 | 38983 | 106 | 57 | 14 | 16 | True | 7.8 |
| Alan | `3930719021866106395.vrm` | 3 | 91503 | 38389 | 126 | 57 | 14 | 23 | True | 8.7 |
| ALLMIND(v0) | `1747537329115334711.vrm` | 3 | 109779 | 30704 | 125 | 57 | 14 | 28 | True | 9.4 |
| Amy Kou (Classic) | `6419875341821205278.vrm` | 3 | 97111 | 36382 | 110 | 57 | 14 | 21 | True | 11.6 |
| bovine | `8385614449951240169.vrm` | 3 | 263374 | 62007 | 148 | 57 | 14 | 26 | True | 13.2 |
| Ellis O'Donnelly | `2892192094985798905.vrm` | 3 | 127884 | 38697 | 107 | 57 | 14 | 19 | True | 13.1 |
| Ellis O'Donnelly (Pre-Crash ver.) | `178299437743975939.vrm` | 3 | 127012 | 37837 | 109 | 57 | 14 | 17 | True | 9.7 |
| ghostly | `3899746757365845562.vrm` | 3 | 102618 | 47248 | 121 | 57 | 14 | 21 | True | 14.9 |
| Kaori | `1483167862239011394.vrm` | 3 | 153289 | 59273 | 157 | 57 | 14 | 36 | True | 8.1 |
| Male Free Model | `5839060371486938166.vrm` | 3 | 101010 | 33741 | 104 | 57 | 14 | 15 | True | 8.2 |
| Male Free Model | `8861982719771861728.vrm` | 3 | 76643 | 34272 | 106 | 57 | 14 | 16 | True | 8.3 |
| Rarr Ura | `2907990081993398625.vrm` | 3 | 149676 | 36251 | 143 | 57 | 14 | 35 | True | 8.8 |
| Serika10th | `7519101516443427808.vrm` | 83 | 67156 | 50940 | 189 | 117 | 70 | 48 | True | 16.4 |
| Sierra | `1017081504982463872.vrm` | 3 | 97110 | 30171 | 98 | 57 | 14 | 16 | True | 7.7 |
| siesta | `6346838305366110180.vrm` | 3 | 181561 | 49495 | 149 | 57 | 14 | 38 | True | 8.5 |
| Tsukimoto Rei | `1671762933147905481.vrm` | 3 | 97276 | 51829 | 83 | 57 | 14 | 10 | True | 10.8 |
| Unnamed Character 6 | `1620000625477528222.vrm` | 3 | 130492 | 39422 | 198 | 57 | 14 | 37 | True | 11.7 |
| withlegs | `3490374042844579208.vrm` | 3 | 209608 | 56138 | 201 | 57 | 14 | 48 | True | 13.6 |
| Yellow | `2531419525577818593.vrm` | 3 | 89534 | 35455 | 105 | 57 | 14 | 15 | True | 9.3 |
| Zane | `6526036773750884460.vrm` | 3 | 101329 | 32172 | 130 | 57 | 14 | 19 | True | 9.5 |

Notas rapidas:
- Mas ligero: Serika10th (67156 tris). Mas pesado: bovine (263374 tris).
- Blendshapes faciales: 20 modelos con 14 (estandar VRoid); recuento exacto en la tabla.
- Todos gzip-comprimidos: el descompresor del punto 0 (tools/chars/vrm_loader.h) los acepta.
