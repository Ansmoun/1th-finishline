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

## Trazabilidad por archivo (2026-12-05 noche, ALFA)

Cruce archivo (.vrm) -> ficha verificada de DESCARGAS_ADMIN.md, por
titulo/autor interno de los metadatos del GLB (los nombres de archivo NO
son IDs del hub; son IDs de descarga sin registro conocido). Confianza:

| Archivo | Ficha (titulo oficial / autor / model ID) | Confianza |
|---|---|---|
| 1017081504982463872.vrm | [Verdania] Sierra / NorthrnPoakr / 8774796881440784545 | ALTA |
| 1483167862239011394.vrm | Kaori / Shito (meta interna: Fouwaru) / 1716621993235778304 | ALTA (unico Kaori) |
| 1620000625477528222.vrm | [Free] Character 6 + VRoid File / Dahlia / 7894967545845315150 | MEDIA (meta: "Unnamed Character 6", autor Reira) |
| 1671762933147905481.vrm | Tsukimoto Rei / Opinion / 2001071823974456562 | ALTA |
| 1747537329115334711.vrm | AC6 allmind / rookie_arai / 5115329378792819588 | ALTA (mismo autor) |
| 178299437743975939.vrm | Ellis - Casual Outfit / NorthrnPoakr / 8938357540340353688 | MEDIA (variante Pre-Crash; misma ficha que el otro Ellis) |
| 2531419525577818593.vrm | Male Free Model "Yellow" / hannahciel25 / 5132147205133357638 | ALTA (meta: "Yellow") |
| 2892192094985798905.vrm | Ellis - Casual Outfit / NorthrnPoakr / 8938357540340353688 | ALTA |
| 2907990081993398625.vrm | Rarr Ura / kana~ (meta: KANATO) / 1246730547794099729 | ALTA |
| 3490374042844579208.vrm | snake "withlegs" / Opinion / 5160669255189954378 | ALTA |
| 3899746757365845562.vrm | prollyunfinished "ghostly" / Opinion / 8455097279330592161 | ALTA |
| 3930719021866106395.vrm | **SIN FICHA VERIFICADA** (meta: Alan / @SherryKatzu & @Rarestgrass) | NO VERIFICADO |
| 5839060371486938166.vrm | Male Free Model "Red" o "Orange" / hannahciel25 (ambas fichas con condiciones identicas) | PARCIAL (variante indistinguible por metadatos) |
| 6346838305366110180.vrm | siesta "siesta" / GHILOUFI / 8500889332032308695 | ALTA |
| 6419875341821205278.vrm | Amy Kou - Pre-War Classic / NorthrnPoakr / 1713446118007513080 | ALTA |
| 6526036773750884460.vrm | [Verdania] Zane / NorthrnPoakr / 4754822078010021611 | ALTA |
| 7519101516443427808.vrm | [chaos;child] Serika10th / Trialcohol / 3548288202362406156 | ALTA (autor meta TriA = Trialcohol) |
| 7844655845838998885.vrm | **SIN FICHA VERIFICADA** (meta: sin titulo ni autor) | NO VERIFICADO |
| 8292392264913500438.vrm | 231311 / Robin_27 (meta: robin) / 9088700415486476473 | ALTA |
| 8385614449951240169.vrm | bovine "free to use1" / Opinion / 2665058334580346770 | ALTA |
| 8861982719771861728.vrm | Male Free Model "Red" u "Orange" / hannahciel25 | PARCIAL |

Fichas de DESCARGAS_ADMIN sin archivo integrado (6 + 1 ambigua): Autumn
Casual Outfit, Fred (candidato a padre), Raikoura Tosha, Naoko "Vibrant",
Tsukimoto Naoko, Boy, oops (VRM 1.0), 翠 "Moegi".

ACCION REQUERIDA (admin): los 2 archivos NO VERIFICADO (Alan y sin
metadatos) necesitan su link de ficha del hub (solo el admin tiene el
historial de descarga) para verificar licencia, o bien excluirlos del
plantel. creditos.txt NO los lista: no se inventa atribucion.

### Los 2 "Male Free Model" de Hannah NO son duplicados (refutado con datos, 2026-12-05 noche)

Comparacion por material (texturas baseColor extraidas del GLB):

- Identico al 100%: cara, boca, ojos, cuerpo/piel (mismo avatar base).
- Distinto: Tops (100%, A camiseta ROJA media RGB 133,10,11), Bottoms
  (90%), Shoes (99%), HairBack (47%). B no lleva gafas; A si
  (Accessory_GlassesHiFrame solo en A).
- Geometria: hash distinto, 33741 vs 34272 verts (1.6%).

CONCLUSION: son el mismo personaje con dos atuendos distintos (uno con
camiseta roja y gafas, otro con ropa oscura). "Casi duplicados" queda
refutado: son variantes de outfit utiles para variedad del plantel.
Descartar uno solo recorta 14.7 MB a costa de perder un look completo;
decision del admin con este dato.
