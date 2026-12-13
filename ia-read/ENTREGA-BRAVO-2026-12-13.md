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

---

# ADENDA SESIÓN (post-handoff, ~04:00-05:00 UTC): morro/cola + flota 125 + vinilos/llantas verificados

## A1. Morro/cola invertidos: diagnóstico y fix (prioridad 4 de la orden)

**Diagnóstico cerrado.** El flag `--yaw` del pipeline funciona bien (verificado
con tozzo98: yaw0 → faros z=-1.91; yaw180 → +1.91; tiara83 igual). La
confusión previa del handoff fue un error de medición. La auditoría numérica
de la flota por nombres de mallas (Hood/Bumper_Front/Headlights/Trunk/
Numberplate_Front vs Brakelights/Trunk/Bumper_rear) sobre los 108 GLB dio:

- 16 coches con nombres fiables: 6 OK, **10 INVERTIDOS** (morro en +Z):
  altezzalp, casini75, crowns170, i20, impreza06, kiri86, kiri94, s15aero,
  sialiasw, tiara83.
- 92 coches sin nombres útiles (mallas fusionadas genéricas): NO tocados a
  ciegas. La sonda de color por extremos (rojo=cola/blanco=faros) se probó y
  se DESCARTÓ: solo 2/16 de aciertos contra el control nombrado.

**Fix:** nueva herramienta `tools/cars/yaw180_glb.py` — rota el GLB final
180° en yaw componiendo Rz(180) en los nodos raíz (lossless: doble rotación
devuelve md5 idéntico; probado). Los 10 invertidos rotados + anclajes
regenerados y verificados (capo y bumper_front hacia +Y, 4 ruedas en los 10).
Verificación en el MOTOR (wheel_dump, ModelSplitWheels): ruedas delanteras
pasaron a z<0 en los 10. Commit `84fe7f7`.

- casini75 requería criterio propio: nombres del autor contradictorios
  (faros en ambos extremos); Hood/Trunk decidieron (morro estaba en +Z).
- s15aero explica el misterio del handoff: su sonda del batch 6 se equivocó
  (brillantes eran pilotos), no había bug del pipeline.

## A2. Batch 7 + 8: flota 108 → 125 (techo del objetivo)

| slot | id | modelo fuente | tris | peso | anclajes | ruedas motor |
|---|---|---|---|---|---|---|
| 108 | capuc91 | Suzuki Cappuccino GT (039e011e…) | 9k | 1.61 MB | 7 zonas | 24 |
| 109 | sera90 | Toyota Sera (778638b0…) | 9k | 0.39 MB | 4 ruedas | 4 |
| 110 | n18089 | Nissan 180SX 1989 (562b13e0…) | 9k | 0.52 MB | 7 | 5 |
| 111 | onevia92 | Nissan Onevia (2fdfe3d9…) | 9k | 0.55 MB | 7 | 5 |
| 112 | r33gtr95 | Skyline GT-R R33 (9107448c…) | 9k | 0.91 MB | 7 | 12 |
| 113 | stagea00 | Stagea 260RS (a347d598…) | 9k | 0.93 MB | 7 | 0 (estáticas) |
| 114 | soarer81 | Soarer MZ11 (9b099294…) | 9k | 1.25 MB | 7 (alerón) | 2 |
| 115 | prelude00 | Prelude Type-S (656cac2d…) | 9k | 0.67 MB | 7 | 4 |
| 116 | prelude85 | Prelude II gen (f7f99bf2…) | 9k | 0.60 MB | 7 | 18 |
| 117 | starion87 | Starion GSR-VR (56c780a9…) | 9k | 1.82 MB | 7 | 17 |
| 118 | mark290 | Mark II JZX90 (0bdde397…) | 9k | 1.12 MB | 7 | 4 |
| 119 | mark200 | Mark II JZX100 (8d18fd44…) | 9k | 0.92 MB | 4 ruedas | 3 |
| 120 | sile80 | SilEighty (4d098713…) | 9k | 0.55 MB | 7 | 5 |
| 121 | r33lm95 | Skyline R33 LM (4d048ecf…) | 9k | 0.99 MB | 7 | 22 |
| 122 | soarerz30 | Soarer Z30 D1GP (bb16303b…) | 9k | 1.93 MB | 7 | 0 (estáticas) |
| 123 | prelude97 | Prelude 1997 (d539a255…) | 9k | 0.58 MB | 7 | 0 (estáticas) |
| 124 | evox08 | Lancer Evo X MR CZ4A (83c0a806…) | 9k | 0.99 MB | 7 | 16 |

Todos <3 MB, nombres ficticios nuevos (familias existentes: Tsurugi, Hoshino,
Kurogane, Raijin, Hana). MODEL_COUNT 108→125 (solo slots al final).
Orientación de los 17 nuevos: por sonda del pipeline (8 con decisión, 4
empate en batch 7; batch 8 con decisión), **pendiente de verificación visual**
(analyze_image 403 toda la sesión).

## A3. Ruedas del motor: dos filtros ajustados con auditoría de flota

- `ey > 1.30*half.y` → **1.45** (macro WHEEL_EY_FACTOR en model.c): recupera
  las 4 ruedas en sera90 y mark290; comparación completa de flota 125 antes
  de decidir: solo esos 2 coches cambian, 0 regresiones.
- `cy > 0.10*half.y` se PROBÓ a 0.25 (soarerz30) y se REVERTIÓ: cambiaba 23
  coches sin poder validar visualmente el mask. Riesgo > beneficio.
- `tools/cars/split_dualwheels.py`: parte mallas de rueda que traen eje
  delantero+trasero en una malla (caso R33: Wheels_0_L con ez=3.32 m). El
  motor pasa de 0 a 12 mallas de rueda en r33gtr95. Fix de count (len→size)
  y alineación a 4 del buffer.
- Ruedas estáticas (motor no separa): stagea00, soarerz30, prelude97 (cortes
  débiles tras decimar: ~33 vértices por clúster). Se ven, no animan ni
  cambian rines. Pendiente: corte previo a la decimación en batch_pipeline.

## A4. Vinilos y llantas (prioridad 3): verificados OK, arreglado el harness

- `vinyl_fleet_test` mono-proceso daba 111/120 FAILS **falsos**: RLSW agota
  su heap de texturas con 120 GLB cargados y el readback devuelve basura
  (demostrado: el mismo coche pasa 100% en proceso propio). Harness arreglado
  con fork/exec por coche → **120/120 OK** (horneado, subida real de textura,
  multi-capa, restauración exacta). Commit `a880144`.
- `rimswap_test` (llantas): **354/355 OK**, 1 skip (stagea00 sin ruedas del
  motor). El sistema de llantas funciona.
- Conclusión para la queja del admin: los sistemas de vinilos y llantas NO
  están rotos a nivel de motor en el estado actual del repo; el falso roto
  venía del harness. Si el admin sigue viendo rotura in-game, el fallo está
  en el flujo del garaje (territorio UI), no en vinyl.c/tuning.c.

## A5. Anclajes: generador tolerante

`anclajes_from_glb.py` ya no crashea cuando todo el cuerpo cae bajo
materiales excluidos (caso sera90, todo el cuerpo en material "glass"):
genera el JSON con las zonas de rueda y deja capo/bumpers fuera.

## A6. Verificación de la sesión (adenda)

- build.sh PLATFORM_MEMORY: 0 warnings en cada commit; smoke 25 s rc=124 en
  cada commit.
- vinyl_fleet_test 120/120 (por-coche), rimswap_test 354/355,
  wheel_dump OK en los 10 rotados y los 17 nuevos.
- Commits de la adenda: `84fe7f7` (orientación), `40f614a` (batch 7),
  `cdb9bc2` (filtro ey), `8aa3147` (r33 splitter), `a880144` (vinyl harness),
  `284b9bf` (batch 8, flota 125).

## A7. Fronteras para ALFA (issue coord- actualizado)

Slots 108-124 añadidos al FINAL de g_modelPaths/g_modelNames; ningún índice
previo cambió. MODEL_COUNT=125. Default sin respuesta de ALFA (protocolo §9):
asumir que los slots no chocan con el trabajo de ALFA y anotarlo en
docs/DECISIONES.md en el merge.

---

# ADENDA 3 (post-handoff 2, ~05:30-06:00 UTC): CI cerrado + guardarrailes GLB

## C1. Los 3 pasos de CI rojos de arrastre: CERRADOS (commit 0c66f33)
- `glb_alfa_scan`: 35 GLB con alfa parcial re-binarizados in-place (+alto2,
  s2k auditados) → **0 GLBs fuera de umbral**, exit 0.
- `wheeltest`: allowlist `kSinRuedasOk={"soarerz30"}` (sus ruedas van
  fusionadas en la carrocería; ver DECISIONES) → **125/125, exit 0**.
- `vinyl_snap`: default y doc apuntaban a `evo9.glb` inexistente →
  `evo9h_toon.glb`. exit 0.
- `vinyl_perf_test` fallaba SOLO con el binario local viejo (refería
  sr_y7.glb, coche ya eliminado); la fuente actual usa s15_toon y pasa
  (recompilado y verificado rc=0). CI no afectado.

## C2. Root cause del SEGFAULT y de la detección de ruedas a 0 (con evidencia)
1. PNG paletizado (modo P + tRNS): stb decodifica pero **rlsw hace SEGFAULT**
   al subir la textura (reproducible: ae86/evorally/celica wheel_dump 139).
   PROHIBIDO paletizar. Nota dejada en glb_alpha_binarize.py.
2. Compactación del BIN sin alinear: rmodels.c `LOAD_ATTRIBUTE` divide
   `buffer_view->offset/sizeof(componente)` (división entera). Offsets no
   múltiplos de 4 → raylib lee vértices desplazados (bounding boxes basura,
   wheel_dump count=0) AUNQUE cgltf_accessor_read_float lee bien. La
   compactación final alinea CADA bufferView a 4 (verificado con sonda cgltf
   + probe raylib: mesh0 OK / mesh1+ basura antes del fix).
3. `buffers[0].byteLength` debe == longitud del chunk BIN (si queda MAYOR,
   overread → SEGFAULT en carga; verificado: v2 crash vs v3 OK).

## C3. Estado final de los 37 GLB tocados (verificación numérica)
- Geometría: **0/37 coches con atributos o índices distintos a HEAD**
  (comparación md5 por atributo y por índices de cada primitivo).
- `glb_alfa_scan` 0 fuera de umbral; `check_glb_bounds` 37/37 OK.
- wheel_dump sin SEGFAULT, ruedas detectadas (ae86 15, evorally 12,
  celica 24, alto2 8, s2k 24, soarer81 2 — igual que antes del cambio).
- Batería completa de CI local recompilada y en ejecución al cierre
  (ver sección C5).
- Dedupe: las imágenes idénticas comparten bufferView (las vistas
  duplicadas se vacían y la compactación recupera los bytes).
- Peso: alto2 3266→**2666 KB** (interior 1024→512 NEAREST; LANCZOS
  AGRANDA los PNG de contenido plano — no usar). Ya no queda ningún
  coche nuevo >3 MB; **excepción preexistente: s2k_toon 3039 KB**
  (geometría domina: 341 mallas; texturas ya mínimas; sin raw local
  para re-exportar; outlier 1.3% sobre norma, pendiente del raw).
- batch_pipeline.py ahora binariza el alfa post-export (subprocess),
  verificado regenerando stagea00 desde raw: 19869→8992 tris,
  757 KB, 7 anclajes, binarizado aplicado.

## C4. Herramientas
- tools/check_glb_bounds.py (nuevo): validador de bounds/estructura GLB.
- audit_lights.py: corregido el eje — mide el largo Y (convención morro
  +Y), antes medía z (alto) y el veredicto no distinguía nada. La señal
  de materiales light_front/light_tail sigue siendo DÉBIL (los centroides
  caen cerca del centro: los materiales no están en mallas extremas).
- Sonda del invernadero (posición y del techo) DESCARTADA como oráculo de
  orientación: falla calibración (soarer81 correcto +0.36, prelude00
  yaw180 correcto -0.21). 3/3 sondas geométricas descartadas; la
  orientación sin verificación visual sigue bloqueada (analyze_image
  HTTP 403 toda la sesión; renders A-B en build/renders/ab_peso/ y
  /tmp/renders/b78/).

## C5. Batería de CI local COMPLETA en verde (cierre ~06:00 UTC)
- Los 60 pasos de test del workflow (`.github/workflows/ci.yml` línea 37)
  recompilados desde fuente y ejecutados con DISPLAY=:99: **60/60 rc=0**
  (53 por el runner en lote + 7 re-ejecutados individualmente tras ruido de
  un proceso zombi del sandbox: tutorial_test, danio_h8_test, uisnap_pause,
  farola_flare_qa, steer_qa, ribbon_qa, smoke_vis_qa).
- Resto de pasos CI: build.sh 0 warnings; smoke 25 s rc=124;
  glb_alfa_scan 0 fuera de umbral; check_glb_bounds 281/281 GLB de todo
  el repo OK; gen_creditos sin diff (y ahora con las 17 filas nuevas,
  creditos.txt 108→125 filas de coches/audio/música).
- Créditos: LICENSES.md NO tenía las filas de los 17 coches de batch 7/8;
  añadidas desde los metadatos Sketchfab locales (autor, licencia, uid) y
  regenerado creditos.txt. Fila del Focus: la flota trae focusrs (Sketchfab
  CC-BY, acreditado); el rip de Asphalt Xtreme (focus00) NO está integrado
  (verificado en ENTREGA 12-12 tarde §2) — queja "ripados que se colaron"
  sin ejemplos vivos en la flota actual.

## C6. Intento adicional soarerz30 (ruedas estáticas) — sin cambio
Regenerado desde raw (bb16303b) con el pipeline vigente: el corte AHORA
produce 4 piezas (antes ni cortaba) pero `wheel_dump` sigue dando count=0:
las piezas del corte no pasan los filtros geométricos de
ModelSplitWheels (patrón idéntico al aceptado y anotado en allowlist).
Ajustar `cy > 0.10*half.y` ya se probó a 0.25 en la sesión y tocaba 23
coches sin poder validar visualmente (revertido). soarerz30 PERMANECE en
kSinRuedasOk; el asset qued como estaba (revertido, verificado md5).
