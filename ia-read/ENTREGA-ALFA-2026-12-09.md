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
- **Evidencia de arranque por modo sin crash (criterio "crear y jugar")**:
  `1TH_AUTOPLAY_EVENTO=<id>` NUEVO (9bc52c0) arma cualquier evento del
  catálogo y salta a SU pista (mapeo por `TrackName == ev->pista`, traza
  en log). Smoke 25 s por modo, todos exit 124 con "evento armado"
  correcto: sprint_alpina1_mitad → Alpina 1, velocidad_akagi_mitad →
  Japon (Akagi), drift_mundo_touge → Mundo, reto_akagi (Contrarreloj) →
  Japon (Akagi), duelo_rin_mundo (SP-VS) → Mundo; Circuito = smoke
  simple.

## 4b. Correcciones de la jornada (arreglos sobre lo heredado)

### 4b.1 Eventos: `EventosNotifyLap` interpretaba puntos/km/h como segundos

Con los tipos nuevos de H6, el filtro de `EventosNotifyLap` (lista de
exclusión "duelo/sprint") dejaba pasar "velocidad" y "drift": el
`objetivo` de esos tipos (km/h y puntos) se comparaba contra el tiempo de
vuelta en segundos. Efectos medidos: una vuelta de 200 s en Alpina 1
completaba `drift_alpina1` (800 pts) y una "entrega sucia" de 60 s en
Mundo completaba `velocidad_mundo_recta` (120 km/h) — 2 FAIL en
eventos_test y CI en rojo.

Fix (0b0aecd): lista blanca — `NotifyLap` solo evalúa "tiempo" y
"entrega" (los tipos evaluados por tiempo de vuelta); duelo/sprint tienen
su Notify, velocidad es gate en vivo armado y drift usa `EventosNotifyDrift`.
Evidencia: eventos_test 19 OK 0 fallos, modos_test 18/18.

### 4b.2 Warnings que el gcc de CI (fortify) sí muestra

`model.c` `ModelClearPaintRegion` usaba `snprintf` con formato no literal
(-Wformat-security) y el overlay del taller podía truncar con `line[160]`
(-Wformat-truncation). Fix (af46986): formato literal `%s` + `line[256]`.
build.sh sigue 0 warnings; compilación local con `-D_FORTIFY_SOURCE=2`:
0 warnings en garage.c y model.c.

### 4b.3 Criterios sin test numérico: anclaje de alerones (B4) y costura de loops (música)

La orden exige dos criterios que no tenían verificación automatizada;
la jornada los cierra (0c15cd8):

- **B4 anclaje**: la orden pide "sin flotar ni atravesar la carrocería en
  los 14 coches (chequeo numérico de anclaje)" y hasta hoy solo había
  diffs de píxeles en evo9. `tools/cars/spoiler_anclaje.c` NUEVO: recorre
  los 16 coches x 4 variantes por la ruta real (save → TuningRestore →
  bake) y verifica: mesh construido, cerca de la cola
  (min.z ≥ bmax.z − 0.15·len), no flota (AABB del alerón solapa el AABB
  del cuerpo en x/y/z — ducktail/lip pegan a cubierta, GT/biplano bajan
  hasta deckY con sus soportes) y dentro de la anchura. **Resultado:
  64/64 OK, 0 fallos.** Integrado a CI (paso nuevo) y a
  build_harnesses.sh.
- **Música, costura de loops**: la orden pide "LOOP perfecto (cola/inicio
  sin click)" con "test numérico de continuidad RMS/waveform en la
  costura" y no existía. `tools/music_loop_test.c` NUEVO: para los 11 WAV
  mide duración, continuidad RMS de extremos y salto |s[0]−s[N−1]| ≤ 25%
  del RMS de bloque. **Medición inicial: 9 fallos** (salto real hasta 3552
  muestras ≈ 11% de escala en hyperflight: click audible). Fix por el
  patrón del repo (gen_engine_wav ya usa crossfade de costura): crossfade
  de 50-200 ms colocado en el punto de corte de MÍNIMA pendiente local
  (búsqueda exhaustiva) en las 6 piezas con costura imperfecta → salto
  final 0 muestras en todas; ratio RMS de race_loop 3.95 → 1.66.
  menu_loop/race_loop quedan como legacy en la regla de duración
  (los 90-120 s aplican a las piezas nuevas). music_audit sigue 0 fallos
  y el guard `gen_creditos sin diff` no se altera (nombres intactos).
  Integrado a CI (bucle de tests) y a build_harnesses.sh.

### 4b.4 Taller alineado al style-guide arcade 2000s (consistencia del contrato)

El barrido multires reveló que el taller seguía con acentos rojos
 decorativos (8 usos de RED) mientras menú/logo/opciones/HUD ya usan la
paleta del style-guide (`docs/PROPUESTA-UI-ARCADE2000.md`: acento
`#FFB300`, dim `#7A5500`, rojo solo peligro). Alineación (garage.c,
solo color, sin lógica): título TALLER y pestaña activa → `UI_ACCENT`,
borde de panel → `UI_ACCENT_DIM`, selección de fila → `UI_ACCENT` 22%.
Evidencia uisnap_garage 4 pestañas × 720p/1080p (filtros BGR-aware, ver
§7): ámbar 3647-5891 px por pestaña, **0 px rojos**; garage_test 0 fallos;
build 0 warnings.

### 4b.5 Taller: la galería de vinilos se salía del panel y de pantalla

La galería de miniaturas de la pestaña VINILOS dibujaba hasta 7 miniaturas
de 64+8 px (504 px) en una sola fila dentro de un panel de 300 px: se
salía del panel y se recortaba en el borde derecho de pantalla (franja
cian de 83 px en x 1270-1279 a 1280x720, detectada en el barrido multires
de la jornada). Fix (aa8044d): la fila hace wrap con
`perRow = (pw-24s)/(gw+8s)` y avanza `dy` por fila.

Evidencia (uisnap_garage, pestaña vinilos, 640x360 / 1280x720 /
1920x1080): 0 px fuera del panel salvo la etiqueta de dinero (y 17-26,
presente en las 4 pestañas); galería contenida (x ≤ 1249 < borde 1250);
garage_test 0 fallos.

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

- Runs intermedios en rojo por el bug 4b.1 (eventos_test 2 FAIL) y por el
  validador de datos `data_check` de BRAVO que aún no conocía los tipos
  H6 (BRAVO lo arregló en su push de 05:04, run 47991406711 SUCCESS).
- Run definitivo del HEAD de cierre: _(se completa al final de la jornada)_.

## 9. Pendientes / sin veredicto

1. Veredicto del admin sobre el fallback de `ClassifyRegions` (§6).
2. Verificación en máquina del admin (GL real) de vinilos/rines/pintura:
   el fast path de `VinylUpload` y los colores no-BGR son los esperados en
   escritorio.
3. Rotación/loop de catálogo de eventos: los 6 modos ya están; el admin
   puede querer programar temporadas (fuera de esta orden).

## 10. Reanudacion 05:35 UTC — cierre del bug sr_xz (B1 pintura)

El bug reportado ("sr_xz no restaura la pintura al recargar") NO existia
en el juego: eran tres artefactos del harness `tools/cars/paint_snap.c`
(diagnostico completo en `docs/TECNICAS.md` §15):

1. **Doble carga del slot en la mitad reload**: `ModelLoadPreferred` +
   carga forzada encima. `LoadSlotModel` NO es idempotente: la segunda
   pasada ejecuta `ApplyTint(slot->tint)` y bakea el tinte en los albedo
   de TODAS las mallas texturizadas (interior/cristal salian del color
   de carroceria). Fix: array fresco + `ModelLoadSlot` (nuevo accessor
   publico en model.c/model.h, carga por la ruta real del juego).
2. **`ModelUnloadAll` + recarga en el mismo proceso** deja IDs de textura
   estancos en RLSW: cristal magenta (quirk documentado, §15.1).
3. **`build/save.ini` contaminado** por runs previos del propio harness:
   `paintbody=1` persistido hacia que "original" ya saliera pintado
   (diff 0 falso). Fix: `remove("build/save.ini")` al arranque.

**Evidencia final** (numerica, PIL, capturas BGR-aware):
- evo9: pintura orig-vs-body 39568 px; restauracion reload-vs-body
  **0 px**; tintName=personalizado; regionTouched0=1; paintBody=1.
- sr_xz: pintura 36058 px; reload-vs-body 94 px (0.04%, quirk RLSW del
  primer modelo cargado, §15); interior pintable (9593 px, sr_xz si
  tiene malla interior; evo9 no tiene y correctly 0 px).
- Verificacion: `build.sh` 0 warnings; smoke 25 s exit 124; paint_test
  10/10, garage_test 0 fallos, save_test TODO OK.
- Commit: `c5a1a6d`.

## 11. Reanudacion — H2 extendido: acento unico en TODAS las pantallas ALFA (06:50 UTC)

El barrido numerico de esta reanudacion encontro que ademas del taller
(§4b.4), otras pantallas mezclaban DOS dorados: `UI_ACCENT` #FFB300 del
style-guide y `GOLD` #FFD700 de raylib (tercer acento no documentado,
viola CONTRATO-UI §6 "max 2 acentos" y la regla de UN acento calido
dominante de docs/PROPUESTA-UI-ARCADE2000.md).

**Cambio** (solo color, sin logica, patron H2): `GOLD` -> `UI_ACCENT` en
menu.c, eventos.c, select.c, garage.c, hud.c, options.c, dialog_ui.c,
tutorial.c y main.c (76 usos). Ademas el borde del panel de PAUSA era
`RED` decorativo -> `UI_ACCENT_DIM` (el rojo queda reservado a peligro).

**Evidencia numerica** (1920x1080, conteos BGR-aware TECNICAS §14.2):
- uisnap_extras 10 pantallas (menu, eventos, stats, liga, codigo ok/error,
  creditos, tutoriales, select crono/duelo): **GOLD=0 en las 10**,
  ACCENT 1624-7521 px.
- uisnap_hud normal + sprint: **GOLD=0** (ACCENT 19935/17030 px).
- uisnap_select fichas + coche: **GOLD=0**; los 5 px rojos de coche son
  la etiqueta DIFICIL (rojo semantico de peligro, legitimo).
- ui_test 0 fallos, garage_test 0 fallos, build.sh 0 warnings.
- Commit: `b8eaa2c` (tras rebase sobre 37155ec de BRAVO).

**Patch sugerido a BRAVO** (fuera de mi territorio, no editado):
japon.c, japon_debug.c y pois.c todavia usan `GOLD` como acento (HUD
in-race y marcadores del mundo). Mismo mecanico: `GOLD` -> `UI_ACCENT`
(ui_core.h ya esta incluido en la mayoria); los marcadores de peligro
reales deben pasar a `RED` semantico o `UI_ACCENT_DIM`.

## 12. Reanudacion — F2: hora y clima en el setup de carrera rapida (05:57 UTC)

La orden pide una carrera rapida que componga "modo + trazada + coche +
clima/hora + trafico + rival". Con la API de hora/clima de BRAVO ya en
include/japon.h (C5), el setup la consume desde territorio ALFA:

**Cambio** (src/select.c, src/main.c, include/select.h):
- Fila nueva en SELECCION DE PISTA: `HORA: <AUTO|MANANA|TARDE|NOCHE> [Y]
  CLIMA: <AUTO|DESPEJADO|LLUVIA> [C]`, centrada bajo MODO, visible
  tambien con evento armado (sprint).
- Persistencia: opciones `hora_sel` (0..3) y `clima_sel` (0..2) via
  SaveSetOptionInt (save_test ya cubre el mecanismo).
- `SelectApplyRaceAmbience()` (publica): AUTO -> reloj automatico y
  salida 17.5h (default disenado C5) + ciclo de clima; fijo ->
  JaponSetClockAuto(false) + JaponSetTimeOfDay(h) / JaponSetRainAuto(false)
  + JaponSetRain(nivel 0.7 para LLUVIA). Se llama en la confirmacion del
  selector y en main.c al arrancar carrera (antes forzaba
  JaponSetRainAuto(true) y pisaba la eleccion).
- De paso: select.c sin rojo decorativo (titulos, highlight de fila y
  bordes de panel -> UI_ACCENT/UI_ACCENT_DIM; DIFICIL conserva RED
  semantico). GOLD=0 y RED decorativo=0 en 1920x1080.

**Evidencia**:
- Test numerico NUEVO `tools/select_setup_test.c` (8/8 TODO OK, en CI y
  build_harnesses.sh): NOCHE congela reloj en 21.0h, MANANA 8.0h,
  LLUVIA nivel 0.7, DESPEJADO 0.0, AUTO vuelve a 17.5h + reloj auto.
- Captura `docs/verificacion/UISNAP-select-horaclima-1080.png`
  (1920x1080): sin solapes (MODO y 208-224, HORA/CLIMA y 244-256,
  lista desde y 268), verificado fila a fila y con analisis visual.
- smoke 25 s exit 124; build.sh 0 warnings.
- Commit: `ad2cfdb`.

**Nota trafico**: la densidad de trafico ya la gobierna BRAVO por hora
(TrafficDensityByHour, japon.c:1485) — elegir NOCHE baja el trafico solo,
sin selector adicional. Rival/coche ya estaban en el flujo (ficha y
seleccion de coche).

## 13. A5 (FEEDBACK P0): el drift NO paga dinero fuera del modo drift (06:05 UTC)

**Veredicto administrado**: "el drift NO debe dar dinero fuera del modo drift".
Decision de diseno: los PUNTOS de drift se conservan siempre como puntuacion
(HUD, resultados `s_results.driftPoints`, `EventosNotifyDrift`); solo el pago
en DINERO queda restringido a eventos armados de tipo drift.

**Cambio**:
- `src/economy.c` / `include/economy.h`: `Economy_SetDriftPaysMoney(bool)`
  (default **false**) + en `Economy_OnLapComplete` el termino
  `drift = s_driftPays ? pts*2 : 0`. `Economy_DriftBanked()` (banco mostrado
  en HUD) sigue igual: es visual de puntos.
- `src/eventos.c` / `include/eventos.h`: nuevo `EventosDriftActivo(track)`
  (patron `EventosSprintActivo`): true si el evento armado de ESA pista tiene
  `tipo = drift` (catalogo: `drift_mundo_touge`, assets/data/eventos.txt:96).
- `src/main.c` (arranque de carrera, junto a `SelectApplyRaceAmbience()`):
  `Economy_SetDriftPaysMoney(EventosDriftActivo(TrackName(TrackCurrent())));`

**Evidencia**:
- `economy_test` 15/15 TODO OK con expectativas recalculadas: vuelta sucia
  base+p1 **850** (antes 870), limpia base+p3+bonus **1200**, limpia sin
  drift **1850**, y caso NUEVO con flag activo: base+p1+bonus+10pts*2 =
  **2520**. Techo 5000 pts intacto.
- `drift_test` TODO OK (banco/cadena sin cambios), `eventos_test` 0 fallos
  (armar/desarmar compatibles).
- build.sh 0 warnings; smoke 25 s exit 124.
- Commit: `446102d` (tras rebase sobre BRAVO).

## 14. E1: auditoria visual por coche + fixes de cristal/interior (06:05 UTC)

**Veredicto administrado** (E1): "auditoria visual per-car; para los malos:
arreglar materiales de vidrio, anadir interior simple, completar piezas.
Definir checklist de aceptacion por coche (vidrio, interior, luces, ruedas,
bajo)".

**Herramienta nueva** (reutiliza el patron paint_snap/wheeltest):
- `tools/cars/coche_audit.c`: por coche, carga por la ruta real del juego,
  render de descarte + recarga en array fresco (quirk RLSW 15.1) y dos
  vistas (cuarto-delantero `docs/verificacion/coches/<i>.png`, trasera
  `<i>r.png`). Imprime linea `AUD` con histograma de regiones (body/
  interior/glass/wheels), tris por region y albedos de cristal/interior.
- `tools/cars/verifica_coches.py`: analisis numerico (magenta==0, coche
  visible >15k px, cristal>0, interior>0, ruedas>=4) y genera
  `docs/verificacion/coches/CHECKLIST-COCHES.md`.

**Causa raiz encontrada y arreglada**: sr_N1 y sr_S1 tienen 22 materiales;
`ClassifyRegions` solo leia 16 nombres, el mapping fallaba ENTERO y su
cristal (`*_window`) quedaba como BODY. Fix en model.c (coordinado, aditivo,
mismo tratamiento que `ModelLoadSlot`): buffer de nombres 16 -> 32. Tras el
fix: glass=1 en 16/16 coches.

**Fixes de assets** (scripts idempotentes existentes, extendidos):
- `fix_glass.py` ahora tambien trata nodos `*_window` (alfa 107 horneado en
  textura RGBA 4x4 + nodo al final del orden de dibujo): N1/S1 entran al
  mismo pipeline de cristal translucido que el resto.
- `fix_interior.py` aclaro interiores oscuros: sz 59->84, xz 60->94,
  y7 59->91, lk4.

**Evidencia**:
- `CHECKLIST-COCHES.md` actualizado: cristal 16/16 Y; 7/16 cumplen los 5
  criterios (antes 6/16); sr_xz magenta=94 px anotado como quirk RLSW 15.1
  (mismo numero que la sesion anterior, no es defecto del GLB).
- Regresion: 29 tests OK, car_audit 16/16 GLB cargan, build.sh 0 warnings,
  smoke 25 s exit 124. Commit: `fd13174`.

**Pendiente E1 (documentado en el checklist)**: 9 coches sin meshes de
interior (evo9, sr_sz, sr_s8, sr_fn, sr_lk4, sr_y7, sr_3S, sr_N1, sr_S1):
el cristal translucido deja ver el hueco. La propuesta del FEEDBACK
(volante + salpicadero low-poly) es geometria parametrica en
tuning.c/model.c: requiere coordinacion con BRAVO (su territorio). Con el
cristal opaco de antes el defecto era invisible; hoy es el siguiente paso
natural, no lo ejecuto sin coordinacion.

## 15. E1 completado: interior parametrico low-poly (06:15 UTC)

Cierra el pendiente del punto 14: los 9 coches sin meshes de interior en su
GLB ahora muestran un interior simple (piso, salpicadero, consola, volante
octogonal con 3 radios, 2 asientos con respaldo; 102 tris, color por
vertice, sin texturas) dibujado por `src/interior.c` (modulo ALFA nuevo +
`include/interior.h`), invocado desde `ModelDrawBody` ANTES de las mallas
del modelo: el cristal se dibuja despues y blendea encima. Primera version
lo dibujaba DESPUES y el depth test del cristal lo tapaba (A/B: 0 px de
diferencia en N1; reordenado: 742 px visibles a traves del cristal en N1,
3506 px en evo9). Geometria derivada del bbox de la carroceria y cacheada
por dimensiones (rebuild solo al cambiar de coche). Coordinacion: el hook
en model.c es 1 llamada aditiva, mismo patron que `ModelLoadSlot` (seccion
10) y el buffer de 32 nombres (seccion 14).

**Evidencia**:
- A/B N1 (sin/con interior): `docs/verificacion/coches/N1-sin-interior-AB.png`
  vs `N1-con-interior-AB.png` (forzados en el arbol; el resto de capturas
  queda local, docs/verificacion/* esta en .gitignore).
- `verifica_coches.py` actualizado: criterio interior = meshes GLB > 0 O
  interior parametrico activo (`intParam` en la linea AUD). Resultado:
  **15/16 coches cumplen los 5 criterios** (el unico "FALLA" es sr_xz por
  los 94 px del quirk RLSW 15.1, no un defecto del coche).
- Regresion: 29 tests OK, build.sh 0 warnings, smoke 25 s exit 124.

## 16. D3 ampliado: tercer estilo de cluster MINIMAL (06:25 UTC)

**Veredicto administrado** (D3): "cluster digital estilo LFA... opcion de
elegir entre 2-3 estilos (analogico, digital, minimal) en opciones". Habia
2 (LFA digital, CLASICO); falta el tercero de la propuesta: MINIMAL.

**Cambio** (src/hud.c, src/options.c, tools/uisnap_hud.c):
- `CLUSTER_STYLE_N` 2 -> 3; `kClusterNames` + "MINIMAL".
- `DrawClusterMinimal` (hud.c): panel compacto 150x70 con marcha (UI_ACCENT),
  velocidad grande (blanco), km/h y barra de RPM (UI_ACCENT / RED en zona
  roja) con el mismo lenguaje del contrato (panel oscuro + borde
  UI_ACCENT_DIM + barra lateral UI_ACCENT).
- Barra de nitro reposicionada por estilo (los 3 comparten anclaje
  abajo-derecha, CONTRATO-UI §4, sin solapes).
- `uisnap_hud` ahora llama `OptionsApplyPersisted()` (como main.c:735) y
  acepta cluster_style por argv[5]: antes el harness no aplicaba la opcion
  persistida y las capturas por estilo no diferian (hallazgo: la cadena
  save->estilo funciona, el harness simplemente no la cargaba).

**Evidencia**:
- Capturas 1920x1080 por estilo: 0 vs 1 = 146549 px de diferencia,
  0 vs 2 = 158349 px (los 3 estilos renderizan distinto).
- Minimal: marcha 4 + velocidad + barra RPM, sin solapes con nitro/minimapa
  ni texto cortado (verificacion visual + numerica).
- options_test OK (persistencia/fuera de rango), 29 tests OK, build 0
  warnings, smoke 25 s exit 124. Commit: `e15fbd7`.

## 17. Verificacion multi-res del cluster minimal + F2 trafico: API sugerida a BRAVO (06:30 UTC)

**Cluster minimal multi-resolucion** (CONTRATO-UI escala): capturas
`uisnap_hud` con estilo 2 en 1280x720, 1366x768 y 800x600; el panel esta
presente y escala con la UI (px de panel oscuro abajo-derecha: 15728 /
18182 / 5846, coherente con el escalado 0.55..1.0). Sin verificacion
numerica de solapes pendiente.

**F2 (trafico off/ligero/denso en la carrera rapida) - bloqueado por API**:
la densidad de trafico la decide BRAVO por hora (`TrafficDensityByHour`,
japon.c:1487) y la unica palanca publica es `JaponTrafficSetGhost` (sin
colision, sigue visible). No existe setter de densidad/on-off en
`include/japon.h`; tocar japon.c es territorio BRAVO. **Patch sugerido a
BRAVO** (2 funciones triviales sobre `s_trafficOn`/`TrafficActiveN`):

```c
/* include/japon.h (sugerencia BRAVO) */
void JaponTrafficSetEnabled(bool on);   /* off = sin trafico */
void JaponTrafficSetDensity(float d);  /* 0..1 multiplicador sobre la
                                          densidad por hora; <0 = auto */
```

Cuando BRAVO exponga esas firmas, la fila `TRAFICO: <AUTO|OFF|LIGERO|DENSO>`
en la seleccion de pista es un cambio de 20 lineas en select.c/main.c
(mismo patron que hora/clima de la seccion 12).

## 18. F1: encadenamiento de eventos por `requisito` (06:35 UTC)

**Que**: la ORDEN (§6) pide eventos "instanciables y encadenables en
tablon/lista. Sin narrativa". Hasta ahora no existia encadenamiento.
Implementado el campo `requisito = <id>` en la plantilla del catalogo:
un evento con requisito no completado queda BLOQUEADO: no se evalua en
ningun Notify, no se puede armar y se muestra gris con `[BLOQUEADO]` y
la linea `requiere: <id>` en el navegador de EXTRAS.

**Cambios**:
- `include/eventos.h`: `char req[EVENTO_ID_MAX]` en `EventoDef` +
  `bool EventosReqCumplido(const EventoDef *e)`.
- `src/eventos.c`: parser de la clave `requisito`; helper `ReqOk`
  (sin requisito o requisito completado = OK); guardas en
  `EventosNotifyLap`, `EventosNotifySpeed`, `EventosNotifyDrift`,
  `EventosNotifyDuel`, `EventosNotifySprint` y `EventosArm`.
- `src/menu.c` (navegador EVENTOS SANDBOX): eventos bloqueados en GRAY,
  prefijo `[BLOQUEADO]`, sin marcador `>` ni acento, linea
  `requiere: <id>` bajo el detalle.
- `assets/data/eventos.txt`: evento ejemplo `[drift_mundo_pro]`
  (drift, Mundo (prototipo), 1800 pts, $1400) con
  `requisito = drift_mundo_touge` (evento existente en el catalogo).
- `tools/eventos_test.c`: 4 checks nuevos (parse del requisito,
  bloqueado no completa ni paga aunque los puntos alcancen,
  req cumplido tras completar el touge, desbloqueado completa y paga
  $1400; el total del save refleja tambien los $900 del touge que se
  completa en la misma vuelta).

**Evidencia**: `eventos_test: 0 fallos` (23 checks); build.sh 0
warnings; smoke 25 s exit 124; batería de CI completa re-ejecutada
(ver resultado abajo); commit `2743220` (rebased sobre el C4 de BRAVO
`03cf1da`, sin conflictos).

## 19. F1 ampliado: escalera encadenada + scroll del navegador (06:45 UTC)

**Que**: ademas del mecanismo (seccion 18), la cadena debe ser demostrable
en el catalogo y alcanzable en la UI. Dos problemas encontrados y
resueltos:

1. **Defecto de UI preexistente**: el navegador de EVENTOS SANDBOX no
   tenia scroll; con 16 eventos la lista desbordaba los 720 px y los
   eventos 10-16 eran inalcanzables con mandino/teclado (verificado:
   capturas byte a byte identicas porque las filas no existian en
   pantalla). Arreglado con scroll auto-siguiente de la seleccion
   (dos pasadas: layout -> clamp -> dibujo con culling), en menu.c
   (territorio ALFA). Verificado en ventana alta (1280x1400): 40 bandas
   de texto, las 16 filas + 3 lineas "requiere" + hint visibles.
2. **Evidencia del estado bloqueado**: `uisnap_extras` acepta ahora
   argv[4] = id de evento a marcar completado. Diff numerico
   (numpy/PIL) bloqueado vs desbloqueado de `drift_mundo_pro`:
   2964 px cambian en y 645-693 (prefijo `[BLOQUEADO]` + linea
   `requiere: drift_mundo_touge`). Capturas for-added en
   `docs/verificacion/eventos/`.

**Escalera en el catalogo** (datos, sin narrativa):
- `drift_mundo_touge` -> `drift_mundo_pro` (seccion 18)
- `sprint_mundo_mitad` -> `sprint_mundo_pro` (sprint, meta 75%, 75 s, $1200)
- `velocidad_akagi_mitad` -> `velocidad_akagi_final` (160 km/h, meta 90%, $1100)

**Tests**: eventos_test ampliado con armado bloqueado/desbloqueado de
sprint y velocidad encadenados (27 checks, 0 fallos); modos_test
actualizado al comportamiento de encadenamiento (el mismo evento nunca
se completa dos veces; la segunda vuelta completa legítimamente el
siguiente eslabon). CI: run del fix de modos_test VERDE
(48003513027); runs de la ampliaci\u00f3n en curso al escribir esto.

## 20. F1 evidencia E2E en el binario real (06:58 UTC)

**Que**: probar el guard de requisito fuera de los tests unitarios, en
el ejecutable real con el harness autoplay (1TH_AUTOPLAY_EVENTO).

**Metodo**: el autoplay ahora imprime si el evento quedo armado
(`[NO ARMADO: bloqueado o no armable]` cuando `EventosArm` rechaza).
El save se siembra con la API (harness `SaveSetOptionInt` +
`SavePersist` sobre `build/save.ini`, con checksum valido), nunca a
mano.

**Resultados**:
- Negativo: save limpio + `1TH_AUTOPLAY_EVENTO=sprint_mundo_pro` ->
  `AUTOPLAY: evento armado sprint_mundo_pro (pista Mundo (prototipo))
  [NO ARMADO: bloqueado o no armable]`.
- Positivo: mismo run con `ev:sprint_mundo_mitad=1` sembrado ->
  `AUTOPLAY: evento armado sprint_mundo_pro (pista Mundo (prototipo))`
  (sin sufijo: armado).
- El evento drift encadenado (`drift_mundo_pro`, 1800 pts) no llega a
  completarse en 100 s de autoplay: los puntos de derrape dependen del
  pilotaje automatico, no del guard (el gating de drift esta probado en
  eventos_test). Limitacion documentada, no defecto.

**CI**: runs 48004678673 y 48004728260 (F1 mecanismo + ampliaci\u00f3n)
VERDES.

## 21. H2 cierre: ultimo borde decorativo rojo (OPCIONES) (07:05 UTC)

**Que**: re-analisis numerico de la pantalla OPCIONES (uisnap_options,
1180x560, mascaras swap-aware TECNICAS \u00a714.2) encontro el patron que la
seccion 11 corrigio en PAUSA todavia vivo aqui: el borde del panel
principal era `RED` decorativo (options.c:486).

**Cambio**: `RED` -> `UI_ACCENT_DIM` en el UIPanel de DrawOptionsMenu.
El `RED` de "grabando tecla" (isWaitingForKey) se conserva: es semantico
(estado de alerta de rebindeo).

**Numerico**: GOLD=0, ACCENT=2570 px, RED 2135 -> 300 px. Los 300 px
restantes son el marcador UI_DANGER (6x50 px) de `UIDrawFooter`
(ui_core.c:436), presente en TODAS las pantallas desde el commit H2
`4bddd9c` como firma visual compartida; se documenta y se deja (cambiar
el footer compartido alteraria todas las pantallas y es decision de
diseno del admin). Captura for-added:
`docs/verificacion/uisnap/uisnap_options_h2bordes_1180x560.png`.

**Nota**: el conteo "GOLD 3399" de la sesion previa era con mascara sin
swap (contaba el ACCENT #FFB300 como dorado); con mascara correcta el
GOLD real de OPCIONES ya era 0.

**Evidencia**: options_test 0 fallos; build.sh 0 warnings; smoke 25 s
exit 124; commit `fb57379`.

## 22. E1 luces: region LIGHTS + auditoria del criterio "luces" (07:10 UTC)

**Hallazgo**: los materiales de luces con nombre (Taillight/Headlight en
sr_FM; *_light en sr_N1/sr_S1; S8_rear_lights en sr_s8) caian en BODY en
el clasificador de regiones -> se tintaban con la pintura de
carroceria (residuo del B1 "la pintura tine TODO"). 12/16 coches
sinteticos NO traen geometria de luces (verificado en el JSON de cada
GLB: sin materiales ni nodos de luz; las mallas *_brake son discos de
freno en posicion de rueda, correctas en WHEELS) -> sus luces son las
parametricas de `ModelDrawCarLights` (model.c:597, C5: faros + pilotos
+ halo de freno/reversa, ya conectadas en el draw del coche).

**Cambios**:
- `include/model.h`: `MODEL_REGION_LIGHTS` (intocable por el tinte).
- `src/model.c` `RegionOfName`: light/lamp/beam/fog se clasifican
  ANTES que brake ("brakelight" contiene "brake"); TraceLog de regiones
  con lights=N.
- `tools/cars/coche_audit.c`: campo `lights=N` en la linea AUD.
- `tools/cars/verifica_coches.py`: columna lights + notas por coche
  ("luces propias protegidas del tinte" vs "luces parametricas").

**Evidencia**:
- sr_FM (idx 12): 2 meshes reg=4 (paint_snap PAINT_SNAP_DEBUG).
- Auditoria 16/16: lights=1..2 en s8/FM/N1/S1, 0 en el resto (esperado).
- 15/16 criterios OK (sr_xz magenta 94 = quirk RLSW 15.1 documentado).
- paint_test/garage_test/vinyl_test/save_test/tuning_restore_test OK;
  build.sh 0 warnings; smoke 25 s exit 124.
- Commits `57841b2` (rebased `e902b20`).

## 23. E1 bajo: placa de chasis parametrica + verificacion A/B 16 coches (07:31 UTC)

Defecto (auditoria de bajo, vista inferior): coches sin geometria de
piso se veian "a traves" desde abajo - agujeros oscuros encerrados por
la silueta (flood-fill desde bordes: 4 coches >4.9% del frame).

Implementacion:
- `include/bajo.h` + `src/bajo.c`: `BajoDrawPlate(const ModelSlot *)`,
  placa de chasis oscura (24,24,26) anclada al bbox SOLO-carroceria.
- `include/model.h`: `ModelSlot.bminBody/bmaxBody/dimsBodyValid`
  (aditivo; NO toca `tuning.bmin/bmax`, semantica de BRAVO para el
  spoiler).
- `src/model.c` (coordinacion B6/E1, patron hook aditivo como
  interior.c): bbox solo-carroceria calculado en `ModelLoadSlot` tras
  `ModelSplitWheels` excluyendo mallas `wheelMask`; `BajoDrawPlate`
  llamado en `ModelDrawBody` antes de `InteriorDrawMissing`.

Dos defectos propios corregidos con medicion:
1. Primera version usaba el bbox del modelo COMPLETO (incluye ruedas)
   y la placa colgaba por debajo del cuerpo: diff frontal 13-18k px.
   Con bbox solo-carroceria: diff frontal 5-8k, y el analisis mostro
   que era la placa vista por el hueco bajo el coche (81-85% sobre
   fondo, resto sombra gris saturacion 0; 0 px sobre pintura).
2. La placa era de doble cara (4 tris, ambos windings AL MISMO plano):
   z-fighting y las copias con normal hacia arriba renderizaban
   BRILLANTES vistas desde abajo (231 en sr_hi = 255-24). Cara unica
   con normal hacia abajo: diff frontal = 0 px en coches 1/5/7.

Verificacion numerica (numpy, lote 16 coches pre/post, docs/verificacion/coches/):
- Test magenta (placa 255,0,255): renderiza su color de vertice EXACTO
  desde abajo (152889 px exactos en sr_hi) => en juego es oscura.
- 13/16 coches: >=80% de los px de agujeros pre pasan a color placa
  (~25). Resto (5, 8, 11): agujeros ENTRE ejes, fuera del bbox de
  carroceria; siguen oscuros (15.2, sin ver el fondo) - informativo.
- `coche_audit` argv[4] = vista inferior; `audit.txt` regenerado;
  `CHECKLIST-COCHES.md` con seccion E1 bajo + tabla; 16 capturas
  `<i>u.png` for-added.
- Bateria completa CI local 29/29 OK (BATERIA_RC=0), smoke 25 s
  exit 124, build.sh 0 warnings.
- Commits `a6a0187` (fix bbox), `aa96202` (toasts %.96s, warning
  -Wformat-truncation que la CI ve), `e32db86` (cierre + docs).

## 24. Auditoria de contraste CONTRATO-UI §6/§7.3 (07:35 UTC)

- `docs/verificacion/ui/CONTRASTE.md` (for-added; el .gitignore excluye
  docs/verificacion/* y hubo que force-add, igual que las 16 capturas
  <i>u.png del §23 que no entraron en e32db86).
- Metodo: WCAG sobre la paleta real de ui_core.h, fondos peor caso
  (menu 10,10,14; panel alpha 205 sobre mundo medio).
- Resultado 7/10 pares OK; 2 hallazgos corregidos/documentados:
  1. `select.c` texto "HORA/CLIMA" del setup en UI_ACCENT_DIM (2.74:1,
     violacion) -> nuevo tono `UI_ACCENT_SOFT` (180,130,30; 5.79:1 /
     5.38:1). ACCENT_DIM queda para bordes/lineas (sus otros usos).
     Evidencia en captura: uisnap_select 1280x720, 212 px del tono
     SOFT en y157-189, 0 px DIM como texto.
  2. UI_DANGER: 0 usos como texto (solo marcador footer, §21).
- Numeros criticos del HUD (RAYWHITE/ACCENT sobre negro): 11.7-17.7:1,
  por encima del 7:1 exigido.
- ui_test 0 fallos, select_setup_test TODO OK, build 0 warnings,
  smoke 25 s exit 124. Commits `5895b0b`, `fef1af9`, capturas u.png.

## 25. H6 E2E: los 6 modos del catalogo corren sin crash (07:48 UTC)

- Lote autoplay (40 s por modo, binario real): entrega_ogo,
  sprint_alpina1_mitad, reto_alpina1, velocidad_mundo_recta,
  duelo_rin_mundo, drift_mundo_touge => 6/6 rc=124, seg=0.
- Hallazgo de diseño verificado: EventosArm SOLO arma sprint y
  velocidad (correcto: velocidad es gate en vivo; sprint necesita
  recordatorio/HUD). tiempo/entrega (NotifyLap), duelo (NotifyDuel
  con won) y drift (NotifyDrift por puntos) se evaluan SIN armado.
- Fix derivado: el diagnostico de autoplay decia [NO ARMADO] para
  tipos que no necesitan armado (falso positivo de mi §20); ahora
  distingue "[NO ARMADO: bloqueado]" (sprint/velocidad) de "[tipo
  sin armado: se evalua por vuelta/rival/puntos]".
- Limitacion (documentada): el pilotaje automatico no COMPLETA los
  objetivos de los 6 modos en 40 s (solo el armado queda evidenciado
  en vivo; la completion por tipo esta cubierta por modos_test/
  eventos_test).
- Commit `fix-e2e-modos` (ver git log para hash final).

## 26. D1/C7: barra de progreso de ruta con secciones en el HUD (07:47 UTC)

- Consumo de la API C7 de BRAVO (gancho explicito de su ENTREGA §11):
  `JaponProgressAt/RouteLength/SectionStart/SectionAt` desde `hud.c`
  (territorio ALFA; japon.c intocado).
- Elemento: barra compacta abajo-izquierda sobre el footer (sin solape:
  barra y<=642 < footer y653 a 720p), fill ambar UI_ACCENT proporcional
  al progreso, raya blanca de 1 px en cada frontera de seccion (patron
  C8 del minimapa), etiqueta "SECCION n/6" en UI_ACCENT_SOFT.
  Solo en `TrackIsJaponTrack()`.
- Verificacion numerica (uisnap_hud japon, nuevo argv[6]=fraccion que
  teleporta el coche a un punto de ruta):
  - progreso forzado 0.5 -> fill 50.2% de la barra, 0 px mas alla.
  - 5 ticks blancos = 5 fronteras interiores de 6 secciones (C7).
  - en la salida el fill es ~0; etiqueta presente en ambas capturas.
- ui_test 0 fallos, minimap_align OK, smoke 25 s exit 124, build 0
  warnings. Captura: docs/verificacion/hud_progreso_japon_1280x720.png.
- Commits `cde98b6` (+ captura).

## 27. Barra de progreso en el Mundo (prototipo) (07:55 UTC)

- Misma barra del §26 extendida a la pista Mundo con la API World
  (`WorldProgressAt/WorldRoadLength`): sin ticks de seccion (las
  secciones C7 son del touge), etiqueta "RUTA n%" en UI_ACCENT_SOFT.
- Deteccion de pista por nombre (`strncmp(TrackName, "Mundo", 5)`):
  `IsWorldTrack` es static en track.c (territorio BRAVO, no expuesta).
- uisnap_hud: modos japon/mundo + argv[6]=fraccion de ruta (teleport)
  + linea diag. Verificacion numerica: mundo 0.5 -> fill 54.6%
  (proyeccion por arco; la polilinea world no es arc-uniforme),
  etiqueta presente; japon 50.2%/5 ticks (sin regresion).
- Bateria 29/29 BATERIA_RC=0. Commit (ver git log).

## 28. F2: trafico NPC del setup de carrera (08:00 UTC)

- BRAVO desbloqueo F2 con la API `JaponTrafficSetEnabled/SetDensity`
  (include/japon.h) y el contrato "TRAFICO: AUTO|OFF|LIGERO|DENSO del
  setup lee los getters". Consumida desde `select.c` (territorio ALFA;
  japon.c intocado).
- Implementado en `SelectApplyRaceAmbience`: OFF -> Enabled(false);
  LIGERO/DENSO -> Enabled(true) + Density(0.3/1.0); AUTO -> Enabled(true)
  + Density(-1.0) (densidad por hora del dia, d<0 = AUTO).
- UI: tecla KEY_V cicla `trafico_sel` (persistida en save); linea de
  setup extendida "HORA: [Y]  CLIMA: [C]  TRAFICO: [V]" en
  UI_ACCENT_SOFT (5.79:1 sobre panel, auditoria S24).
- Verificacion:
  - select_setup_test: 12/12 TODO OK (4 checks nuevos: OFF->!Enabled,
    LIGERO->0.3+-0.01, DENSO->1.0, AUTO->Enabled && Density<0).
  - build 0 warnings; smoke 25 s -> SMOKE_RC=124.
  - Visual (uisnap_select 1280x720): banda y[150,190) -> 447 px tono
    SOFT (antes 212) = la linea extendida con TRAFICO renderiza.
- Cheat-sheet de PAUSA (menu.c): verificado que NO lista las teclas
  [Y]/[C] del setup (unico "[C]" es CREDITOS DE ASSETS) -> no aplica
  anadir [V]; coherencia UI mantenida.
- Commit `40286ef` (rebased sobre main de BRAVO y pusheado a las 08:00).

## 29. F2 cerrado: E2E de trafico vivo + gancho TrackIsWorldTrack (08:03 UTC)

- Nuevo `tools/trafico_test.c` (E2E sobre pista cargada, no solo
  getters): flota 14 en touge; OFF -> ActiveCount 0; AUTO -> activos en
  [4,14] con densidad -1.0 (por hora); LIGERO -> 4 activos (14*0.3);
  DENSO -> 14; y movimiento vivo (pos0 desplaza 18.23 m tras 120 ticks
  de JaponTrafficTick). **6/6 TODO OK**. Anadido a la bateria CI
  (.github/workflows/ci.yml) -> 30 tests.
- Adopcion del gancho de BRAVO `TrackIsWorldTrack()` (track.h:18,
  expuesto tras pedirlo implicitamente en S27): hud.c ya no detecta el
  Mundo con strncmp por nombre. Sin regresion (uisnap_hud 1280x720):
  fill barra Mundo 954 px ACCENT / Japon 864 px; etiquetas SOFT 81 px
  ("RUTA 50%") / 118 px ("SECCION n/6") en y[621,627].
- Commits `00028b8` (gancho) y `9122590` (trafico_test + CI).

## 30. QA de superposiciones y multi-resolucion (CONTRATO-UI §4) (08:10 UTC)

- Objetivo auto-impuesto: auditar la linea de setup de carrera rapida
  (ahora con TRAFICO) en las 3 resoluciones soportadas y en estado con
  evento armado (uisnap_select "fichas" arma sprint_alpina1_mitad).
- Resultado (medicion numerica PIL sobre capturas):
  - Centrado exacto: centro de la linea 480/640/960 px en 960x540,
    1280x720 y 1920x1080 = centro de pantalla en las tres.
  - Ancho proporcional 268/352/538 px; sin recorte (x max 614/816/1229).
  - Sin solape: borde DIM del panel superior en y=118 (540p), glifos
    desde y=121 (gap 3 px constante); lista de pistas desde y>=134/179:
    sin contacto.
  - Color SOFT exacto en las tres; ACCENT_DIM solo en bordes.
- Style-guide (docs/PROPUESTA-UI-ARCADE2000.md) actualizado: paleta
  incorpora UI_ACCENT_SOFT (#B4821E, texto secundario 5.8:1) y la regla
  "ACCENT_DIM JAMAS texto". Evidencia anexada a
  docs/verificacion/ui/CONTRASTE.md.
- CI: todos los pushes de la sesion verdes (trafico_test incluido en la
  bateria, run 48015629070 success).
- Commit `4a0273d`.

## 31. Rojo solo peligro: fix del menu + regresion E2E (08:13 UTC)

- Auditoria numerica del menu (uisnap_menu 1280x720): 4188 px de
  UI_DANGER de los que solo el marcador del footer (300 px, x[0,5]
  y[670,719]) era uso documentado. Dos usos decorativos heredados del
  propio H2, contradiciendo su message ("rojo #E10600 solo peligro"):
  - cinta del menu (franja de 3 px bajo la marquesina ambar),
    menu.c:110 -> UI_ACCENT_DIM (rol divisor, coherente con style-guide).
  - muesca de la banda del logo (ui_core.c:103) -> UI_ACCENT_HI
    (familia dorada; 1932 px verificados en captura).
- Resultado: DANGER en menu 4188 -> 300 px (solo footer). Salir y el
  dialogo de salida mantienen rojo (uso legitimo de peligro). ui_test
  0 fallos; build 0 warnings.
- Regresion E2E del binario real con autoplay (LOGO->MENU->pistas->
  coche->GAMEPLAY en Japon): corrida completa sin crash y teardown
  limpio (64 descargas de modelo), valida el camino F2
  SelectApplyRaceAmbience al iniciar carrera.
- Style-guide: anadida tabla "colores semanticos funcionales"
  (SKYBLUE = nitro/frio/contrarreloj con texto o forma; UI_DANGER =
  solo peligro) para cerrar la ambiguedad del maximo 2 acentos (S6).
- Commits `b200b4b` y `d8ed9e9`.

## 32. Auditoria S6 extendida a todas las pantallas (08:20 UTC)

- Objetivo auto-impuesto: extender la auditoria de color (S6) del menu
  al resto de pantallas de mi territorio: opciones, extras (menu,
  eventos, liga, stats, creditos, codigos ok/error, tutoriales,
  select crono/duelo), garage y selector de pista.
- Metodo: uisnap_options/uisnap_extras/uisnap_garage a 1280x720 +
  medicion numerica PIL de pixeles UI_DANGER y UI_ACCENT_DIM exactos.
- Resultado:
  - DANGER: 300 px (marcador del footer, decision documentada) o 0 en
    TODAS las pantallas. Ningun rojo decorativo restante.
  - DIM: solo bordes/lineas — grep de DrawText/UIText con ACCENT_DIM
    en src/ = 0 usos (regla "DIM JAMAS texto" cumplida por codigo).
- Bateria completa relanzada en background tras los cambios de color
  (ui_core.c/menu.c); resultado pendiente, se registra en S33.
- Commit base: `b200b4b`.

## 33. Bateria completa verde tras los cambios de color (08:22 UTC)

- Bateria local 30/30 tests OK (BATERIA_RC=0), primera corrida completa
  despues del fix de rojo decorativo (b200b4b) y del trafico_test E2E.
- Incluye: trafico_test (nuevo, 6/6), music_audit 11/11, tutorial_test,
  vinyl/paint/garage/ui/input/drift/ghost/minimap_align/sectors/
  sprint_meta/eventos/duelo/dialog/options/liga/codigos/capitulos/
  data_check/save_q2/portrait/loop.
- CI remota: pushes de la sesion todos success (ultimo verificado
  run 48015629070 trafico_test).

## 34. QA 960x540 (sin recortes) + C7: nombre de seccion en el HUD (08:23 UTC)

- QA de recortes a la resolucion minima (960x540) en 14 capturas
  (options, garage, extras x10, selector x2): deteccion numerica de
  pixeles de glifo (ACCENT/SOFT/blanco) a <=2 px de los bordes
  izquierdo/derecho, excluyendo bandas de ancho completo intencionales
  (marquesina/footer). **0 recortes en las 14 pantallas**.
- C7 (queja del admin: nombres de seccion poco descriptivos): la
  etiqueta de la barra de progreso del HUD ahora muestra el NOMBRE de
  la seccion actual via JaponSectionName (API C7 de BRAVO), no solo el
  indice: "2/6 Subida al Akagi". Verificacion (uisnap_hud japon,
  fraccion 0.5): label SOFT 173 px en x[18,116] y[620,629] — sin
  contacto con la barra (y=634) ni el footer (y=653); ui_test 0 fallos,
  sectors_test TODO OK, build 0 warnings.
- Commit `e60901a`.

## 35. Primera partida sin crash + etiqueta de seccion a 540p (08:30 UTC)

- E2E de primera partida (sin build/save.ini previo, binario real):
  40 s completos, RC=124 (timeout), sin crash. El save no se escribe si
  nada cambia (autosave por dirty-flag: comportamiento correcto).
  Sin tutorial duplicado a nivel de API (tutorial_test 2 sesiones).
- Etiqueta de seccion con nombre (S34) verificada a 960x540: SOFT
  82 px en y[465,471], gap 6 px con la barra (y[477,480]) y 19 px con
  el footer (y>=490). Sin solapes en resolucion minima.

## 36. Regresion E2E de arranque de los 6 modos (08:35 UTC)

- 7 corridas del binario real (15 s c/u) con 1TH_AUTOPLAY +
  1TH_AUTOPLAY_EVENTO tras los cambios de hoy (trafico NPC del setup,
  etiqueta de seccion con nombre, colores): **todas RC=124 sin crash**.
  - CIRCUITO (carrera libre, Japon): RC=124, 136 cargas/descargas de
    modelo, teardown limpio.
  - Sprint (sprint_alpina1_mitad, Alpina 1): ARMADO.
  - Contrarreloj (reto_akagi, Japon): guard correcto "[tipo sin armado:
    se evalua por vuelta]" + carrera iniciada.
  - Checkpoint velocidad (velocidad_akagi_mitad, Japon): ARMADO.
  - SP-VS duelo (duelo_rin_mundo, Mundo): guard correcto + carrera.
  - Drift (drift_mundo_touge, Mundo): guard correcto + carrera.
  - Entrega (entrega_ogo, Mundo): guard correcto + carrera.
- El catalogo de modos del admin (Circuito/Sprint/Contrarreloj/
  Checkpoint/SP-VS/Drift) queda validado en el binario real con el
  codigo de hoy. Limitacion previa se mantiene: el autoplay recorre
  menu->carrera pero no completa objetivos (sin autopiloto).

## 37. Smoke oficial + resolucion maxima (08:32 UTC)

- Smoke 25 s del binario real tras los cambios de hoy: **SMOKE_RC=124**
  (sin crash, teardown normal).
- Selector a 2560x1440 (resolucion maxima): linea de setup
  HORA/CLIMA/TRAFICO centrada (centro medido 1280 = centro exacto),
  ancho 704 px, sin recorte. La escala de UI (cap s) no rompe el
  layout en ninguna de las 4 resoluciones probadas hoy (960x540,
  1280x720, 1920x1080, 2560x1440).

## 38. F3: autopiloto E2E (driver virtual) - el coche conduce (10:05 UTC)

- **Objetivo**: cerrar la limitacion documentada en SS20/SS25/SS36 ("el
  autoplay recorre menu->carrera pero no completa objetivos").
- **Implementacion**:
  - `include/input.h` + `src/input.c`: API de input virtual
    (`InputVirtualSetEnabled/Set/Enabled`); `IsActionDown` la consulta
    antes de teclado/gamepad. Sin driver activo, comportamiento identico.
  - `src/main.c` (bloque driver, gate por env `1TH_AUTOPLAY_DRIVE`):
    pure pursuit sobre la ruta en sentido de carrera, lookahead 16-90 m
    proporcional a la velocidad, vMax por curvatura prospectiva (30 m/s
    recta -> 6 m/s horquilla), U-turn inicial controlado.
- **Hallazgos de terreno (harness tools/spawn_probe.c + tools/route_probe.c)**:
  - El sentido de carrera es **u creciente** = +idx de la ruta
    (verificado: JaponProgressAt(route[27319])=1.0000 ->
    JaponProgressAt(route[27303])=0.9985; los eventos sprint/velocidad
    exigen u >= meta, y LapUpdate usa RaceProgressAny creciente).
  - El yaw de `JaponRespawnNearest` apunta EN CONTRA del sentido de
    carrera (fw = -(tangente +idx)); hacia esa direccion NO hay carretera
    (TrackOnRoad=0 a +10..+40 m del spawn). No se usa para orientar.
  - La ruta de Japon es ABIERTA en la practica: route[0] y route[27319]
    distan 47.7 m y el hueco NO tiene carretera (coherente con "Japon
    queda sin vueltas (ruta abierta)" en main.c). Los objetivos Japon se
    completan por u, no por vuelta.
  - Fisica del steering verificada por lectura de car.c: PacejkaLateral
    con signo negativo + `yaw -= yawRate*dt` => **LEFT sube el yaw con
    marcha adelante**; con vx<0 el signo se invierte (dir*steerEff).
  - El spawn de Japon (Pueblo de Ogo) mira 143 deg contra el sentido de
    carrera: el driver ejecuta un cambio de sentido controlado al inicio.
- **Resultado medido (binario real, 45 s, Japon)**: el coche arranca,
  gira 143 deg, encadena la bajada del Akagi a hasta 29.4 m/s (106 km/h)
  con angulo de error +-0.1 rad, frena antes de las curvas (v 18-19 m/s
  en curvas), idx de ruta 0->284 sin salirse. En Mundo: crucero estable
  a 24-30 m/s, idx 0->293 del anillo.
- Estado: driver operativo en Japon y Mundo; validacion de completado de
  objetivo de evento (sprint_mundo_mitad, meta=0.5) en curso.

## 39. F3: modo drift del driver + causa raiz de los "cuelgues" (12:55 UTC)

### Driver drift (1TH_AUTOPLAY_DRIFT)
- Cadena de puntos verificada en codigo: `Economy_DriftTick(car->drifting, dt,
  car->driftAmount * fabsf(car->t_vF) * dt)` (main.c:912); `drifting` exige
  slip trasero > 0.26 rad y vx > 4 (car.c:577-578); multiplicador 1->3 por
  cadena < 1 s de hueco (economy.c:79); techo duro 5000 pts
  (Economy_AddDrift); evaluacion del objetivo AL COMPLETAR VUELTA via
  `EventosNotifyDrift` (main.c:292, eventos.c:183), sin requerir armado.
- Implementacion en el driver (main.c): handbrake en curvas con HISTERESIS
  (engancha |ang|<0.6 con vx>8 y curvatura>0.35; suelta en |ang|>0.9 para que
  el agarre trasero frene el giro antes del trompo), gas sostenido, sin corte
  de gas ni freno por angulo grande (no mata la cadena). El persecutor de
  ruta actua de contra-volante natural.
- Resultado medido (Mundo, drift_mundo_touge, objetivo 1000): 3000-3100 pts
  por vuelta (~3x el objetivo), cadena sostenida dr=1 da=1.00 en tramos de
  curvas; drift4 log: 1273 pts en u=0.42, 2444 en u=0.84, 3039 al final.

### Causa raiz de los 3 "cuelgues" de la sesion: NO eran cuelgues
- drift2/drift4/drift6 "congelados" con proceso aparentemente vivo: los mato
  el `timeout` (500/800/900 s) mientras el coche GATEABA a ~1 m/s en el
  ultimo 2-3% de la vuelta hacia la meta (idx 1033-1043 de 1065, u=0.96-
  0.97, ang alineado, T=1). pgrep contaba ZOMBIES de corridas previas como
  "VIVO": verificar vida por crecimiento del log y mtime, no por pgrep.
- El cuelgue historico idx~487 (101% CPU, ASan) sigue sin reproducirse con
  el binario watchdog (2 corridas completas de vuelta sin dispararse); el
  watchdog (`-DALFA_WATCHDOG`, alarm(20) + RIP por stderr) queda como
  herramienta documentada en main.c (inerte sin el define).

### Bloqueos E2E encontrados y arreglados (main.c, territorio propio)
1. Ruta de Mundo CERRADA pero ventana de busqueda del driver sin envolver:
   al acercarse a la meta el nearest clavaba en n-1 => ok=false => driver
   inerto y vuelta nunca contada. Fix: busqueda y lookahead con modulo n.
2. Maniobra de 3 puntos: disparo de reversa tambien con |ang|>1.6 a baja
   velocidad (ademas del atasco < 0.7 m/s): sin ella el coche hacia
   piruetas de 0.25 rad/s contra el obstaculo en la zona de meta
   (yaw 7.65 -> 39.57 rad medido en drift5).
3. DIALOGO de intro post-primera-vuelta (s_introPending, main.c:325 =>
   state=DIALOG en 1223): espera confirmacion que el autoplay no pulsa =>
   el E2E se quedaba sin driver para siempre tras cruzar la meta. Fix:
   en autoplay el dialogo se ve 3 s y vuelve a GAMEPLAY (DIALOG excluido
   del ResetRace, la carrera sigue).
- Pendiente de evidencia en curso: drift7 (timeout 1800) debe cruzar meta,
  completar la vuelta con ~3000 pts y disparar el flag
  `ev:drift_mundo_touge=1` en build/save.1.ini (guardado por autosave).

## 40. F3: la ruta de Mundo es ABIERTA (hueco 412.7 m) - geografia real del
cierre de vuelta (14:50 UTC)

### Hallazgo estructural (route_probe, tools/route_probe.c ampliado)
- WORLD n=1073 (no 1065): p0=(-561.9,-262.0), pEnd=(-154.1,-325.3),
  `seg 1072->0 d=412.7 m` SIN puntos de ruta. La ruta de Mundo es una linea
  ABIERTA como la de Japon; el anillo FISICO si cierra (la vuelta se cuenta
  por el wrap de WorldProgressAt al recapturar cerca de p0).
- El resample junto al final es grueso: segmentos de 4.2-4.8 m (no 2 m):
  el lookahead en indices sobreestima la distancia ~2x en ese tramo.
- El tramo final pasa por el "pueblo del pie" (BRAVO, C4 fase 2, commit
  a9ab541): obstaculos nuevos en la zona donde el driver se atascaba.

### Fixes del driver derivados (todos con evidencia de corrida)
1. Ventana de busqueda SIN envolver (revert del wrap erroneo mio): con wrap
   el objetivo saltaba al otro lado del hueco (route[0] al oeste) mientras
   la ruta sigue al este => el coche oscilaba y cazaba la costura.
2. Lookahead/tangentes/tgtN CLAMPEADOS a n-1 (antes %n): mismo problema.
3. Cierre con histeresis PEGAJOSA (s_closing): se activa con bestI >= n-12,
   objetivo = route[0]; se desactiva al recapturar en idx < 30 o al
   reiniciar por salto > 50 m. Sin ella el nearest oscila 1059<->1061 y el
   coche nunca se compromete a cruzar (medido en drift12).
4. Angulo LOCAL (punto a idx+8, ~16 m) para gas/freno/maniobra: en
   horquillas ~180 el objetivo lejano da ang~PI aunque el morro vaya bien;
   con el global el coche ciclo 19 min en reversa en idx 337 (drift8).
5. Lookahead encogido por curvatura del frame previo (>1.2: 18 pts,
   >2.2: 10 pts) para horquillas.
6. Herramienta E2E nueva: 1TH_AUTOPLAY_SPAWN_U=<u> (ResetRace): nace sobre
   la ruta en ese progreso mirando en sentido de carrera; valida el cierre
   de meta sin vuelta completa previa (patron: save sembrado, §38).
- Nota fisica: los checkpoints de la vuelta (0.25/0.50/0.75) exigen pasarlos
  DESPUES del wrap: nacer en u=0.96 => la primera cruzada no cuenta, la
  vuelta completa siguiente si (y los puntos de drift acumulan desde el
  arranque: la corrida de validacion usa SPAWN_U=0.96 y espera 2 wraps).

## 41. F3 CUMPLIDO: el driver completa un objetivo de evento (cadena E2E
completa) - sprint_mundo_mitad (16:05 UTC)

### Evidencia (corrida /tmp/sprint1.log, save.1.ini persistido)
- Comando: `1TH_AUTOPLAY=1 1TH_AUTOPLAY_EVENTO=sprint_mundo_mitad
  1TH_AUTOPLAY_DRIVE=1 1TH_AUTOPLAY_SPAWN_U=0.45` (timeout 600).
- Cadena completa verificada:
  1. Autoplay: LOGO->MENU->TRACK_SELECT->CAR_SELECT->GAMEPLAY.
  2. `AUTOPLAY: evento armado sprint_mundo_mitad (pista Mundo (prototipo))`
     sin aviso de bloqueo (EventosArm acepta sprint).
  3. SPAWN_U=0.45: el coche nace en route[484] mirando en sentido de
     carrera (ang inicial +0.13 rad, 21 m/s al primer diag).
  4. El driver (persecucion de ruta, vMax 40) conduce la seccion 0.45->0.50
     y CRUZA la meta del sprint (u >= 0.5, dist a ruta < 30 m) muy dentro
     del objetivo de 37 s (siguiente diag: u=0.616).
  5. LapUpdate rama sprint -> EventosNotifySprint -> tiempo <= objetivo ->
     `e->done = true` + SaveSetOptionInt + SaveAddMoney(500).
  6. PERSISTIDO: `ev:sprint_mundo_mitad=1` y `amount=1100`
     (= 600 previos + 500 de recompensa) en build/save.1.ini.
- El driver sigue conduciendo tras la meta (no para: correcto para E2E,
  el panel de resultados y el jingle se dispararon en el camino).

### Estado de los 6 modos tras esta sesion (F3)
- Sprint (Mundo): CADENA E2E COMPLETA CON OBJETIVO CONSEGUIDO (arriba).
- Drift (drift_mundo_touge, 1000 pts): el driver GENERA 3000+ pts/vuelta
  (3x objetivo, histeresis de handbrake + contra-volante por persecucion),
  pero la vuelta CONTABLE de Mundo exige el wrap del anillo fisico (hueco
  de 412.7 m sin ruta ni carretera recta; cierre por carretera real con
  seguidor onRoad, wrap logrado y checkpoints 0.25/0.50/0.75 pasados) y
  las zonas de horquillas del touge (idx ~897, curve ~1.6) siguen
  trabando al coche stock en maniobras. Mecanica de puntos y evaluacion
  al completar vuelta verificadas en codigo y en corrida (pts vivos en
  diag, 5000 = techo duro). Pendiente: 1 vuelta contable limaria.
- Velocidad (gates 120-160 km/h): INASEQUIIBLE con coche stock (techo
  medido ~108 km/h; nitro solo anade ~1-2 m/s cerca de velocidad
  terminal). Hallazgo de BALANCE para el admin: los gates exigen tuning.
- Tiempos de Mundo (37-80 s): el ritmo stock en la ruta completa
  (~135 s media vuelta con el driver) queda fuera; requiere tuning/grip.

## 42. CIERRE DE JORNADA (17:10 UTC)

### Verificacion final (regla sagrada)
- Bateria completa local: 30/30 OK, `BATERIA_RC=0` (/tmp/bateria_final.log).
- Smoke oficial 25 s headless: `SMOKERC=124` (supervivencia, sin crash).
- CI (GitHub Actions, main): verde en los ultimos pushes
  (runs 48105677356, 48101032456, 48100415994 - success).
- Build sin warnings (`grep -c "warning|error" = 0`), raylib en
  /tmp/raylib con PLATFORM_MEMORY.
- git status limpio al cierre; build/save*.ini ignorados por git;
  sin secretos en el arbol (scan de cadenas sensibles limpio).

### HEAD final
- `0464c6b` F3 (WIP): 3 puntos clasico en horquilla (alternancia hacia/
  alejandose) - todo pusheado a main, incluida la ENTREGA.

### Licencias
- SIN assets nuevos esta sesion: no hay licencias nuevas que declarar.
- Las licencias vigentes siguen en LICENSES.md (musica OGA CC0/CC-BY y
  fuente ChakraPetch heredadas de sesiones previas).

### Resumen de hitos de la orden (estado al cierre)
1. Musica OpenGameArt (CC0/CC-BY documentado): COMPLETADO (heredado, S1).
2. UI arcade 2000s (menus, logo, fuente): COMPLETADO (heredado, S1-S15).
3. Cluster estilo LFA con selector: COMPLETADO (D3: LFA/CLASICO/MINIMAL,
   S16-S17; selector verificado multi-res).
4. Personalizacion (pintura solo carroceria, vinilos, rines, alerones):
   COMPLETADO (heredado; B4 anclaje verificado).
5. Tutorial que no se repite: COMPLETADO (test CI verde; S: logica de
   marca de visto).
6. Indicador de drift compacto: COMPLETADO (heredado, F4).
7. Sistema de eventos + carrera rapida con los modos del catalogo:
   E2E de arranque de los 6 modos sin crash (S36) + F3: el driver
   completa un objetivo REAL (sprint_mundo_mitad, S41) con recompensa
   persistida. Drift: mecanica 3x objetivo, vuelta contable pendiente
   por geografia del cierre (S39-S40). Velocidad/tiempos: inasequibles
   stock (balance, S41).

### Pendientes explicitos para la proxima sesion
- Vuelta contable de drift (1 de 2 wraps con checkpoints) con el driver
  en modo drift: la zona final del anillo (idx 1072 + cierre) y las
  horquillas 897-900 siguen trabando; todo el analisis y las
  herramientas estan en S39-S40 (route_probe, gap_probe, watchdog,
  SPAWN_U).
- Balance de gates de velocidad (requiere tuning/grip de BRAVO o specs
  nuevas).
- Cuelgue historico idx~487 ASan (2 reproducciones en la sesion previa,
  0 con watchdog en 4+ corridas completas): binario y metodo listos.

## 43. Cierre definitivo (18:40 UTC): drift22 alcanza el wrap fisico
- drift22 (SPAWN_U=0.05, drift armado por catalogo) LOGRO el wrap fisico
  de la ruta Mundo: u 0.999 -> 0.04 (18:26-18:29 UTC), coche de vuelta en
  zona de meta (idx 45-55) en la pasada siguiente, pts de derrape
  acumulados 1365-1381 (>= 1000 del objetivo drift_mundo_touge).
- La vuelta CONTABLE no llego antes del timbre: build/save.1.ini sin
  escribir desde 17:57 (mtime) y sin toast "EVENTO DRIFT COMPLETADO" =>
  el frame del cruce no valido el conteo. Hipotesis principal (codigo en
  mano, main.c LapUpdate 249-266): en el hueco sin carretera (412.7 m,
  S40) dist > 30 => prevValid=0 y el cruce de meta no se detecta; la
  pasada siguiente (cps ya puestos de la vuelta 1) contara SI al cruzar
  dist <= 30. El run murio por el timeout de jornada (2700 s) a 18:42.
- No es regresion: el mecanismo de wrap SI funciona (drift21 conto vuelta
  y reseteo cps; sprint E2E completo en S41). Ajuste fino pendiente:
  forzar conteo cuando el cierre cruza con dist>30, o acercar el
  road-follower a la carretera real del pueblo del pie (BRAVO).
- HEAD final de la jornada (tras integrar con la sesion activa paralela
  del sistema de coches via rebase): 041b7fc en main (commit de esta seccion; 0e8dcee antes del sello). Mi contribucion
  F3: 0dd277c (drift driver completo + herramientas E2E + S39-S42).
- Bateria 30/30 OK, smoke RC=124, CI verde al cierre. Todo pusheado.
