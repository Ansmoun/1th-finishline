# ORDEN ALFA — 2026-12-12 [B] (corrige y sustituye a la versión [A])

## Sesión: 7 horas 30 minutos de trabajo efectivo

SESIÓN ACTIVA. Reloj corriendo; la ÚNICA condición de parada es el reloj.
Commit + push cada 20 minutos como máximo (WIP vale, commits en español,
directo a `main`). Prohibido sleeps largos (proceso en background + poll
cada 5-15 s). Máximo 20 llamadas de análisis de imagen POR RESPUESTA; el
resto de verificación visual, numérica (numpy/PIL) o con los harness del
repo (`tools/uisnap_hud.c` es tu referencia de solapes). Sin secretos ni
recursos públicos jamás.

## Entorno: verificar ANTES DE EMPEZAR (sin esto NO se empieza)

`git pull --rebase`; raylib compilada; `build.sh PLATFORM_MEMORY` con
**0 warnings**; smoke 25 s (**exit 124**); batería de tests de CI
**verde**. Si no está verde, arreglar primero y reportarlo en la ENTREGA.

## Estado actual (HEAD `24e5612`) — LEER, NO REHACER

La versión [A] de esta orden pedía cosas QUE YA ESTÁN EN EL CÓDIGO
(verificado por la coordinadora leyendo `src/`). PROHIBIDO re-hacerlas:

- **Carrera rápida (F2)**: YA EXISTE. `src/menu.c:304` (menú principal),
  `src/select.c:200-300` (selección de pista con hora `KEY_Y`, clima
  `KEY_C`, tráfico `KEY_V`, todo persistido), cascada
  `GAME_STATE_EVENT_SETUP` → `src/qrsetup.c` (`QrConfirmTrack`,
  evento sintético `!free`).
- **Eventos jugables (F1)**: YA EXISTEN. `src/eventos.c` carga
  `assets/data/eventos.txt`, tablón, recompensa vía `SaveAddMoney`,
  persistencia `ev:<id>`, sprint armado, exclusión mutua (A2, #16 HECHO).
- **D1 tutorial reaparece**: YA ARREGLADO. Flag `tutorial_done` en
  `src/tutorial.c:54-68` + save atómico con `rename()` en
  `src/save.c:734` (causa raíz: crash entre remove y write perdía el
  save entero). `tutorial_test` en CI.
- **D2 indicador drift gigante**: YA ARREGLADO. Rediseñado a UNA línea
  abajo-centro sin caja, escala con `UIGetScale()` (`src/hud.c:460-537`).
- **A5 economía del drift**: YA HECHA. `s_driftPays = false` por defecto;
  los puntos solo se convierten en dinero en eventos de modo drift
  (`src/economy.c:14-47`). `drift_test` en CI.

Si al probar algo de esto encuentras un bug REAL y reproducible,
repórtalo y arréglalo como parte del hito que estés corriendo, pero tu
trabajo de hoy NO es re-implementar ninguna de estas cinco cosas.

## Orden operativa (hitos con criterio de aceptación medible)

### Hito 1 — Música con licencia limpia (documento aprobado ya existe)

Guía: `docs/PROPUESTA-MUSICA-JAPONESA-LIBRE.md` (portales verificados
vivos: Dova-Syndrome, H/Mix Glassism, Amacha; Maou Damashii dio 502 hoy,
reintentar). Bajar del sandbox NO sirve: la ingesta es tuya.

- Barrer los portales según el doc: eurobeat 150-180 BPM sin vocal
  (carreras) + city-pop/funk nocturno suave (menús, resultados).
- Auditar cada pieza ANTES de integrar: licencia declarada en su página
  (comercial/credito/reporte), duración, BPM, URL fuente, autor. Sin
  licencia legible → descartada.
- Ingesta según el doc (conversión, límites de peso) e integrar 4-6
  piezas al catálogo del selector persistente existente (A2, 6 géneros).
  **Defaults sin tocar**: la pieza ORIGINAL y el veredicto de las 9 de
  OpenGameArt siguen esperando al admin; tú solo AÑADES opciones.
- Entregar paquete de veredicto en `ia-read/`: lista de candidatas con
  datos (autor, licencia, BPM, duración, para qué momento del juego) +
  las 9 OGA pendientes, para que el admin decida defaults.

- **Aceptación**: (a) las piezas nuevas suenan por el selector
  persistente y sobreviven reinicio (opción guardada); (b)
  `assets/credits` (o el archivo de créditos vigente) actualizado con
  autor/fuente/licencia de CADA pieza; (c) paquete de veredicto en
  `ia-read/`; (d) regresiones de audio verdes y smoke sin crash.

### Hito 2 — Rivales legibles (C2, feedback #15 REABIERTO)

Reclamo del admin: "los rivales IA medio rotos, sin lógica
discernible". El duelo debe ENTENDERSE jugando. El ritmo por pista ya
existe en datos (`rivales.txt`): parte de ahí, no reinventes.

- Comportamiento legible: trazada clara del rival (no zigzag), frenada
  anticipada PERCIBIBLE, errores/aspirabilidad según nivel.
- Verificación en carrera completa: capturas/sondas de posición del
  rival en hitos conocidos de la trazada; que se vea siguiendo la
  ruta y perdiendo/ganando por causa legible (no teleports ni
  rubber-banding extremo).
- Si la lógica que necesitas tocar vive en `japon.c` (BRAVO), NO lo
  edits: propone interface en `include/*.h` o patch sugerido en la
  ENTREGA.

- **Aceptación**: (a) una carrera de duelo completa grabada en sondas
  muestra al rival en trazada con separación coherente por nivel;
  (b) `duelo_test`/regresiones de modos verdes; (c) tabla A/B del
  comportamiento antes/después (datos de sonda, no impresiones).

### Hito 3 — Decimador VRM listo para el admin (prep #14, P0 bloqueado)

El fix VRM está bloqueado porque los VRM originales están en la máquina
del admin; tu parte es que la herramienta esté lista y SANA cuando él
corra `tools/chars/vrm_optimize.py`. El decimador actual rompe UVs y
normales (por eso los modelos "explotan").

- Reescribir la decimación: preservar seams UV (no cruzar aristas
  UV-discontinuas), normales de vértice reproyectadas tras colapsar,
  pesos por hueso intactos (mismo esqueleto), y NUNCA tocar el
  material/textura.
- Harness de verificación numérica sobre una malla de prueba del repo:
  vértices/triángulos antes/después, costuras UV intactas (conteo de
  aristas UV-discontinuas constante), normales dentro de tolerancia,
  jerarquía de nodos idéntica.
- Documentar el uso en el INSTRUCCION-ADMIN-VRM (comando exacto que el
  admin correrá en su máquina + qué reporte debe pegarte de vuelta).

- **Aceptación**: (a) el harness pasa en CI sobre la malla de prueba
  con números (antes/después) en el log; (b) ningún VRM binario
  commiteado (REPO_PESO); (c) instrucción para el admin actualizada.

### Hito 4 (SOLO si el reloj lo permite) — Barrido de estabilidad

Recorrido de los flujos de TU territorio (EXTRAS → eventos, liga,
códigos; taller completo compra/monta; historia capítulo) buscando
crashes/estados imposibles; arreglar lo que aparezca con test que lo
fije. Sin features nuevas.

- **Aceptación**: lista de flujos probados (matriz flujo → resultado) +
  fixes con regresión cada uno.

## Reglas sagradas (territorio — actualizado al nuevo reparto)

- TUYOS: `hud.c`, `menu.c`, `garage.c`, `vinyl.c`, `save.c`,
  `economy.c`, `anim_vrm.c`, `dialog.c`, `capitulos.c`, `main.c`,
  `audio_sys.c`, `rival*.c` (movido a ALFA: BRAVO está 100% en assets),
  A-/H-/U-series.
- DE BRAVO (PROHIBIDO editar): TODO lo de assets y su pipeline
  (`model.c`, `model_vd.c`, `tuning.c`, `parts.c`, `japon.c`,
  `track*.c`, `decor.c`, `pois.c`, `route.c`, `car.c`, `camera.c`).
  Perillas que falten se piden como interface `include/*.h` + nota en
  la ENTREGA, o patch sugerido que la coordinadora pasa a BRAVO.
- No commitear assets binarios nuevos (REPO_PESO): lo visual lo trae
  BRAVO; la música pesada entra según los límites del doc de música.

## Cierre

`ia-read/ENTREGA-ALFA-2026-12-12.md` con: qué se hizo, criterios de
aceptación cumplidos (con números/AB), HEAD final, y cualquier petición
de interface a BRAVO. TODO pusheado. Sin entregable, la sesión cuenta
como fallida.
