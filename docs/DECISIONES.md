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

## MVP definido por el administrador

"Una versión con carreras rápidas en la que me emocione: modificar mi coche,
elegir una pista y correr, con visuales hermosos mientras escucho mi música."
