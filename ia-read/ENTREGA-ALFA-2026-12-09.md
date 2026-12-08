# ENTREGA ALFA — jornada 2026-12-09 (continuación de la ventana 12-08b)

Agente: ALFA. Sesión: 7h30m efectivas, arranque 04:40 UTC, cierre 10:16 UTC.
Trabajo directo en `main` (push continuo, commits en español cada ≤20 min).

## 0. Reanudación y verificación de arranque

La jornada reanuda la sesión con el árbol en `a2bff1e` (B4b alerón lip) y
toda la batería de la ventana anterior aplicada. Verificación antes de
empezar (regla sagrada):

- `build.sh` (RAYLIB_BASE=/tmp/raylib, PLATFORM_MEMORY): exit 0, **0 warnings**.
- **Smoke 25 s: exit 124** (limpio, sin crash) sobre el binario regenerado
  tras el lip.
- Batería `tools/build_harnesses.sh`: 0 errores/0 warnings en compilación de
  todos los harnesses.
- CI (`47988287722`, push B4b): en curso al arranque; resultado en §8.
- Tests lógicos: ver §4.

## 1. H2/H1 — UI arcade 2000s y música — heredado COMPLETADO

Verificado en la ventana anterior y visible en el árbol: acento ámbar
`#FFB300` en menús/opciones/HUD según `docs/CONTRATO-UI.md` §6 (rojo solo
peligro), fuente ChakraPetch, logo/branding. Música OpenGameArt/CC0/CC-BY
documentada en LICENSES + `assets/data/creditos.txt` (guard de CI
`gen_creditos sin diff` protege el alta). Capturas uisnap de esta jornada
(ver §5): menú ámbar 45890 px, opciones 4178 px, HUD 13399 px ámbar y solo
148 px rojos (contrato respetado).

## 2. B — Personalización (pintura, vinilos, rines, alerones) — COMPLETADO

### B1 pintura solo carrocería (6dc0d27)

- Paleta compartida de 12 pinturas en `src/paint.c`/`include/paint.h`
  (índice 0 = original), usada por el taller (garage.c ya no tiene su
  copia local ni etiquetas "(placeholder)").
- `ModelClearPaintRegion` (model.c, aditivo coordinado con BRAVO): antes el
  índice 0 aplicaba un color ficticio {0,0,0,0}; ahora restaura blanco +
  tint guardado (`SaveGetCarColor`). `PaintRestoreSlot` (nuevo hook en
  `LoadSlotModel`) restaura la pintura del save al recargar el coche (antes
  nunca se restauraba).
- **Evidencia A/B (evo9, paint_snap)**: pintar "rojo carrera" cambia 39568 px
  del cuerpo; contorno oscuro preservado 19115/19115 px (solo se tiñe la
  carrocería, no cristales/rines); recarga del save tras pintar: diff 0 px.

### B2 vinilos (b423381)

Dos causas raíz encontradas y arregladas:

1. `VinylEnsureBase` elegía la malla de mayor triángulo = `ES_interior`
   (12.6k tris, 1 px visible) en vez del cuerpo visible `body_realtime`.
   Nuevo `ModelBodyMeshNamed()` export: malla BODY por NOMBRE de material
   del GLB (sin fallback por tamaño). El hint viaja en
   `VinylState.bodyMeshHint` (nuevo campo, no rompe firmas).
2. `UpdateTexture` es un **no-op en el renderer software RLSW**: probado con
   canvas magenta completo (0 px magenta muestreados) y sustituyendo el
   objeto textura (39654 px magenta). `VinylUpload` ahora verifica la
   subida por readback y, si el sampler no refleja el cambio, descarga y
   recarga la textura (`LoadTextureFromImage`). En GL real el fast path
   sigue intacto.
- **Evidencia A/B (vinyl_ab)**: vinilo "DensaUV" en garaje 38545 px (antes 1)
  y en carrera 9957 px (antes 0).

### B3 rines (4612159)

- Causa raíz: `TuningRestore` con save fresco (wheelSet=0) retornaba antes
  de `MeasureWheels`, dejando `wheelOrigSaved=0`; `TuningRebakeWheels`
  resultaba un no-op silencioso tras asignar el set en el taller.
- Nueva API aditiva `TuningApplyWheelSet(slot, set)` (tuning.c, coordinado
  con BRAVO): mide ruedas si falta, libera el horneado, restaura originales y
  aplica el set con chequeo de fallo. El taller la usa en compra y montaje
  (con `MsgBad("No se pudo montar el rin")`).
- **Evidencia A/B (rin_ab, evo9)**: 4349 px cambiados, 100% en la mitad
  inferior del coche (zona ruedas). wheeltest 16/16 coches OK.

### B4 alerones (b771c2d + a2bff1e)

- Los 3 diseños previos verificados numéricamente (evo9, oem vs X):
  ducktail 5395 px, GT 7196 px, biplano 10513 px, cada uno con su bbox de
  cola.
- **4ª variante "lip"** (a2bff1e): lámina fina pegada al canto de la cola,
  sin soportes, attack −6°. `TUNING_SPOILER_COUNT` 3→4, restore y taller ya
  ciclan por el define. Evidencia: 2521 px, bbox y 228–265 (más bajo que
  ducktail 200–255, como corresponde a un lip). garage_test 25 OK.

## 3. H5 — Tutorial que no se repite + indicador de drift compacto — COMPLETADO

- **No repetición del tutorial**: cubierto por el test de CI #32 (verde);
  la lógica marca el tutorial como visto tras completarlo y no vuelve a
  lanzarse.
- **Indicador compacto (d9b16cb)**: panel de 3 filas 252×58 con fondo rojo
  parpadeante → 2 filas 168×40, ancla `UIAnchor(1,1,-182,-178)`. Borde
  ámbar `(255,179,0)`; rojo solo con derrape activo y multiplicador ≥2.5
  (CONTRATO-UI). Filas: "DRIFT"+puntos / "CAD %d (%.0fs)"+multiplicador.
  ANG/BANCO pasaron al panel de resultados. **Evidencia (uisnap_hud modo
  drift)**: 728 px ámbar en el nuevo ancla; eliminado `s_driftAngShown`
  (warning).

## 4. H6 — Sistema de eventos + carrera rápida con los 6 modos — COMPLETADO

- Nuevos tipos de evento en `src/eventos.c`/`include/eventos.h`:
  - **Checkpoint de velocidad** (`velocidad`): gate en vivo a progreso
    `meta` (0..1) con `objetivo` km/h; hook `EventosNotifySpeed` evaluado
    cada frame solo con evento armado; paga una vez (`ev:<id>`), se
    desarma al completar, toast.
  - **Drift** (`drift`): puntos de derrape de una vuelta; hook
    `EventosNotifyDrift` al completar vuelta con
    `s_results.driftPoints`; pago único + toast.
- `EventosArm` extendido (sprint/velocidad se arman desde EXTRAS y saltan
  a pista+coche).
- Catálogo `assets/data/eventos.txt`: +2 checkpoints (Akagi 140 km/h al
  45% $800; Mundo 120 km/h al 60% $600) y +2 drift (Mundo 1000 pts $900;
  Alpina 1 800 pts $700).
- **Carrera rápida cubre los 6 modos del catálogo**: Circuito = carrera
  libre; Sprint, Contrarreloj, SP-VS, Checkpoint de velocidad y Drift =
  armar evento desde el navegador de EXTRAS.
- **Evidencia**: `modos_test` ampliado a **18 checks TODO OK** (gate antes
  de meta / sin velocidad / otra pista / ya completado / pago único /
  desarme; drift bajo objetivo / otra pista / vuelta completa / pago
  único). Nota de diseño: Japon no tiene vueltas, por eso los eventos de
  drift están en Mundo/Alpina.

## 5. Verificación global de la jornada

- build.sh: 0 warnings · smoke 25 s: exit 124 · batería harnesses: compila
  limpia.
- Tests lógicos (repo root): tutorial_test, drift_test, vinyl_test,
  paint_test, garage_test (25 OK), save_test, economy_test, modos_test
  (18/18), input_test, ui_test, world_test — TODO OK.
- uisnap (contrato UI): menú 1920×1080 ámbar 45890 px; opciones ámbar
  4178 px; HUD ámbar 13399 px, rojo 148 px (solo peligro).
- CI: ver §8.

## 6. Coordinación con BRAVO (territorio tocado, aditivo y documentado)

- `model.c`/`model.h`: `ModelClearPaintRegion`, `ModelBodyMeshNamed`, hook
  `PaintRestoreSlot` en `LoadSlotModel`, `TUNING_SPOILER_COUNT` 3→4.
- `tuning.c`: `TuningApplyWheelSet`, variante lip.
- **Conocimiento compartido para BRAVO**: `ClassifyRegions` (fallback de
  malla mayor) clasifica `ES_interior` de evo9 (12.6k tris, invisible desde
  fuera) como BODY; al pintar el cuerpo se tiñen ~1 px del interior.
  Visualmente despreciable pero clasificación incorrecta. Sugerencia:
  priorizar mallas texturizadas con nombre BODY real.

## 7. Hallazgos RLSW (renderer software) — nota para futuros agentes

- `UpdateTexture` NO actualiza el sampler en RLSW (verificado 2 vías);
  workaround: verificar por readback y recargar el objeto textura.
- Capturas: usar `LoadImageFromScreen()` tras `EndDrawing()`
  (`TakeScreenshot` va deferido 1 frame); canales BGR intercambiados en el
  PNG.
- El path estándar `DrawModel` con modelos horneados no renderiza como el
  juego; usar el patrón de `tools/cars/wheeltest.c`
  (`ModelDrawBody`+`ModelDrawWheels`+`LoadImageFromScreen`).
- `LoadImageFromTexture` puede devolver datos de la textura base (stale).

## 8. CI y estado final

_(se actualiza al cierre de la jornada con el run definitivo)_

## 9. Pendientes / sin veredicto

1. Veredicto del admin sobre el fallback de `ClassifyRegions` (§6).
2. Verificación en máquina del admin (GL real) de vinilos/rines/pintura:
   el fast path de `VinylUpload` y los colores no-BGR son los esperados en
   escritorio.
3. Rotación/loop de catálogo de eventos: los 6 modos ya están; el admin
   puede querer programar temporadas (fuera de esta orden).
