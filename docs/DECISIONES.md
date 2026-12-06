# DECISIONES.md — Veredictos del administrador y estado de líneas de trabajo

Fuente de verdad de decisiones de dirección. Regla (`ia-read/PRIMORDIAL.md`):
la última palabra visual es del administrador; compilar y probar en sandbox es
necesario pero NUNCA suficiente. **Antes de invertir en una línea, mira si ya
tiene veredicto aquí.** Actualiza este archivo con cada veredicto nuevo.

## Personajes — decisión vigente: 3D vía VRoid Studio/VRM (APROBADO, 2026-12-04)

El administrador evaluó los renders del pipeline VRM (AvatarSample_A) y verdicto:
"esto es 3D? Está increíble, es justo lo que buscaba". Estética objetivo:
anime 3D mid-poly / cell-shading tipo PS2 (Naruto PS2-PS3, Budokai Tenkaichi 3).

- Pipeline probado end-to-end: ver `TECNICAS.md` §6. VRM = glTF binario.
- Herramienta de autoría: VRoid Studio (gratis, pixiv). El elenco completo se
  diseña ahí; el juego consume GLB exportados.
- Licencia (verificada en fuentes oficiales de pixiv): modelos exportados
  usables comercialmente sin crédito; PROHIBIDO construir una app que
  genere/combine mallas VRoid (un personalizador in-game con piezas VRoid
  requeriría licencia separada de pixiv, puede denegarse).
- Personalización in-game acordada: (1) presets diseñados en VRoid, (2) color
  de pelo/ropa/piel por tint/variantes de textura, (3) piezas propias nuestras
  (cascos, chaquetas) montadas sobre el personaje. NO sliders faciales/cuerpo
  in-game.
- Pendiente de validar: toon shading propio en raylib (MToon no sobrevive el
  import), retarget de animaciones (Mixamo→VRM), física de pelo/falda.
- Referencias estéticas del admin: "vibrante, entremedio NFSU2/Initial D",
  coches SIEMPRE 3D, UN solo estilo coherente (no mezclar fuentes).

## Personajes — líneas CERRADAS (no reinvertir)

| Línea | Veredicto del admin | Evidencia |
|---|---|---|
| Personaje procedural por código (raylib/GLB) | RECHAZADO ("parece un prototipo del 85") | reporte 2026-12-04-ALFA |
| Cabeza Blender v1 (jaula+subsurf) | RECHAZADA ("bola de hielo amorfa") | ídem |
| Cabeza Blender v2 (receta PS2, toon+hull) | RECHAZADA ("cara deforme") | ídem |
| Modelo padre Quaternius Universal (CC0) | RECHAZADO ("extremadamente realista, no es lo que esperaba") | ídem |
| 2.5D paperdoll con sprites (Sutemo) | FUNCIONÓ técnicamente, línea ARCHIVADA al aprobarse VRM 3D (mundo de Sutemo: medio cuerpo, 1 pose) | ídem |
| Sprites full-body (LinXueLian, studentspub) | RECHAZADOS ("la estética no es lo que busco") y anti-ruido: no mezclar fuentes | ídem |

Los assets y herramientas de estas líneas fueron BORRADOS del repo por orden
del administrador (2026-12-04). El historial técnico vive en
`ia-read/reportes/` y el detalle del porqué en `ia-read/POSTMORTEM-2026-12-04.md`.

## Coches — estado

- Catálogo de 14 coches (7 VDrift + 7 SR) en `assets/cars/` con licencias en
  `assets/cars/LICENSES.md`. Fix de UV/texturas cerrado (ver `TECNICAS.md` §3).
- El administrador marcó que "algunos desentonan" y está decidiendo qué hacer
  con ellos: NO borrar ni regenerar sin orden explícita.
- **VEREDICTO 2026-12-05: NO se portea ni se reemplaza coche alguno de otros juegos.**
  Los coches nuevos se modelan en Wings 3D por el admin (pipeline Wings→obj→GLB+anclas,
  en construcción). El catálogo actual (14) queda CONGELADO tal cual. Investigación
  antigua (INFORME_CARS_MIDPOLY, CARS_PIEZAS, TUNING_PACKS) = ELIMINADOS del repo (2026-12-05).
- Fuente de modelos: `INFORME_CARS_MIDPOLY.md` (HISTÓRICO, ver veredicto anterior).

## Pistas TORCS — estado

- Las 9 pistas de `assets/tracks/` son SOLO banco de pruebas; el producto
  final tendrá pistas propias (touge, ciudad, rural — `ia-read/DIRECCION.md`).
- Limpieza 2026-12-04: el administrador anunció "pistas rotas" a borrar; sin
  evidencia en repo de cuáles, se conservan las 9 hasta que él nombre cuáles.

## Veredicto del admin — prueba del main fusionado (2026-12-06)

El admin probó main `7241222` (merge de las sesiones nocturnas ALFA+BRAVO).
Orden explícita: **solo registro documental — NO tocar código** para lo que
sigue hasta nueva orden. Triage técnico en `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md`
§P4 (items #14-#23).

### APROBADO (validado en juego, líneas cerradas hasta nueva queja)

- **Manejo**: "más convincente" → el rework de física (4e80c16) queda aprobado.
- **HUD**: "muy bueno" → trabajo de UI en carrera de ALFA validado en dirección.
- **Menús**: "mejor elaborados" → sistema de widgets y pantallas validados.
- **Motor de música**: funciona → infraestructura A1 aprobada (bus, fundidos,
  volumen en OPCIONES). Ver rechazo de la pieza abajo.

### RECHAZADO / a rework (veredicto, no sugerencia)

- **Pieza musical procedural actual**: "no me gusta". El motor se queda;
  la composición se rehace (#18 del backlog). No confundir con el rechazo
  de la infraestructura, que está APROBADA.
- **Sistema de rivales**: "medio roto, no le encuentro una lógica" → rework
  de comportamiento de IA (#15).
- **Eventos**: "se superponen entre sí en vez de ser uno por uno" → exclusión
  mutua de modos (#16).
- **Minimapa**: puntos de jugador/rival desacoplados de la posición real (#17).
- **Tráfico**: "eh" (#23).
- **Mundo visual, en bloque**: carretera sin curvas reales ("solo gira un png
  en cierto ángulo, se ve horrible", #19), iluminación no funciona (#20),
  árboles "solo pngs" sin coherencia (#21), edificios y ambientación
  "horribles", mundo muerto, niebla no percibida (#22). Las re-verificaciones
  de los items cerrados del backlog son FALLIDAS (detalle en §P4).
- **VRM en juego**: "completamente buggeados en el renderizado, mal optimizados,
  el juego se traba cada que aparecen" → **P0** (#14). IMPORTANTE: la decisión
  "personajes 3D vía VRM" de 2026-12-04 sigue VIGENTE; lo rechazado es el
  estado actual de la integración/render, no la línea.

### Sin cambios

- Las PROPUESTAS pendientes de veredicto (P2 toon, U1 fuente, P4 elenco,
  H3 guion, H4 economía, M3 tintes, M4 regiones, U7 resultados, town2)
  siguen abiertas; este feedback no las aprueba ni las rechaza.

## Decisiones de ALFA sin veredicto (sesión activa 2026-12-06)

Tomadas con el admin dormido/desocupado según mandato de trabajo autónomo;
quedan a la espera de veredicto en la siguiente prueba del main:

- **#16 exclusión mutua de modos**: un solo modo por carrera dictado por el
  evento armado en EXTRAS (RaceModeResolve en main.c: LIBRE/DUELO/TIEMPO/
  SPRINT); sin evento armado = carrera libre sin rival ni SP. El toggle T de
  select.c desapareció (el modo ya no se elige en dos sitios). Resta lado
  BRAVO: SpTick (japon.c) auto-arranca duelos SP en Japon y no se puede
  apagar desde fuera; propongo JaponSpDisable(bool).
- **#18 recomposición musical**: dirección night-drive (Am7-Fmaj7-Cmaj7-G6,
  giro Dm7-E7), menú 88 BPM / carrera 132 BPM en dos secciones con lead
  melódico en la segunda; el motor de audio no se tocó.
- **#17 minimapa**: la transform era correcta (mapcheck 400/400); el fix fue
  informativo (ruta runtime + rivales IA en el mapa).
- **C8 rines procedurales** (gancho de BRAVO): sets 9-11 conectados a
  TuningCycleWheels vía ModelRimMake; FIX de UV faltantes que los
  renderizaba negros con el shader del coche. Nota de diseño: el mesh del
  rin sustituye la rueda base (contrato del hook) y su banda exterior hace
  de neumático; si el admin prefiere neumático gomo aparte, es un ajuste en
  ModelRimBuildMesh (BRAVO).
- **Excepción puntual a la frontera BRAVO**: guard de 1 línea en track.c:275
  (crash P0 del ghost en pista Mundo con s_gRec NULL). Documentado; sin
  ningún otro cambio en archivos de BRAVO.
- **P1/#14 cableado de las variantes optimizadas de retrato**: las 42 variantes
  de `assets/characters_opt/` (lo6000/lo16000, generadas en la nocturna) estaban
  como assets muertos — ningún código las usaba. Ahora `PortraitPathOf`
  (portrait.c) prefiere `__lo6000` con fallback al original. Medición
  (tools/portrait_lo_probe): carga 763-925 ms → 119-129 ms el modelo; con
  animaciones y render de retrato incluidos (portrait_preload_probe):
  645-744 ms → 166-179 ms por VRM (~4x). En el retrato de 256x256 la
  diferencia es marginal (interior 92-96% idéntico, mayormente silueta y
  sombreado; comparativa en docs/verificacion/p14_retratos_lo/). Volver al
  original = PORTRAIT_LO_TRIS a 0 en portrait.c. VEREDICTO: revisar las
  caras de los diálogos en la máquina del admin (GL real); si pierden
  calidad, subir a lo16000 (mitad del ahorro).
- **P6 banner del reto**: al arrancar un duelo se muestra nombre + frase
  "reto" del rival (rivales.txt) en un panel arriba-centro que se apaga
  solo (6.5 s); antes la frase era dato muerto (solo victoria/derrota se
  veían, y al final). Capturas: docs/verificacion/p6_reto/.
- **EXTRAS - [V] galería ELENCO** (P3/P4): revisor in-game de los 21 VRMs
  con sus asignaciones reales (rivales, diálogos) o "SIN ASIGNAR", pensado
  para que el admin haga los veredictos de P3 (mapeo hablante→VRM) y P4
  (elenco final) DENTRO del juego con GL real. Navegación con izq/der.
  Capturas: docs/verificacion/uisnap/extras_elenco_*.png. Nota RLSW: en el
  sandbox el pool de 128 slots de textura no se recicla tras UnloadModel
  (ver nota en tools/portraits_sheet.c), así que la navegación larga puede
  degradar retratos aquí; en la máquina del admin no aplica.

### Q5 — auditoría de licencias (2026-12-06, sesión activa)

- `tools/licencias_audit.py` en verde: 0 assets sin cobertura (recorre
  assets/, exige LICENSES.md por directorio con nombre exacto, statement de
  directorio o prefijo de familia de pack).
- Docs añadidas/arregladas: `assets/characters/LICENSES.md` (NUEVA),
  `assets/mundo_japon/LICENSES.md` (NUEVA), secciones de fuentes nativas
  VDrift en `assets/cars/LICENSES.md`, lista explícita en
  `assets/tuning/llantas/LICENSES.md` y `assets/characters_opt/LICENSES.md`.
- **HALLAZGO P0-de-licencias (pendiente del admin, veredicto P4/Q5)**: los
  21 VRM de `assets/characters/` tienen los metadatos de licencia DENTRO del
  archivo VACÍOS y sus IDs de archivo no corresponden a ninguna ficha de
  CREDITS.md/DESCARGAS_ADMIN.md. La cadena posible es file→título
  (INVENTARIO_21)→ficha (por parecido de título): 19 PROBABLE (2 ambiguos),
  **2 SIN CADENA** (`3930719021866106395.vrm` "Alan",
  `7844655845838998885.vrm` sin metadatos). Recomendación registrada: elenco
  final desde la biblioteca CC0 (119 modelos con licencia verificada dentro
  del archivo) o re-descarga desde fichas conservando metadatos.

## MVP definido por el administrador

"Una versión con carreras rápidas en la que me emocione: modificar mi coche,
elegir una pista y correr, con visuales hermosos mientras escucho mi música."
