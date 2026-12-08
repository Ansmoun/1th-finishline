# ENTREGA ALFA — 2026-12-10 (sesion ACTIVA, orden del admin: reparar sistema de coches)

## Contexto
El admin reporto el primer bug jugando: crash del selector de coches
(segfault + `free(): double free detected in tcache 2`) al pasar de auto a
auto en el menu de seleccion/garaje, mas una lista de bugs. Orden explicita:
"Esta sesion se volvera una sesion activa, inicia primero reparando el
sistema de coches."

## HEAD final
`c6a80c8` en `main` (CI de GitHub: SUCCESS en todos los commits de esta
sesion; el run en curso al cierre es de BRAVO/F3).

## Hito A — Crash del selector de coches (RESUELTO)
Causas raiz reproducidas con `tools/cycle_stress.c` bajo AddressSanitizer
(SEGV en UnloadModel, double-free en UnloadMesh/UnloadMaterial, NULL deref
en draw tras unload; 3 repros con fallos distintos):

1. `FreeBakedWheels` (src/tuning.c) liberaba sub-modelos de rueda
   ORIGINALES que comparten malla y array de materiales con el modelo del
   padre (`ModelSplitWheels`): UnloadMesh sobre datos del padre + MemFree
   del array de materiales del padre = double free exacto del admin.
2. Fallos parciales de `ApplyWheelSet`/`ApplyRimSet` dejaban `wheelSet!=0`
   con wheelM mezclado (horneadas + originales).
3. `ModelUnloadAll` no reseteaba `loaded/attempted/model/wheelOrig`: slots
   con punteros colgantes tras unload.

Fixes (commit `1cad995`):
- `WheelOwnsData()` en tuning.c: FreeBakedWheels solo libera lo horneado.
- Restauracion `wheelM <- wheelOrig` en los 3 fallos parciales
  (TuningRestore / TuningApplyWheelSet / TuningRebakeWheels).
- `ModelFreeSlot()` en model.c: liberacion + reset completo por slot;
  `ModelUnloadAll` lo usa; `LoadSlotModel` idempotente.
- Harness QA permanente `tools/cycle_stress.c` (2 rondas de ciclo x32 pasos
  con draw + unload + reentrada).

Evidencia: ASan limpio (exit 0, "TODO OK sin crash"); build.sh 0 warnings;
smoke 30 s exit 124; 30/30 tests del CI + tuning_restore_test + car_audit +
wheeltest + spoiler_anclaje + vinyl_snap + guard gen_creditos, todos verdes.

## Hito B — Interior fantasma del evo9 (RESUELTO)
Los "2 cubos en los asientos y una barra negra atravesada" eran el interior
parametrico (`InteriorDrawMissing`) dibujado SOBRE el coche real: la
promocion big->BODY de `ClassifyRegions` (src/model.c) ascedia a BODY el
mesh mayor aunque fuese el interior genuino (ES_interior, 12.6k tris) y
dejaba `interior=0` => `InteriorFalta()` true.

Fix: la promocion solo se aplica si el modelo quedaria sin ningun BODY.
Evidencia: log de regiones paso de `body=2 interior=0` a
`Regiones evo9.glb: body=1 interior=1 glass=1 wheels=8 (11 meshes)`;
InteriorFalta ya no dispara. Mismo commit `1cad995`.

## Hito C — Tutorial que reaparece (mitigado con causa raiz del save)
El flag `tutorial_done` y su persistencia estan BIEN (verificado con el
binario real: flag sobrevive a un run de 35 s con autosave; tutorial_test
verde). Causa real encontrada: `SavePersist()` hacia `remove(dst)` ANTES de
`rename(tmp,dst)`: un crash entre ambas llamadas (el admin sufria crashes
constantes) borraba el save entero => progreso y tutorial_done perdidos.

Fix (commit `c46eef3`): `rename()` reemplaza al destino atomicamente en
POSIX; se elimino el `remove()`. Ademas, hint visible "T: saltar tutorial"
en el HUD (antes el skip existia pero no se mostraba: si se abandona a
mitad, el tutorial reinicia desde el paso 0 por diseno).
save_test + save_q2_test + tutorial_test verdes.

## Hito D — Musica vieja en carrera (RESUELTO)
El default de `mus_race` era 0 = ORIGINAL (la pieza rechazada por el admin),
y la ROTACION de carrera empezaba en la pieza 0 (tambien la vieja).
Fix (commit `cb08501`): default de carrera = ROTACION del catalogo OGA
(piezas 1..9); la rotacion de carrera cicla SOLO 1..9, la pieza 0 ya no
suena nunca en carrera (menu conserva ORIGINAL). options_test,
music_audit y music_loop_test verdes (expectativa del default actualizada).
Nota: si el admin cambio la musica manualmente alguna vez, su save tiene
`mus_race` explicito y debe re-elegir ROTACION en OPCIONES.

## Hito E — Sentido de giro de las llantas (VERIFICADO: signo correcto)
Cadena completa trazada: `car.c:305 wheelSpin -= (vx/R)*dt` ->
`ModelDrawWheels` -> `MatrixRotateX(spin)`. Verificacion empirica con nuevo
harness `tools/wheelspin_snap.c` (render evo9, spin +0.5/+1.0 vs referencia):
spin POSITIVO mueve la parte alta de la rueda hacia la COLA => con el signo
actual (`-= vx*dt`) el top va hacia el MORRO al acelerar = rodadura
correcta. NO se cambio el signo (cambiarlo a ciegas lo dejaria mal). Si el
admin sigue viendolas al reves tras actualizar, revisar modelo concreto
(posible percepcion en drift/reversa). Documentado en la nota a BRAVO.

## Hito F — Velocimetro (feedback positivo aplicado)
Mas aire entre la marcha y los km/h en los clusters LFA y circular
(commit `c6a80c8`): marcha 0.34R->0.48R a la izquierda, velocidad/km-h
0.16R->0.30R a la derecha (LFA); equivalente en el circular. ui_test verde.

## Hito G — Fisicas de derrape (ANALIZADO, no tocado: territorio BRAVO)
`car.c` es de BRAVO y esta activo en F3; dejo
`ia-read/NOTA-ALFA-PARA-BRAVO-FISICAS.md` con el analisis: driftHold sostiene
`FyR` reducido + `rearSlipCap` relajado + torque de alineacion anulado
mientras haya gas => pozo irrecuperable; 4 sugerencias concretas (contra-
volante que reduce driftHold, inercia en el hold, alineacion parcial a beta
alto, o ajuste minimo de CAR_DRIFT_HOLD_GRIP/CAR_DRIFT_TH_MIN).

## Validacion final de la sesion
- build.sh: exit 0, 0 warnings (raylib PLATFORM_MEMORY en /tmp/raylib).
- Tests del CI: 30/30 + tuning_restore_test + car_audit + wheeltest +
  spoiler_anclaje + vinyl_snap = todos exit 0.
- Smoke: 30 s con 1TH_AUTOPLAY, exit 124 (sin crash).
- ASan cycle_stress: limpio.
- Guard gen_creditos: sin diff.
- CI de GitHub en main: SUCCESS en cb08501 y c6a80c8.

## Commits de la sesion (push directo a main, en espanol)
- `1cad995` Selector de coches: fix double-free/use-after-free + ModelFreeSlot + interior fantasma evo9 + harness cycle_stress.
- `c46eef3` Save persistente atomico + hint "T: saltar tutorial".
- `cb08501` Musica de carrera: default ROTACION OGA, rotacion cicla 1..9.
- `c6a80c8` HUD: separacion marcha/km-h + nota fisicas para BRAVO + harness wheelspin_snap.

## Pendiente / coordinacion
- Fisicas de derrape: espera decision de BRAVO (nota en ia-read/).
- Trazas [TRK] en /tmp/raylib: clone temporal del sandbox, no afecta al repo.
- Conversion de assets OGA a GLB para trafico #23: propuesta vigente en
  docs/PROPUESTA-ASSETS-OGA.md (pendiente de admin/sesion futura).
