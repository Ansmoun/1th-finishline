# ENTREGA BRAVO — 2026-12-12 (tarde, sustitución de flota + tuning)

Sesión BRAVO (assets). Orden vigente: ORDEN-BRAVO-2026-12-12 + instrucciones
del admin en chat: (1) cero coches de Stunt Rally, (2) reemplazos y toonificado
del proceso completo, (3) terminar pendientes: más bumpers/parachoques y
alerones separados 1 por GLB.

## Estado de entrada

- Flota 21 toon (inicial) (retirada Stunt Rally en dab40d9, sesión previa).
- Raylib master + Blender 4.2.14 LTS headless operativos (/tmp, efímero).
- build.sh PLATFORM_MEMORY 0 warnings, smoke 25 s exit 124.

## 1. Alerones separados (hecho, sesión previa de este turno)

- `tools/cars/split_alerones.py`: 8 alerones 1-GLB-por-alerón en
  `assets/tuning/alerones/` (5 BCL + 3 DevPoly), base z=0, centro x=0.
- tuning.c: kSpoilerGlbPaths[8], TUNING_SPOILER_COUNT 12 (commit 974bbbc).
- Lámina: `ia-read/laminas-sesion-2026-12-12/hoja_alerones_8.png`.

## 2. Flota: +11 coches toon nuevos (21 → 32)

Criterio de aceptación: build 0 warnings, smoke 25 s exit 124, wheeltest
32/32 OK (0 sin ruedas, 0 problemas, ciclo envuelto a 0 exacto), ≤40k tris
por coche, thumbs 31/31, CI verde (stats_h7_test, garage_test,
arranque_flota_test, rin_glb_probe 155 sets 0 fallos, garage_rines_qa).

| Coche | Origen (CC-BY) | Tris finales | Ruedas | Notas de pipeline |
|---|---|---|---|---|
| Ford Focus RS | amogusstrikesback2 (2f018e56) | 27117 | 12 | reglas semánticas; luces front/back mezcladas → light_front |
| Porsche 911 (993) Carrera 4S | s0h1o9b (5d90416b) | 6556 | 8 | ruedas por eje fusionadas → 4 wheel_split_extra (2 cortes por eje) |
| Lamborghini Veneno | adamharmstrong (b7f7df0f) | 7542 | 8 | mm-scale ×41.8; sin mallas de luces (menor) |
| Suzuki Escudo Pikes Peak | maregajavier (84d8aa5c) | 2647 | 8 | ruedas por esquina; yaw 180 por overhangs (1.61 vs 2.00) |
| BMW M3 GT2 | amogusstrikesback2 (82726cd7) | 11382 | 8 | mat_0=neumático (d65) / mat_1=llanta (d54) por sonda |
| Hyundai i20 WRC | amogusstrikesback2 (ebed05a1) | 24299 | 12 | drop de 30 mallas _DAMAGE/shattered/BROKEN |
| Mazda 3 2011 | ImperialBlue3D (4557b1ab) | 3564 | 4 | 1 malla: wheel_split por clusters medidos (±0.93, ±1.50) |
| Subaru Impreza WRX STi GDB | Car2022 (0e51cd4c) | 9648 | 4 | wheel_split 4 clusters (±3.39, ±5.105), r_cut 1.30 |
| Toyota Celica GT-Four ST205 | Car2022 (61dd3dc3) | 37538 | 12 | decimado carpaint 0.85; regla mattext antes que matt |
| Ferrari 360 Modena | tangwang920 (47ddc201) | 38700 | 12 | decimado interior 0.25 (69k → 38.7k) |
| BMW Serie 5 F11 Touring | szymonpasterczyk (0d67f00d) | 39215 | 8 | ruedas en el cuerpo, wheel_split ±0.95/±1.48; decimado 74k → 39.2k |

- Yaw resuelto por sondas numéricas (overhangs de axles y sonda de luces:
  píxeles brillantes/rojos por extremo, ej. impreza08 100 px brillantes en
  +Y vs 0 en −Y → yaw 0). analyze_image caído (HTTP 403 toda la sesión):
  verificación 100% PIL/numpy + láminas crudas para el admin.
- Descartado con números: **brz** (supercarmodels, silueta frontal W/H 2.38
  vs 1.37 real; extremo +Y colapsado 60×17 px; proporciones 17×8.5×2.5,
  nombres tipo Meshpart). Lámina: raw_brz.png.
- No integrado (documentado): **focus00** (79k, liverie Gendarmerie que
  exige re-texturizado). Queda en /tmp/sf para un turno futuro.
- Actualización tardía: el candidato "bmwx3" resultó ser un BMW Serie 5
  F11 Touring (sonda de dimensiones 4.89 m + búsqueda por autor) y SÍ se
  integró (32.º coche, ruedas extraídas del cuerpo con wheel_split).
- Créditos: 10 filas nuevas en assets/cars/LICENSES.md; creditos.txt
  regenerado (31 filas). UIDs verificados contra la API de búsqueda
  (corregidos los del resumen de sesión previa, que estaban mal).

## 3. Tuning: bumpers/parachoques + alerones Evo VI

- `tools/cars/split_bumpers.py` (nueva). Convención alerones: origen =
  punto de montaje, centro x=0, base z=0, material único plano blanco
  pintable. Sin offsets globales (feedback B4 respetado).
- `assets/tuning/bumpers/` (6 piezas): bumper-s14-supermade (15000 tris,
  decimado 0.30 desde 50k, 1.69 m), bumper-evo6-a/b/c (8.5-13.8k, 1.77 m,
  kit Oppenheimer separado por malla), bumper-rear-universal (Dubina 3024
  tris, 1.75 m), rear-kit-universal (Innova 392 tris, 1.89 m).
- `assets/tuning/alerones/aleron-evo6-{a,b,c,d}.glb`: 4 alas del kit
  Oppenheimer (4172-11292 tris, 1.25-1.52 m).
- LICENSES.md nuevos (bumpers) + sección Lancer VI (alerones);
  gen_creditos.py ampliado con la etiqueta Bumpers; creditos.txt OK.
- Láminas: `ia-read/laminas-tuning-2026-12-12/` (10 laminas + hoja).

## 5. Interior de carreras (3 piezas universales)

- `assets/tuning/interior/`: jaula-universal.glb (2.09×3.73×1.99 m,
  origen = centro del suelo del habitáculo), baquet-universal.glb
  (Bride, 0.81×0.82×1.20 m, origen = suelo bajo los raíles),
  volante-universal.glb (0.358 m de diámetro, origen = centro de la
  columna). Convención de piezas: centro x=0, base z=0, material plano
  blanco pintable. Ingesta: `tools/cars/ingesta_interior.py`. Láminas:
  `ia-read/laminas-tuning-2026-12-12/`. Commit da1861b.

## 6. Escapes universales (3 piezas)

- `assets/tuning/escapes/`: escape-tg001.glb (766 tris, 0.13×0.44×0.13 m,
  escala real), escape-drift.glb (8960 tris, sistema completo
  1.10×4.86×1.54 m, cm→m), escape-muffler.glb (7560 tris, 1.10×0.28×0.21 m,
  mm→m). Misma convención de piezas (origen = punto de montaje, centro
  x=0, base z=0, material blanco). Ingesta: `tools/cars/ingesta_escapes.py`.
  Créditos añadidos a `assets/data/creditos.txt` vía gen_creditos.py
  (etiqueta "Escapes") + `assets/tuning/escapes/LICENSES.md`. Commit 862dd56.

## 7. Capos con toma de aire (3 piezas)

- `assets/tuning/capos/`: capo-scoop-a/b/c.glb (~1870-2270 tris cada uno,
  normalizados a ~0.57×1.20×0.35 m; planos de suelo basura de las fuentes
  descartados con regla 1.4× malla principal). Ingesta:
  `tools/cars/ingesta_capos.py`. Láminas: `ia-read/laminas-capos-2026-12-12/`.
  Créditos etiqueta "Capos". Commit 58689a4.

## 8. Parachoques delantero+trasero frear (2 piezas)

- `assets/tuning/bumpers/bumper-front-frear.glb` (928 tris,
  1.70×0.24×0.34 m) y `bumper-rear-frear.glb` (768 tris, 1.70×0.24×0.16 m),
  separados de "Front And Rear Bumper 3d" (rice129, CC-BY). Ingesta:
  `tools/cars/ingesta_bumper_fr.py`. Láminas:
  `ia-read/laminas-tuning-2026-12-12/lamina_bumper-{front,rear}-frear.png`.
  Créditos añadidos. Commit 6c20c54.
- Descartado "Nissan Silvia S15 Custom Bumper - FR Legends" (SBast):
  derivado de assets de otro juego (mismo principio que el blacklist
  nfs/forza/gta/minecraft); no ingerido sin visto bueno del admin.
- Faldones (side skirts): sin candidatos utilizables en Sketchfab con
  licencia válida tras 6 queries (solo ropa y un scan completo de S15).
  Pendiente para otro turno o de fabricación propia.

## 9. Alerones universales, 2.ª tanda (4 piezas)

- `assets/tuning/alerones/`: aleron-jolly.glb (508 tris, 1.66 m),
  aleron-uni1.glb (1808 tris, 1.46 m), aleron-uni2.glb (3072 tris,
  1.62 m), aleron-gt3rs.glb (1416 tris, 1.60 m, escala x0.138). Convención
  Z-up como los evo6. Ingesta: `tools/cars/ingesta_alerones2.py`. Láminas:
  hoja_alerones2.png. Créditos añadidos. Commit da33943.
- aleron-bcl descartado como duplicado del kit BCL ya separado (aleron-gt-*).
- Nota interface: TUNING_SPOILER_COUNT 12 → 16 si el admin aprueba estas 4
  (más las 4 evo6 ya avisadas en §Petición 2 → 20).

## 10. Clutter de taller/calle (7 props)

- `assets/decor/clutter/`: pila-llantas.glb (960 tris), bidon-rustido.glb
  (812), caja-herramientas.glb (616, x0.61 → 1.00 m), basura-01/02/03.glb
  (3 pilas separadas, 58-122 tris), letrero-neon.glb (7094, x0.0292 →
  3.00 m). Materiales/UVs originales conservados. Ingesta:
  `tools/cars/ingesta_clutter.py`. Láminas:
  `ia-read/laminas-clutter-2026-12-12/`. Créditos etiqueta "Decor".
  Commit 1bd80d8.

## 11. Props de calle JP (20 piezas)

- `assets/decor/calle/`: poste-electrico.glb (5594 tris, 9.09 m),
  semaforo-jp.glb (8644, 7.0 m), buzon-jp.glb (13002, 2.81 m) + kit
  "Japanese Street Props" (alienkatgames, 3245 tris / 29 mallas) separado
  por prefijo en 17 props: marcas viales (crosswalk/fork/parking/
  school-zone/stop, planas), poste 11.4 m, sign-pole, farolas completa y
  media, traffic-light, pedestrian-light, store-sign, transformer,
  fusebox, cables (wires/thick-wire/wires-free). Ingesta:
  `tools/cars/ingesta_calle.py`. Láminas:
  `ia-read/laminas-calle-2026-12-12/` (hoja_calle.png, 20 assets).
  Créditos etiqueta "Calle". Commit a6befbe. Cubre "postes eléctricos,
  señales JP, muros/cables" del §3 del inventario; falta integración en
  decor.c/japon.c (decoraciones ya cargadas ahí: ganchos BUSH_GLBS-like).

## 12. Guardarrayas GLB (3 piezas) y acantilados (8 piezas)

- `assets/decor/vias/`: guardarraya-parapet.glb (540 tris, segmento
  2.80×0.55×1.12 m), guardarraya-wbeam.glb (1704, viga W 4.00 m) y
  guardarraya-terminal.glb (1232, 0.97 m). Alternativas instanciables al
  guardarraya procedural de japon.c C3 (kRailT/kRailY): NO sustituyen
  nada sin visto bueno. Ingesta: `tools/cars/ingesta_vias.py`. Láminas:
  `ia-read/laminas-vias-2026-12-12/`. Commit a5ed11d.
- `assets/decor/rocas/`: acantilado-a.glb (5746 tris, 25.3×27.5×10.3 m),
  acantilado-b.glb (3183, 11.3×13.7×9.0 m) y kit "Low Poly Rock Cliffs"
  separado en acantilado-c01..c06.glb (236 tris cada uno, 4.8-19 m).
  Cubre "acantilados grandes" del §3 del inventario. Ingesta:
  `tools/cars/ingesta_rocas.py`. Láminas: `ia-read/laminas-rocas-2026-12-12/`.
  Commit a509267.

## 4. Hojas de revisión para el admin

- `ia-read/laminas-reemplazos-2026-12-12/`: laminas toon de los 10 coches
  nuevos, raw de candidatos, `hoja_coches_31.png` (flota completa 31).
- `ia-read/laminas-tuning-2026-12-12/`: 10 piezas nuevas + hoja, más
  bumpers frear y hoja_bumpers_fr.png.
- `ia-read/laminas-escapes-2026-12-12/`: 3 escapes + hoja_escapes.png.
- `ia-read/laminas-capos-2026-12-12/`: 3 capos + hoja_capos.png.
- `ia-read/laminas-clutter-2026-12-12/`: 7 props de taller + hoja.
- `ia-read/laminas-calle-2026-12-12/`: 20 props de calle JP + hoja.
- `ia-read/laminas-vias-2026-12-12/`: 3 guardarrayas + hoja.
- `ia-read/laminas-rocas-2026-12-12/`: 8 acantilados + hoja.

## Verificación final (re-ejecutada tras los 4 commits de tuning)

- `RAYLIB_BASE=/tmp/raylib RAYLIB_PLATFORM=PLATFORM_MEMORY ./build.sh` →
  0 warnings, binario OK.
- smoke 25 s → exit 124 (correcto).
- wheeltest 32/32 OK (RESUMEN: ok=32 problemas=0 sinRuedas=0).
- stats_h7_test OK, garage_test 0 fallos, arranque_flota_test OK (0 fallos),
  rin_glb_probe 155 sets 0 fallos, garage_rines_qa OK (0 px fuera de franja).
- gen_creditos OK (27 VRM, 32 filas coches/audio/música, +3 Escapes
  +3 Capos +7 Decor +20 Calle +3 Vias +8 Rocas).
- glbprobe (tools/cars/glbprobe.c, LoadModel raylib de TODAS las piezas
  nuevas de tuning+decor): ok=50 fallos=0 de 50 piezas.

## Commits (main)

- 99cbd2f Flota: +3 (Focus RS, 964, Veneno) 24/24
- e8bd98f Flota: +3 (Escudo, M3 GT2, i20) 27/27
- 622cdda Créditos 6 coches + uids reales
- de6deca Láminas crudas y toon (admin)
- 62b0d2b Flota: +2 (Mazda 3, Impreza) 29/29
- 0bcff21 Flota: +2 (Celica, 360 Modena) 31/31
- + F11 Touring como 32.º coche (commit final de tarde)
- ff27a67 Tuning: 6 bumpers + 4 alerones Evo VI
- da1861b Interior de carreras (jaula/baquet/volante)
- 862dd56 Tuning: 3 escapes universales + créditos + láminas
- 5f618b0 ENTREGA: secciones interior y escapes
- 58689a4 Tuning: 3 capos con toma de aire + créditos + láminas
- 6c20c54 Tuning: parachoques frear separados + créditos + láminas
- da33943 Tuning: 4 alerones universales nuevos + láminas
- 1bd80d8 Decor: 7 props de clutter + créditos + láminas
- a6befbe Decor: 20 props de calle JP + créditos + láminas
- a5ed11d Decor: 3 guardarrayas GLB + créditos + láminas
- a509267 Decor: 8 acantilados low-poly + créditos + láminas
- + commit final de hojas y esta ENTREGA.

## Peticiones de interface (para ALFA / coordinación)

1. **Bumpers**: no hay sistema de parachoques en tuning.c todavía. Propongo
   kBumperGlbPaths + TuningBumperCount/Name/Cycle + anclaje por bbox del
   coche (morro: y = bbox_frontal − pieza.d_y/2; base z al suelo). Las 6
   piezas ya cumplen la convención de alerones. patch sugerido disponible
   si ALFA prefiere el gancho en su territorio (car.c dibuja).
2. **Alerones Evo VI**: añadir 4 variantes más a kSpoilerGlbPaths si el
   admin las aprueba (TUNING_SPOILER_COUNT 12 → 16).
3. **Interior + escapes**: piezas listas para ganchos futuros
   (jaula/baquet/volante en cámara interior o garaje; escapes en tuning).
   Ninguna se referencia todavía desde juego: veredicto estético del admin
   primero (láminas en ia-read/laminas-tuning y laminas-escapes).
4. Los 10 coches nuevos entran por g_modelPaths (model.c); save.c usa
   carId string → sin migración.

## Deuda / pendientes para el próximo turno

- bmwx3 y focus00 sondeados no integrados (ver §2).
- mazda3: ventanas integradas en el mismo material del cuerpo (fallo
  menor; lámina para decidir el admin).
- Láminas hoja_coches de la sesión 2026-12-12 (matutina) desactualizadas:
  sustituidas por hoja_coches_31.png.

---

## ADDENDUM tarde final: música DOVA-SYNDROME + renovación tuning (petición directa del admin)

### Música: portal japonés acordado (DOVA-SYNDROME / dova-s.jp)

Barrido con `tools/ingesta_dova.py` (NUEVO): 149 ids de pista en las
categorías fast/intense/edm/game/rock/refreshing → 4 candidatos con BPM
declarado 148-185. Descarga vía URL firmada del player (el form de
descarga directa exige login). Licencia CC-BY 4.0 verificada por página.
Pipeline: primer pico de energía → crossfade cola→pre-roll 3 s → resample
22050 Hz mono → RMS 0.85 (mismo invariante que ingesta_bgm.py).

| Pieza (assets/audio) | Origen | BPM | Loop medido |
|---|---|---|---|
| race_kabuki_dancing.wav | 歌舞伎ダンシング, 山口 壮 — dova-s.jp/bgm/detail/3376 | 160 (declarado=medido) | 87.1 s |
| race_otokomatsuri.wav | 漢祭り, 山口 壮 — dova-s.jp/bgm/detail/5599 | 170 (detector mide 85, octava abajo) | 90.0 s |

Descartes: 風切 (dova-s.jp/bgm/detail/6917) 54.1 s de fuente — no llega al
invariante 90-120 s; candidato conservado en docs/verificacion/musica/.
かけっこ競争 (detail/1272, 150 BPM, loop=True) sin descargar, reserva.

Créditos: filas en assets/audio/LICENSES.md, creditos.txt regenerado
(gen_creditos verde). Orígenes guardados en docs/verificacion/musica/.

**PATCH SUGERIDO para main.c (territorio ALFA, no editado):**

```c
// include/music.h o donde viva MUSIC_PIECES
-#define MUSIC_PIECES 16
+#define MUSIC_PIECES 18
// kMusicPieceFiles[]: añadir al final
+    "assets/audio/race_kabuki_dancing.wav",   // DOVA 3376, 160 BPM, CC-BY
+    "assets/audio/race_otokomatsuri.wav",     // DOVA 5599, 170 BPM, CC-BY
```

### Renovación de llantas y alerones para los assets nuevos (ya jugable)

- **Alerones**: TUNING_SPOILER_COUNT 12 → 20 (include/model.h);
  kSpoilerGlbPaths + nombres + cache 16 en src/tuning.c. Nuevas 8:
  evo6 a-d + jolly/uni1/uni2/gt3rs. Verificación: spoiler_anclaje
  640/640 (32 coches × 20), A/B de píxeles entre variantes con
  diferencias 2005-4166 px (sonda /tmp/spbbox.c). Commit a5d931f.
- **Rines**: TUNING_RIMGLB_COUNT 5 → 10; rin-devpoly-{f..j}.glb extraídos
  del pack DevPoly (tools/cars/split_rines2.py), convención pivote centro/
  axle X/ancho 0.6 m, ~70-146 KB cada uno. Verificación: rin_glb_probe
  320 sets 0 fallos, garage_rines_qa OK, garage_test 0 fallos,
  wheeltest 32/32. Precios 2600-3400 en celdas f-j. Commit 78c7baf.

### Commits añadidos (main)

- fbaa57a / 83fb0b4 inventario actualizado
- a5d931f Alerones: 12 → 20 variantes jugables + sonda AB
- 78c7baf Rines: 10/10 celdas DevPoly (f-j) jugables + precios
- 1e8f30f Musica: 2 pistas DOVA-SYNDROME adaptadas a loop ~90 s
- (este addendum)

---

## ADDENDUM 2: sistema de montaje de piezas GLB universales (bumpers/escapes/capos)

Las 8 piezas GLB de las secciones 6-8 ya están MONTABLES sobre cualquier
coche desde tuning.c (mi territorio): nada queda esperando un gancho de
geometria, solo la UI del garage y la persistencia (territorio ALFA).

- **include/model.h**: TUNING_BUMPERF_COUNT/BUMPERR_COUNT (1), ESCAPE_COUNT
  (3), CAPO_COUNT (3), kinds TUNING_PART_* y campos bumperF/bumperR/escape/
  capo en TuningState (default 0 = oem). API: TuningCycleBumperF/R/Escape/
  Capo, TuningPartName(kind, v), TuningPartAABB(kind, v) para sondas.
- **src/tuning.c**: cache estatico de GLBs (misma politica que alerones/
  rines), escala y anclaje derivados del bbox del coche y de la pieza
  (medidos con partsbbox: bumpers 1.70 m de ancho, capos 0.57x1.21 m,
  escape-drift sistema completo 4.86 m que se acota por altura). Dibujo
  por rlTranslatef+rlScalef+DrawMesh (patron alerones; DrawMesh con matriz
  NO combina con el stack en el renderer software, se verifico con A/B).
- **Sondas**: tools/cars/parts_anclaje.c -> 256/256 (32 coches x 8 piezas:
  extremo correcto, sin flotar, en anchura). tools/cars/parts_ab.c ->
  A/B de render vs base: bumperF 384 px, bumperR 40 px, escape 842 px,
  capo 2003 px de diferencia en el coche idx 1. Lamina:
  ia-read/laminas-parts-2026-12-12/hoja_parts_ab.png.
- **Regresion**: build 0 warnings, smoke 25 s exit 124, spoiler_anclaje
  640/640, wheeltest 32/32. Commit 86c5528.

**PATCH SUGERIDO para garage.c (territorio ALFA)** — exponer el ciclo en
el menu de tuning, igual que spoiler (garage.c:746):

```c
else if (i == GAR_ZONE_COUNT + 2) TuningCycleBumperF(sl);
else if (i == GAR_ZONE_COUNT + 3) TuningCycleBumperR(sl);
else if (i == GAR_ZONE_COUNT + 4) TuningCycleEscape(sl);
else if (i == GAR_ZONE_COUNT + 5) TuningCycleCapo(sl);
```

**PATCH SUGERIDO para save.c** — persistir 4 ints nuevos por coche
(SaveGetCarTuning hoy devuelve solo spoiler/color/wheelSet; las piezas
nuevas no sobreviven al guardado todavia):

```c
/* SaveGetCarTuning / SaveSetCarTuning: anadir bumperF, bumperR,
   escape, capo (o una version v2 del registro de tuning por coche). */
```
