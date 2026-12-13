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
