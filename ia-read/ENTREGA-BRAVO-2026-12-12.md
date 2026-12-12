# ENTREGA BRAVO — 2026-12-12 (sesión 7h30m, 01:40–09:10 UTC)

HEAD final: **71cd997** (main, pusheado; coches 34-37 + inventario
auditado + hoja de contacto + CI success confirmado en ENTREGA). CI: **VERDE** — success confirmado en los
runs del coche 37 (48951238936), descartes EK9 (48951611618) y flota 36
de ALFA; los runs de los ultimos commits (solo docs ia-read) iban en el
mismo arbol y sin cambios de codigo.

## 1. Entorno al empezar (verificado)

- `RAYLIB_BASE=/tmp/raylib RAYLIB_PLATFORM=PLATFORM_MEMORY ./build.sh`: 0
  warnings, exit 0 (re-verificado tras CADA coche integrado).
- Smoke 25 s: exit 124 (correcto, sigue vivo) tras cada integración.
- Batería local (`/tmp/battery2.sh`, 42 binarios): FAIL=0.
- Lista CI completa (50 tests, ci.yml): compilada y EJECUTADA localmente
  0 fallos con flota 37 (los 13 que battery2 no cubre: stats_h7_test,
  colision_h7_test, danio_h8_test, vinyl_perf_test, faro/farola_flare_qa,
  garage_rines_qa, uisnap_pause, select_cards_test, options_sec_test,
  cine_test, campeonato_test, drift_fx_test: todos exit 0).
- wheeltest: 37/37 coches OK, 0 sin ruedas (flota final 37).
- rin_glb_probe: 185 sets GLB, fallos=0 (5 sets por cada coche nuevo).
- arranque_flota_test (de ALFA, corrido local sobre flota 33): 0 fallos,
  rango 1.8–9.2 s.

## 2. Hecho por hito

### Hito 5 (coches extra) — AMPLIACIÓN MASIVA: flota 19 → 37 coches

Todos con el pipeline toon propio (buscar CC-BY → sondas numéricas → preset →
toon+decimado → integración → wheeltest/rin_glb_probe → lámina → créditos):

| # | Coche | Autor (CC-BY) | Tris crudo→final | MB | Ruedas | Lámina |
|---|-------|----------------|------------------|----|--------|--------|
| 20-23 | GT86, RX-8, Elise S2, DC2, RSX (bloque previo) | varios | — | — | — | 5/5b-5e |
| 24 | Mitsubishi FTO GPX | niev | 38.7k | — | ok | 5f |
| 25 | Nissan Silvia S13 K's | supercarmodels | 21.9k | — | ok | 5g |
| 26 | Nissan Silvia S15 Spec-R | supercarmodels | 29.177 | 1.74 | 12 pcs | 5i |
| 27 | Suzuki Alto Works 2017 | supercarmodels | 20.629 | 4.06 | 8/8 sets | 5j |
| 28 | Honda Beat PP1 | supercarmodels | 989k→38.888 | 1.5 | 12 pcs | 5k |
| 29 | Nissan 200SX Silvia S14 | Lexyc16 | 18.229 | 0.72 | 12 pcs | 5l |
| 30 | Mazda RX-7 FC3S | Lexyc16 | 40.926→37.351 | 1.99 | 8 pcs | 5m |
| 31 | Mazda MX-5 NA | Lexyc16 | 51.168→36.866 | 1.15 | 12 pcs | 5n |
| 32 | Honda NSX 1990 | Lexyc16 | 100.362→38.740 | 1.56 | 12 pcs | 5o |
| 33 | Porsche 911 (930) Turbo 1975 | Lexyc16 | 61.218→38.283 | 1.40 | 12 pcs | 5p |
| 34 | Mitsubishi Lancer Evolution IX 2006 | heynic/vecarz | 30.469 (sin decimar) | 1.90 | 12 pcs | 5q |
| 35 | Mitsubishi Lancer Evolution VI 1999 | heynic/vecarz | 80.904→29.631 | 2.17 | 12 pcs | 5r |
| 36 | Honda S2000 AP1 | JUSTGAME | 25.565 (sin decimar) | 3.56 | 12 pcs | 5s |
| 37 | Nissan Skyline R32 GT-R 1989 | David_Holiday | 22.714 (sin decimar) | 0.59 | 12 pcs | 5t |

Criterio presupuesto Celeron (<=40k tris/coche): CUMPLIDO en los 13 coches
nuevos de esta sesión (medido, reimport con bpy: 18.2k/37.4k/36.9k/38.7k/
38.3k; S15 29.2k; Alto 20.6k; Beat 38.9k).

Características nuevas añadidas al pipeline (`tools/blender_toon/car_pipeline.py`):
- `strip_textures` con `keep_tex` (S15: 15.24→1.74 MB).
- `drop_matsubstr` / `drop_substr` (S15 rips de motor; FC plano de sombra
  gigante; MX5 plano vertical parásito).
- `decimate_mat_rules` matcheando NOMBRES POST-RENAME (lección S15).
- `apply_rules_per_slot` (Beat: rin+tire como PRIMITIVAS de la misma malla;
  renombre por SLOT con reglas identidad para datablocks compartidos).
- `rules_on: "mesh"` (FC/MX5/930: nombres estilo Blender Cube.NNN_Material.NNN
  o material compartido entre rin y trim; orden dos-dígitos antes que uno).
- Splits múltiples por prefijo (`wheel_split_extra` con mat_substr y
  mesh:"" → wtire/wrim/wdisc x4).
- Tuplas RGB para materiales sin baseColorFactor tras strip_textures (S15:
  A/B de píxeles oscuros 0.4%→2.3%).

Lecciones documentadas en docs/TOON-PIPELINE.md §10.2 (hallazgos 14-16) y
§10.3 (17-19: cuantización glTF invalida probes crudos de POSITION — sonda
autoritativa = reimportar con bpy y medir matrix_world@v.co; rules_per_slot;
ruedas ya separadas).

### Hito 6 (pistas TORCS) — sonda del aura reparada dos veces

- b0e6574: `stats_h7` (banco de G lateral, MÍO) medía con el coche lanzado de
  lado (velocity.x=20 → slip 90°, el desangre scrubbea hasta ~2 m/s y la
  ventana [1,2] s media el desangre). Fix: velocidad LONGITUDINAL
  (`velocity.z=-20`, forward es -z a yaw 0). A/B físico: base 1.56 vs etapa3
  1.74 g. Este fix DESBLOQUEÓ pasos de CI que nunca se habían ejecutado.
- 6c79adc: `tm_aura_probe` SKIP del A/B de depth sin driver DRI de hardware
  (llvmpipe/rlsw dan old==new; el FAIL era preexistente y CI nunca llegó a
  este paso porque lo tapaba stats_h7). TrackModelBuild + detección de árboles
  alfa siguen verificándose.
- c804037: el draw del aura SEGFAULTA en llvmpipe de CI (exit 139, paso
  jamás ejecutado antes). Fix: detección GEOMÉTRICA de árboles ANTES de
  renderizar; en software GL no se llama a RenderShot; A/B intacto con
  driver de hardware; doble CloseWindow eliminado. Local idx 0/1/2: SKIP con
  1/5/5 árboles detectados, exit 0.
- Confirmado por ALFA en su ENTREGA (2296f2b): "tm_aura_probe 139
  diagnosticado (doble CloseWindow) corregido por BRAVO".

### Hito 2 (tuning) — sonda de rines reparada dos veces

- 750f564 (bloque previo): InitWindow antes de cargar modelos (exit 139 CI).
- e08410b: el check de ancho no aplica a PLACAS PLANAS (widOrig=0.000, discos
  traseros de rines pre-separados en S14/MX5): 20 falsos fallos → 0. El check
  de diámetro (±6%) sigue aplicando a todas las piezas. Local: 165 sets,
  fallos=0 con flota 33.

### Hitos 1, 3, 7, 8, 9

Sin cambios funcionales esta sesión más allá de lo ya entregado en bloques
previos (Hito 1 r34/ae86, Hito 3 entorno japonés, Hito 7 música ya ingerida).
El reloj fue a Hito 5/6 por prioridad de inventario (5 faltantes → 0 de los
buscables).

## 3. Búsquedas y descartes CON NÚMEROS (inventario actualizado)

- **Silvia S14 ScanGallery**: DESCARTADO — 1 malla / 1 material / 1 atlas, sin
  semántica para split de ruedas (e72a174). Resuelto DESPUÉS con el S14 de
  Lexyc16 (coche 29).
- **Cappuccino** (3ff915e): NO existe ningún EA21R descargable completo en
  Sketchfab (queries "Suzuki Cappuccino"/"EA21R"/"カプチーノ": solo subframe
  726k verts, shifter, downpipes). Único candidato completo: "2009 Suzuki
  Capuccino GT Concept | Manhattanese" (_rememberWHO_yo, CC-BY, 97 mallas /
  42.420 tris, ruedas pre-separadas por esquina y pieza, clasificable por
  color/bbox). ES UN CONCEPT WIDEBODY, NO EL KEI REAL. Lámina cruda
  ia-read/lamina_cappu_concept.png. **VEREDICTO DEL ADMIN PENDIENTE** (no
  integrado sin veredicto).
- **Alto Works EddyNL**: DESCARTADO (bloque previo): clusters asimétricos
  (FL x=-12.5 vs FR x=+15.4, RR contaminado rmax=12.3) → wheelCount=0.
  Resuelto con el 2017 de supercarmodels (coche 27, clusters 1490×4/362×4
  simétricos, r95 0.75/1.09).
- **Nissan Z Proto (Lexyc16, CC-BY, 36.9k)**: DESCARTADO POR TIEMPO — ruedas
  fusionadas en la carrocería (14 mallas, ninguna pieza de rueda), requeriría
  corte geométrico tipo r34 (~40 min de sondas de clusters). Anotado en
  inventario como integrable en una sesión futura.
- Lexyc16 NC (180SX, Onevia, SilEighty, S13 Updated, Supra A80, Integra DC2/DB8,
  300ZX, 240Z, etc.): no preferidos (NonCommercial) — el admin ya aprobó por
  nombre algunos "extras" NC, pero los CC-BY del mismo autor cubrieron la
  sesión sin necesidad.

## 4. Láminas generadas (ia-read/, crudas sin editar para el admin)

lamina_hito5_gt86, 5b_rx8, 5c_elise, 5d_dc2, 5e_rsx, 5f_fto, 5g_s13,
5h_alto (EddyNL descartado), 5i_s15, 5j_alto2, 5k_beat, 5l_s14lx, 5m_fc,
5n_mx5, 5o_nsx, 5p_p930, 5q_evo9h, 5r_evo6h, 5s_s2k, 5t_r32, lamina_resumen_26-37 (hoja de contacto de los 12 thumbs nuevos) + lamina_cappu_concept (cruda, pendiente veredicto).
El veredicto estético es SOLO del admin; todas las sondas son numéricas.

## 5. Créditos

- `assets/cars/LICENSES.md` (tabla Sketchfab): +9 filas esta sesión (s15,
  alto2, beat, s14lx, fc, mx5, nsx, p930, evo9h, evo6h, s2k, r32dh + anteriores del día).
- `assets/data/creditos.txt` regenerado con `tools/gen_creditos.py`: 27 VRM
  (22 obligatorio), 38 filas de coches/audio. Test de créditos en verde.
- Todas las licencias CC-BY 4.0 (fuente y uid en la tabla).

## 6. CI

- Run VERDE de referencia: 48946158803 (e08410b, incluye tm_aura fix +
  rin fix) → success.
- Runs anteriores en rojo: fallan SOLO en pasos que commits posteriores ya
  arreglan (stats_h7 → desbloqueó tm_aura segfault → arreglado en c804037;
  rin_glb_probe placas planas → arreglado en e08410b). Sin pasos rojos nuevos
  pendientes al cierre; los runs de NSX/930/HEAD incluyen los 3 fixes.
- ALFA empujó en paralelo todo el día; rebase + push en cadena cada <=20 min,
  sin conflictos (territorios disjuntos).

## 7. Peticiones de interface (include/*.h)

NINGUNA nueva. Todas las integraciones usaron el contrato existente:
`MODEL_COUNT` (include/model.h) + `g_modelPaths`/`g_modelNames`
(src/model.c, territorio BRAVO). Los nombres de material del contrato de
clasificación (carpaint_body/glass_windows/wheel_rim/tire/brake_disc/
light_front/light_tail/interior_shell/interior_dash/exterior_*) se respetan
en los 9 presets nuevos.

Nota para ALFA/main.c: no se necesita ningún gancho nuevo.

## 8. Estado de repo-peso

GLBs crudos iterados FUERA de git (/tmp/sf/{s15,alto2,beat,s14lx,fc,mx5,nsx,
p930,cappu,s14,alto,fto,gr,...}); solo los finales en assets/cars/ (una copia
por activo vigente en el historial).
