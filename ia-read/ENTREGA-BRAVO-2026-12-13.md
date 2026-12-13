# ENTREGA BRAVO — 2026-12-13 (sesión 7h30, en curso)

BRAVO — ShakoTan (ex-1th-finishline). Estado al último commit de main.
HEAD: (se actualiza al cierre). Repo: github.com/Ansmoun/1th-finishline.

## 1. Trabajo por demanda (numerado igual que la orden)

### 1. COCHES (buscar, editar, incluir)
Flota al corte: **108 slots** (era 63 al inicio de esta sesión; 51 al inicio
del día). Objetivo 100-125 de la orden CUMPLIDO. Todos Sketchfab con token
por env (nunca impreso), pipeline obligatorio aplicado (reducción → corte →
anclajes), color original, nombres FICTICIOS en el juego.

**Batch 4 (+15, commit 1fb4ab9), slots 63-77:**

| slot | id | fuente (Sketchfab uid) | licencia | tris antes→después | peso MB | anclajes |
|---|---|---|---|---|---|---|
| 63 | casini75 (Horizon C-75 Coupe) | 52d1fddd | CC-BY | 2907→2907 | 0.63 | 7 |
| 64 | fairlady (Hoshino FL Roadster) | cfffafee | CC-BY-NC-SA | 35742→8961 | 1.33 | 7 |
| 65 | hb2k (Kaze HB-2000) | 8492aa13 | CC-BY | 16734→8986 | 0.61 | 7 |
| 66 | hbpsx (Kaze HB-SX) | 1c2fdb3a | CC-BY | 826→826 | 0.65 | 7 |
| 67 | hcr2 (Kaze CR-2 Targa) | 278e2784 | CC-BY | 2362→2362 | 0.32 | 8 |
| 68 | imprdh (Raijin DH Hatch) | 59713723 | CC-BY | 35121→8991 | 0.45 | 7 |
| 69 | imprgrb (Raijin GR Rally) | f77bb455 | CC-BY | 11204→8993 | 0.70 | 7 |
| 70 | kpgc10 (Tsurugi 10 Hako) | d922ecb4 | CC-BY-NC-SA | 34433→8952 | 1.88 | 7 |
| 71 | p206r (Fujin P-206 Rally) | 1a64d2e7 | CC-BY | 4999→4999 | 1.13 | 7 |
| 72 | rsc01 (Kurogane RS-01) | dd49e649 | CC-BY-NC-SA | 6266→6266 | 0.58 | 7 |
| 73 | rx7sr (Tsubasa VII Spirit) | 277e2569 | CC-BY-NC-SA | 34240→8951 | 1.52 | 7 |
| 74 | evorally (Raijin VI Rally) | 9599f148 | CC-BY-NC | 5414→5414 | 2.88 | 7 |
| 75 | kiri94 (Kaze Kiri 94) | b92072c8 | CC-BY | 14638→8979 | 2.50 | 7 |
| 76 | tiara83 (Tsubasa Tiara 83) | 8918b07a | CC-BY | 18755→8982 | 2.6 | 7 |
| 77 | tozzo98 (Kurogane Tozzo 98) | d43bb748 | CC-BY | 17927→8978 | 2.5 | 7 |

Descartados batch 4 (ruedas fusionadas sin corte / baja calidad / peso
irrecuperable): accord96, acty92, chaser, delica, escort, hb1, keicar1
(5 anclajes), keigen2, keitrk2.

**Batch 5 (+16, commit 77fc88c), slots 78-93:**

| slot | id | fuente (uid) | licencia | tris antes→después | peso MB | anclajes |
|---|---|---|---|---|---|---|
| 78 | accordch9 (Kurogane CH-9 Sedan) | (ver LICENSES.md) | CC-BY | 15514→8987 | 0.41 | 7 |
| 79 | db8 (Kaze DB-8 Four) | id. | CC-BY-NC | 24504→8980 | 0.86 | 7 |
| 80 | hatch80s (Hoshino 80 Hatch) | id. | CC-BY | 14126→8984 | 0.35 | 7 |
| 81 | hatchcon (Horizon Concept HB) | id. | CC-BY | 13158→8981 | 0.40 | 7 |
| 82 | hatchmg (Kaze MG Hatch) | id. | CC-BY | 17240→8992 | 0.37 | 7 |
| 83 | mr2sw20b (Hoshino M-2 Sport) | id. | CC-BY | 10249→8994 | 0.39 | 7 |
| 84 | nsx86g (Kurogane NS-X 90) | id. | CC-BY | 24592→8975 | 0.69 | 7 |
| 85 | r32lx (Tsurugi R-32 GT) | id. | CC-BY-NC | 24612→8983 | 0.50 | 7 |
| 86 | r34vs2 (Tsurugi 34 V-Spec) | id. | CC-BY | 10368→8996 | 0.64 | 7 |
| 87 | rx7fd3s (Tsubasa FD3-S) | id. | CC-BY | 7498→7498 | 0.55 | 7 |
| 88 | rx7veil (Tsubasa Veil Wide) | id. | CC-BY | 8196→8196 | 0.46 | 7 |
| 89 | s13dx (Tsurugi 13 DX) | id. | CC-BY | 11618→8997 | 0.45 | 7 |
| 90 | kiri86 (Kaze Kiri 86) | id. | CC-BY | 20314→8981 | 2.39 | 7 |
| 91 | kiri94r (Kaze Kiri 94 Race) | id. | CC-BY | 18042→8984 | 2.01 | 8 |
| 92 | saliasw (Horizon Sialia SW 68) | id. | CC-BY | 18021→8986 | 2.17 | 7 |
| 93 | tozzo98t (Horizon Tozzo 98 GT) | id. | CC-BY | 19431→8979 | 1.98 | 7 |

Descartados batch 5: accord94/civiceg6b/civicsir2/nsxps1b/r34gttb/r34lpb/
supra89b (ruedas fusionadas o 226 mallas), compacthb/modernbox/mr2w20b
(5 anclajes), cressida (0 tris), hatchdro (80 tris, juguete).

**Batch 6 (+14, commit 08e2177), slots 94-107:**

| slot | id (nombre ficticio) | fuente Sketchfab | uid | tris antes→después | peso | anclajes |
|---|---|---|---|---|---|---|
| 94 | chaserwb (Tsurugi Chaser Wide) | Toyota Chaser – Custom JDM Widebody (CREATURELOGY) | 4db76f3e | 254207→9244 | 1.67 MB | 7 |
| 95 | civicdx (Kaze DX Hatch 89) | 1989 Honda Civic DX Hatchback (outpiston) | 7655ee9e | 657423→10023 | 0.59 MB | 7 |
| 96 | crowns170 (Kurogane 170 Majesty) | (ver LICENSES.md) | 6ea9cc4a | 179179→9249 | 1.36 MB | 7 |
| 97 | evo6tme (Raijin VI GSR) | (ver LICENSES.md) | d565cdb2 | 43747→8979 | 1.08 MB | 7 |
| 98 | impreza22b (Kaze 22B STi) | (ver LICENSES.md) | 66bd94bd | 73162→8973 | 0.55 MB | 7 |
| 99 | isf (Kurogane IS-500) | (ver LICENSES.md) | 8860d03c | 38201→8941 | 0.87 MB | 7 |
| 100 | mazda626 (Hoshino 626 GF) | (ver LICENSES.md) | 5d1c556b | 717138→9429 | 0.43 MB | 7 |
| 101 | mr2spy (Hoshino M-2 Spyder) | (ver LICENSES.md) | 9cc8dbbd | 64629→8996 | 0.99 MB | 7 |
| 102 | nsxrna2 (Kurogane NR-X NA2) | (ver LICENSES.md) | d739f061 | 40271→8980 | 0.79 MB | 7 |
| 103 | rx7fc85 (Tsubasa FC-85) | (ver LICENSES.md) | a8fda6c2 | 785121→9244 | 0.57 MB | 7 |
| 104 | s15aero (Tsurugi 15 Aero) | (ver LICENSES.md) | 8afd0769 | 56617→8950 | 1.06 MB | 8 |
| 105 | s30 (Hoshino S30 Z) | (ver LICENSES.md) | 0d9286eb | 196233→8987 | 1.59 MB | 7 |
| 106 | sunny16 (Tsurugi Sunny N16) | (ver LICENSES.md) | 8615496c | 1212881→9294 | 0.56 MB | 7 |
| 107 | z33 (Hoshino Z-33) | 2006 Nissan 350Z (outpiston) | 45ff9a53 | 43101→8944 | 0.58 MB | 7 |

Descartados batch 6 (8): accord98, chariot, ek9, grsupra, gs430, levorg,
supra97, z32 (criterio: ruedas sin separar / anclajes <6 / peso).

### 2. SISTEMAS DE TUNING
- Anclajes por coche (cars/<id_toon>/anclajes.json): **864 zonas verificadas**
  (parts_anclaje 864/864 en flota 108; antes 752/752 en 94).
- FIX pipeline: coches con ruedas ya separadas quedaban con
  `centroide: None` en las zonas rueda_* (fallback bbox del motor; rines
  invisibles). Ahora el centroide/radio se calcula desde las mallas de
  rueda (nsx86g regenerado).
- FIX motor: `CAR_MAX_WHEEL_MESHES` 12→24 con equilibrio por cuadrante
  (model.c): el nsx86g trae 24 mallas de rueda (6 por esquina) y las
  izquierdas, listadas primero, agotaban el cupo.
- **AUDITORIA POST-FLOTA (commits ee0f9e7, c9572d2, eac3411):** el motor
  busca `cars/<basename GLB>/anclajes.json` (tuning.c:206) y 72 coches
  tenían el dir sin el sufijo `_toon` o sin anclajes → tuning al fallback:
  - 57 dirs renombrados `cars/<id>` → `cars/<id_toon>` (git mv).
  - 15 coches VD antiguos (p964, r34, gt86, s13, s2k, mx5, nsx, p930...)
    SIN anclajes → generados con `tools/cars/anclajes_from_glb.py` (NUEVO:
    GLB final → anclajes.json sin Blender; pool de ruedas por nombres como
    batch_pipeline, capo/bumpers por caras, misma convención aprobada).
  - 46 coches más con `rueda_*` nulas o imposibles (x=±0.3, y=0.4 en un
    coche de 1.9x4.5 m — anclas de corte mal transformadas en batchs 5/6)
    parcheados: generador GLB o, en híbridos VD (mazda3, is200t, ae86mm,
    nsx90, keitruck, p206r), los centros que calcula el propio motor
    (`tools/cars/wheel_dump.c`, NUEVO: vuelca wheelCtr de ModelSplitWheels).
  - chaserwb: solo RL/RR (el GLB no trae ruedas delanteras separadas).
  - r34_toon: anclas generadas pero con reserva (fallback geométrico sin
    nombres de rueda) — verificar in-game.

### 3. VINILOS y LLANTAS
- Vinilos: 30/30 coches de los batchs 4-6 OK (vinyl_fleet_test por GLB);
  la flota completa ya estaba verificada en la frontera anterior.
- Llantas: wheeltest **108/108** (ciclo envuelto a 0 exacto, 0 px);
  parts_anclaje 864/864.

### 4. RESTO DEL ROADMAP BRAVO
- **VRM**: fix del handoff anterior (BuildAnim fila/columna) ya en main.
  shake.anim sigue sin fuente .vrma en el repo (no se usa en diálogos).
- **Interiores vacíos ("se ve el piso a través del coche")**: causa raíz
  encontrada y corregida — rlglInit activa backface culling (rlgl.h:2330)
  y raylib no lee doubleSided del glTF; en carrocerías de pared simple la
  cara interna se descarta. Fix: `rlDisableBackfaceCulling()` alrededor del
  bucle de mallas en ModelDrawBody (model.c, commit 86120f2) y en
  TuningDraw para alerón/piezas (tuning.c, commit 68bf434).
- **Morro/cola invertidos**: la sonda auto_yaw resuelve la mayoría
  (brillantes=frontal, rojos=cola). 8 coches quedan en
  `yaw_incierto:empate` (fairlady, kpgc10, p206r, tozzo98, imprdh, hb1,
  acty92, tiara83). Verificación visual A-B intentada (render_car +
  analyze_image) — BLOQUEADA: el servicio de análisis de imagen devuelve
  HTTP 403 toda la sesión. El A-B por píxeles rojos no es concluyente
  (pilotos horneados oscuros + libreas rally con rojo decorativo).
  PENDIENTE de verificación visual (admin o ALFA in-game: 1 minuto).
- Pipeline, mejoras nuevas de esta sesión:
  - `jpegize_glb.py` (tools/cars): re-codifica a JPEG q85 las texturas PNG
    opacas del GLB final (determinista, valida alfa). kiri94 6.5→2.5 MB.
  - batch_pipeline: `jpegize_opaque` en export; `split_lr_wheels` (ruedas
    L/R fusionadas en una malla por eje, hcr2); `drop_junk_outliers`
    (primitivos de plantilla del autor — Icosphere/Cube 2x2x2 — que
    corrompían el origen en evorally); resize_textures ya activado con
    `--texmax` (512 para pesados con alfa real).
  - wheeltest: libera el modelo por iteración (100+ coches no caben en el
    sandbox de 4 GB con todo cargado).
  - render_car (tools/cars): captura PNG de un coche para A-B visual.

## 2. Verificación
- `RAYLIB_BASE=/workspace/raylib RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`
  → 0 warnings (CI de la sesión: grep warning|error = 0).
- Smoke 25 s: rc=124 OK.
- wheeltest 108/108 OK (0 sin ruedas), parts_anclaje 864/864,
  vinilos por-coche 30/30 de los batchs nuevos OK.
- Peso: NINGÚN coche >3 MB tras la pasada final (celica re-corte
  5540→2184 KB; r34 4197→2045 KB q80; s2k 3479→2707 KB q80;
  alto2 3966→3014 KB). jpegize_glb.py con opción `--q N`.

## 3. HEAD final y commits de la sesión
(se completa al cierre)

## 4. Peticiones de interface a ALFA
- MODEL_COUNT 108 en include/model.h (solo se añaden slots al final; ningún
  índice previo cambió). Si ALFA ordena el catálogo (issue #8), avisar:
  los anclajes viven en cars/<id_toon>/ y sobreviven al reorden, pero el
  ModelSlot índice usado por vinilos guardados cambiaría.
- Coordinación en issue #27 (fronteras flota 63, 78 y 108 publicadas; sin
  respuesta de ALFA hasta el corte; default acordado: asumir que no chocan
  y anotarlo en docs/DECISIONES.md).
- Los commits de ALFA (audio P4, steer_qa, FOV punch, eventos) integrados
  por rebase sin conflictos con territorio BRAVO.
- build.sh requiere RAYLIB_BASE y RAYLIB_PLATFORM en el entorno (los
  defaults apuntan a rutas locales del admin).

## 5. Pendientes al cierre (si el tiempo alcanza)
- Verificación visual de los 8 yaw empate (bloqueada por analyze_image 403
  toda la sesión; renders en /tmp/renders y build/renders).
- Nombres reales en los slots legacy 0-59 de g_modelNames (predatos a la
  regla de nombres ficticios); renombrar si el admin lo confirma.
- r34_toon / coches con fallback geométrico: verificación in-game de anclas.
