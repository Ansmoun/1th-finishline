# ENTREGA ALFA — sesión 2026-12-07b (continuación, rama vibe/alfa-1207b)

Agente: ALFA. Sesión: 7h30m efectivas. PR: #20 (draft).

## 0. Reanudación de la sesión

La sesión se reanudó tras una interrupción con el trabajo A6 a medio aplicar
(portrait.c/portrait.h modificados sin commit, options.c y main.c pendientes de
los 7 bloques). Verificación de arranque: build sin warnings, smoke 25 s
exit 124, tests lógicos TODO OK antes de continuar.

## 1. A6 (#14): presupuesto de personajes VRM en carrera — COMPLETADO

- `PortraitsSetBudget(int n)` con eviction LRU (`PortraitFreeEntry`) en
  `src/portrait.c` (cache de retratos animados en carrera).
- `PortraitsMetrics()` / `PortraitsMetricsLine()`: tris, meshes y texturas
  vivas del cache; línea visible en devMode junto a `JaponPerfLine()`
  (src/main.c, junto a la línea de bug-report).
- OPCIONES: nueva línea **"Personajes en carrera: < 0 (OFF) / 1 / 2 / 3 >"**
  (persistente en save, clave `vrm_sim`, default 2; 23 filas caben en el
  panel de 400 px).
- Métricas por personaje (vrm_metrics): 18 draw calls, 30.7k tris, 41 MB de
  texturas — con presupuesto 3 el techo razonable queda documentado.
- **Benchmark agregado (vrm_bench NUEVO, tools/chars/vrm_bench.c)**: ms/frame
  con 0..3 personajes simultáneos en render software (320x240, 120 frames):
  n=0: 0.77 ms · n=1: 9.45 ms · n=2: 24.4 ms · n=3: 36.0 ms
  (+~15 ms por personaje, dominado por el envío de malla en software; en GL
  real el coste por personaje es muy inferior). Con presupuesto 2-3 el juego
  sigue por encima de 27 fps incluso en el peor caso software.

## 2. A9 (garage): preview 3D de rines + fix de índices — COMPLETADO

- Preview 3D del rin procedural girando junto al coche cuando el cursor está
  sobre un rin en la pestaña RINES (ModelRimMake, cache por estilo, tinte del
  coche). Verificado por píxeles: el área del preview cambia entre estilos
  (bbox 963-1166 × 338-399) y no aparece con "Rin desde" (fila 12).
- **Fix de índices de la pestaña RINES** (bug de mi A4): el set de llantas 8
  (camión) no se listaba ni tenía precio; `GarageWsetPrecio(8)` leía
  `kRimPrecio[-1]` (fuera de rango) y la fila "Rin desde otro coche" colisionaba
  con el rin procedural 2 (ambos en s_item 11). Ahora: sets 0..8, rines 9..11,
  "Rin desde" = 12. garage_test ampliado (precio del set 8 y del rin 3),
  0 fallos.
- Gancho headless unificado `GarageApplyDebugEnv()` (1TH_GARAGE_TAB +
  1TH_GARAGE_ITEM), expuesto en garage.h y usado por uisnap_garage.
- Capturas: docs/verificacion/alfa1207b/gar_rim9_1280x720.png,
  gar_rim11_1280x720.png, gar_from12_1280x720.png.

## 3. Fix de CI preexistente (main estaba en rojo) — COMPLETADO

- `tuning_restore_test` apuntaba a `assets/cars/ae86.glb`, fuera del catálogo
  desde el cambio de flota a Stunt Rally (87d90b7): el save funcionaba (sonda
  save→persist→reload OK) pero el coche preferido real es `evo9.glb`. Test
  actualizado: RESTORE OK + HOSTIL OK. Este era el ÚNICO fallo del paso
  "Tests" de CI en main.
- `wheeltest` asumía ciclo de llantas 0-8-0; A4 alargó el ciclo con los rines
  procedurales (0..TuningWheelSetCount()). El harness ahora envuelve hasta
  volver a 0: 16/16 coches OK.
- Nota: `TuningWheelSetCount()` no tiene prototipo en include/ (model.h es de
  BRAVO, no tocado); declarado extern en el harness.

## 4. Verificación

- build.sh: 0 warnings (PLATFORM_MEMORY).
- smoke 25 s: exit 124 (limpio) tras cada cambio de juego (A6, garage,
  presupuesto y preview).
- **CI VERDE en el PR #20** (build-test pass, 6m18s): todos los pasos
  (25 tests de lógica + tuning_restore + car_audit + wheeltest + vinyl_snap
  + gen_creditos sin diff + smoke), incluido el portrait_test nuevo.
- Tests lógicos locales: options/garage/portrait/tuning_restore/save/
  economy/ui/dialog/capitulos/rim/vinyl/paint/drift — TODO OK.
- portrait_test NUEVO (17 checks): presupuesto LRU, desalojo con cache llena,
  budget 0 bloquea, -1 sin límite, métricas coherentes, UnloadAll.
- Barridos uisnap: OPCIONES a 640x360 / 1280x720 / 1920x1080 (23 filas dentro
  del panel); GARAGE RINES con preview en 3 estados de cursor; multires de
  EXTRAS/OPCIONES/PAUSA con 0 px cortados en bordes.
- **Fix silencioso tipo vinilos**: `docs/verificacion/` estaba en .gitignore
  y NINGUNA captura de esta sesión (ni las de A5/A8) se había subido. Regla
  anclada `docs/verificacion/*` + `!docs/verificacion/alfa1207b` y alta de
  las 30 capturas (commit 7c44e67).
- Issue #18 cerrado con evidencia (TrackGhostDelta entregado en PR #19).

## 5. DECISIONES SIN VEREDICTO

1. **Precio del set de llantas 8 (camión): 900 cr** — entre el 800 del set 7
   y los 950 del rin procedural 1, mantiene la curva creciente de garage_test.
2. **Presupuesto VRM default = 2** en "Personajes en carrera" (coherente con
   la medición de la entrega anterior: 2 retratos animados simultáneos es
   asumible en el presupuesto Celeron).
3. **Candidatos A2 de música NO integrados** en el juego: siguen pendientes de
   veredicto del admin (los 6 géneros + métricas en
   docs/PROPUESTA-A4-CATALOGO-MUSICAL.md); el selector solo ofrece Bach +
   original.
4. **"Rin desde otro coche" sigue como placeholder** (A5 #26): montaje de
   motor pendiente en model.c (BRAVO).
5. **El presupuesto VRM solo actúa en carrera**: main.c aplica
   `PortraitsSetBudget(OptionsGetVrmSim())` al entrar en GAMEPLAY y `-1`
   (sin límite) al salir, para que los diálogos/escenas conserven sus
   retratos aunque el jugador ponga "Personajes en carrera: 0".

## 6. Trabajo previo de la sesión (contexto)

A1 (Bach + selector persistente), A2 (catálogo por géneros, propuesta), A4
(rines procedurales), A5 (SFX de juego + volumen ambiente), A7 (solape
resultados↔drift), A8 (tutoriales como escenas de diálogo) — ver commits
359dac5..5c681f0.

## 7. Pendientes para la siguiente sesión

1. Veredicto del admin sobre candidatos A2 de música y los 15 personajes
   indeterminados (paquete listo en docs/personajes/PAQUETE-VEREDICTO-15.md).
2. Re-verificar en máquina del admin: minimapa #17, presupuesto VRM in-game.
3. A9+ restante: pulido de menús (barridos uisnap de select/menu a
   resoluciones pequeñas), ambientación sonora de menú (bloqueada por
   veredicto A2).
