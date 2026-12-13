# ENTREGA — INFRA — 2026-12-13 — VRM: JPEG habilitado + duplicados fuera + geometría decimada

Orden del admin (2026-12-13, permiso expreso sobre repo SOLO-LECTURA):
"Habilita la decodificación y borra los duplicados y además décima la
geometría comprobando que no se maldeforme". Regla de assets respetada:
sesión activa, 17 personajes ya en repo (ningún asset NUEVO añadido).

## 1. Decodificación JPEG habilitada (build.sh)

- `build.sh` recompila solo `rtextures.c` con `-DSUPPORT_FILEFORMAT_JPG=1`
  y sustituye el objeto en `libraylib.a` (idempotente).
- Trampa evitada: `RAYLIB_CONFIG_FLAGS` de make activa
  `-DEXTERNAL_CONFIG_FLAGS` y deja rtextures/rtext VACÍOS (link roto,
  verificado en el intento 1). Detalles: `ia-read/PATCH-raylib-jpeg.md`.
- Verificación: sonda `LoadImageFromMemory(".jpg")` → píxel (221,80,60)
  exacto; build 0 warnings; smoke 25 s exit 124.

## 2. Duplicados borrados

- 17 archivos `assets/characters_opt/*__lo6000.vrm` (53 MB) eliminados:
  `portrait.c` prefiere `__hq` y solo usaba lo6000 como fallback de
  existencia. Queda 1 archivo por personaje.

## 3. Geometría decimada (17 HQ) SIN maldeformación

- Tool: `tools/chars/vrm_optimize.py` (clustering atributo-consciente que
  protege costuras UV y materiales faciales; los prims que no caben en
  presupuesto sin cruzar costuras quedan SIN decimar).
- FIX de tool descubierto y corregido en la pasada: los índices decimados
  se escribían como accessor `type=VEC3` (glTF inválido: raylib lo tolera,
  Blender 5 no importa). Ahora `SCALAR` plano; 0 accessors inválidos en
  los 17 (sonda numérica).
- Resultado por archivo: huesos IDÉNTICOS 17/17 (98→98, 157→157...),
  tris 30–59k → 18–47k (−22/−47%, media −33%; el resto son prims
  faciales/pelo protegidos), texturas 512px JPEG q85 (opacas) / PNG
  (alpha+datos).
- Verificación numérica: `vrm_anim_test` 2/2 OK (devMax 0.00%),
  `vrm_bench` 17/17 cargan (0 errores), `data_check` TODO OK,
  `portrait_test` 0 fallos, build 0 warnings, smoke 25 s exit 124.
- Verificación visual (Blender Cycles, frontal, neutro): A/B ANTES/DESPUÉS
  de 3 personajes → dif media 2,5–2,9/255, p95 ≤ 10 (JPEG + decimado
  leve); análisis visual: caras con ojos y boca correctos, sin
  derretimiento ni artefactos. Lámina de los 17: sin defectos.
  Evidencia: cuartel
  `ordenes/1th-finishline/evidencia/vrm-decimados-2026-12-13/`
  (AB-comparativa.png + lamina-17-vrm-decimados.png).

## 4. Peso

- `assets/characters_opt/`: 121 MB → **50 MB** (−71 MB, −59%).
- Árbol total sin .git: 300 MB → **232 MB** (flota 46 coches + VRM single).
- Culpable del bulto anterior: la pasada JPEG→PNG de 443 texturas
  (`9cbc2f9`) que el fix de hoy vuelve a invertir.

## Pendiente / propuesto

- Los coches (`assets/cars`, 55 MB) tienen texturas PNG por la misma causa;
  con el decodificador habilitado, re-jpegizar con `reescala_texturas.py`
  ahorraría ~15–20 MB. Requiere la misma pasada de verificación: PROPUESTO,
  no ejecutado.
- `vrm_optimize.py` con presupuesto 6000 (niveau lo6000) disponible si el
  admin quiere recortar más (riesgo visual mayor en pelo/falda de cerca).
- HEAD final: eb521ec

## 5. Adenda: verificación ANIMADA de los VRM decimados (orden admin 2026-12-13)

- Capturas del modelo EJECUTANDO una animación, para descartar que el
  skinning del vértice-centroide (riesgo principal del decimado) rompa
  la pose en movimiento.
- Método: `vrm_viewer <vrm> --anim <clip> --snap <dir> --frametime f`
  (muestreo determinista a t = f·frameCount; ANTES y DESPUÉS usan
  exactamente los mismos frames). 3 personajes × 2 clips (idle, jump,
  deformación máxima en el apex) × 4 frames (t=0.0/0.25/0.5/0.75) ×
  2 versiones (ANTES = eb521ec, DESPUÉS = c8321b3) = 48 capturas.
- Personajes: 6346838305366110180 (el más decimado, 49k→37k tris),
  1483167862239011394 (59k→47k) y 1747537329115334711.
- Resultado numérico: dif media ANTES/DESPUÉS 0,24–0,99/255 y
  **p95 = 0** (95% de píxeles idénticos) en los 24 pares; máximos
  238–255 solo en bordes/antialiasing de contorno.
- Verificación visual (análisis de imagen de los 3 collages): la pose
  cambia entre frames (animación en reproducción), DESPUÉS coincide
  pose a pose con ANTES, sin derretimiento, joints rotos ni partes
  perdidas. 3/3 VERDE.
- Evidencia: cuartel
  `ordenes/1th-finishline/evidencia/vrm-anim-2026-12-13/`
  (AB-<id>-idle.png / AB-<id>-jump.png).
- HEAD final: c8321b3 (sin cambios de código; verificación pura).
