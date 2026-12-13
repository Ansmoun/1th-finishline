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

## MVP definido por el administrador

"Una versión con carreras rápidas en la que me emocione: modificar mi coche,
elegir una pista y correr, con visuales hermosos mientras escucho mi música."

## 2026-12-13 — sesión BRAVO (jornada larga)

### Coordinación con ALFA (default aplicado)
- Issue #28 (coord- para-ALFA: flota 125, 10 coches rotados yaw180) sin
  respuesta al cierre. DEFAULT ANOTADO: se asume que ALFA no toca los slots
  108-124 (g_modelPaths/g_modelNames al final) ni los assets de los 10
  rotados (altezzalp, casini75, crowns170, i20, impreza06, kiri86, kiri94,
  s15aero, sialiasw, tiara83). Si ALFA los tocó, resolver en merge.

### Pipeline de coches (batch_pipeline.py)
- Las piezas de rueda recién cortadas (cluster) quedan protegidas del
  decimado (antes `sep` se calculaba antes del corte y las piezas se
  decimaban a fragmentos: caso soarerz30).
- Umbral de cluster de rueda 40 → 24 caras (stagea00: ruedas low-poly reales
  de ~33 caras por cluster).
- split_lr_wheels: detección geométrica adicional para pares izq+der
  fusionados sin nombre de rueda (ancho >80%, corto en longitud, alto de
  rueda 20-60%).
- split_dual_axles: pares del+tras de UN lado fusionados (prelude97,
  Cylinder_* sin nombre de rueda) se parten por el plano y=mitad y se
  nombran wheel_dual_* (mismo caso que r33gtr95/split_dualwheels).

### Flota (125)
- stagea00 y prelude97 recuperan 4 ruedas de motor (wheel_dump: batalla
  2.65/2.52 m, via ~1.45 m). wheeltest: 124/125 (solo soarerz30 sin ruedas
  de motor: sus ruedas van fusionadas en mallas de carroceria con nombres
  genericos y el corte por cluster produce fragmentos que no pasan el filtro
  geometrico del motor; el coche se ve bien, se acepta).
- soarerz30 regenerado con anclaje de capo (antes sin zona capo).

### VRM
- shake.anim invertia al personaje (quat de hips = Rx(-90) residual:
  cabeza bajo cadera, pies arriba). Fix: Rx(+90) por la izquierda en hips
  (tools/chars/fix_shake_variants.py, variante v1). vrm_anim_test: 8/8 clips
  OK (idle run jump joy talking thinking stretch shake).

### Orientación morro/cola (abierta)
- tools/cars/audit_lights.py: auditoría por posición z de materiales
  light_front/light_tail. Señal fiable solo en 7 coches con ambos tipos
  (todos OK salvo ambigüedad de etiquetas en az1/rx7h/rx7veil/rx7fd3s/
  rx7toon/evo5toon/chaserwb/casini75: las etiquetas del fuente no son
  de fiar; casini75 ya verificada por ruedas contradice la etiqueta).
  Verificación visual pendiente (analyze_image 403 toda la sesión).
- Sondas de orientación DESCARTADAS (3/3): (1) color por extremos
  (2/16 aciertos), (2) auto_yaw por brillo sobre GLB final (mixto
  6 vs 2 en calibración), (3) heurística del invernadero (posición y
  del techo al 12% de altura): falla calibración — soarer81 correcto
  da techo_frac +0.36 y stagea00 +0.05, mientras prelude00 (yaw180
  correcto) da -0.21; el habitáculo depende del tipo de coche (van,
  motor central) y no del morro. La orientación de los 16 coches del
  batch 7/8 sin verificación visual sigue BLOQUEADA hasta que
  analyze_image vuelva; renders en /tmp/renders/b78/.

### glb_alpha_binarize (guardarraíles del GLB, lecciones con evidencia)
- PROHIBIDO paletizar PNG (modo P + tRNS): stb decodifica, pero rlsw
  (render por software) hace SEGFAULT al subir la textura
  (wheel_dump 139 en ae86/evorally/celica; reproducible).
- PROHIBIDO desalinear byteOffset de bufferView: rmodels.c
  LOAD_ATTRIBUTE divide offset/sizeof(componente) con división
  entera; un offset no múltiplo de 4 se trunca y raylib lee vértices
  desplazados (bounding boxes basura, wheel_dump count=0) AUNQUE
  cgltf_accessor_read_float lee bien. compactar() alinea cada vista
  a 4 por esto.
- El dedupe de imágenes idénticas comparte bufferView y pone a 0 la
  longitud de la vista duplicada; compactar() recupera esos bytes.
  Cualquier reescritura del BIN debe terminar con
  buffers[0].byteLength == longitud del chunk BIN (si queda mayor,
  overread y SEGFAULT en carga).
- Peso: alto2 3266→2666 KB (texturas interior 1024→512 NEAREST, los
  reescalados con contenido plano encogen el PNG; LANCZOS los
  AGRANDA por gradientes). s2k_toon queda en 3039 KB (geometría
  domina: 341 mallas, texturas ya mínimas; sin raw local para
  re-exportar con menos tris — outlier preexistente <1.5% sobre la
  norma, pendiente).
- CI: los 3 pasos rojos de arrastre cerrados — glb_alfa_scan 0 GLBs
  fuera de umbral (37 GLB re-binarizados), wheeltest 125/125
  (allowlist soarerz30), vinyl_snap default evo9h_toon.
  vinyl_perf_test fallaba solo por binario local viejo (refería
  sr_y7.glb eliminado); con fuente actual (s15_toon) pasa.
