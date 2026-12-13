# PATCH-bitácora: visor VRM sin colores (JPEG en raylib)

## Síntoma
Los VRM (y coches con texturas JPEG) se veían gris plano in-game; Blender los mostraba bien.

## Causa raíz (verificada con sondas)
El raylib de referencia (fork con RLSW) **no decodifica JPEG**:

- `rtextures.c`: `#define STBI_NO_JPEG` — stb_image compilado sin decodificador JPEG.
- `config.h`: `SUPPORT_FILEFORMAT_JPG = 0`.
- `rmodels.c` enruta las imágenes glTF `image/jpeg` a `LoadImageFromMemory(".jpg")` →
  falla con "Data format not supported" → textura no creada → material con blanco/gris por defecto.

Los VRM de Sketchfab traen texturas JPEG; la pasada de optimización
(`vrm_shrink2.py` + `reescala_texturas.py`) mantuvo JPEG, así que el fallo afectaba
a todos los modelos con baseColor JPEG (characters_opt, cars, decor).

## Fix aplicado (en repo)
- `tools/chars/jpeg2png_glb.py` (nuevo): convierte JPEG→PNG dentro de GLB/VRM
  conservando gzip; `JPEG2PNG_FORCE=1` convierte aunque engorde. Ejecutado sobre
  `assets/` completo: **443 texturas convertidas, 0 JPEG restantes**.
- `tools/chars/vrm_shrink2.py` y `tools/cars/reescala_texturas.py`: política
  **PNG siempre** (no volver a generar JPEG).

Coste: `assets/` 253 → 281 MB (+28 MB). Verificado: glbprobe 55/55, render de
visor con color correcto (char R−B = +35 coincide con muestreo UV directo +34).

## Verificación numérica
- Sonda raylib (visor): R−B medio del personaje = +35.3; muestreo UV directo de la
  textura = +34 → color correcto.
- Blender post-fix: R−B medio render completo = +110…+122 (coincide con el per-mesh
  Body +121). El gris de láminas anteriores era pre-fix (texturas sin cargar).

## Fix definitivo (orden admin 2026-12-13): decodificacion habilitada

- `build.sh`: tras compilar raylib, recompila SOLO `rtextures.c` con
  `-DSUPPORT_FILEFORMAT_JPG=1` y sustituye el objeto dentro de
  `libraylib.a` (idempotente; tambien arregla libs ya compiladas sin JPEG).
- POR QUE no `RAYLIB_CONFIG_FLAGS` de make: activa `-DEXTERNAL_CONFIG_FLAGS`,
  que desactiva TODOS los defaults de `config.h` (incluidos los
  `SUPPORT_MODULE_*`) y deja rtextures.o/rtext.o VACIOS (link roto).
- Sonda: `LoadImageFromMemory(".jpg")` de un JPEG de prueba devuelve píxel
  (221,80,60) exacto; build 0 warnings; smoke 25 s exit 124.
- Consecuencia: `vrm_optimize.py` y `vrm_shrink2.py` vuelven a emitir JPEG
  q85 para texturas opacas (alpha y normal/metalRough siguen en PNG).

## Nota: 'Icosphere' fantasma en Blender
Al importar cualquier VRM (glTF con skin), el importador stock de Blender crea un
objeto `Icosphere` (42 verts, subdiv 2) como **forma de hueso** para la armadura
(`io_scene_gltf2/blender/imp/gltf2_blender_node.py:146`, función `armature_display`).
Va a una colección especial oculta (`hide_viewport`/`hide_render`) y **no forma parte
del asset**. Los scripts de sondas que iteran `bpy.data.objects` deben excluirlo.

## Opción futura (no requerida)
Soportar JPEG en raylib ahorraría ~28 MB: compilar el fork con
`SUPPORT_FILEFORMAT_JPG=1` y sin `STBI_NO_JPEG` (el flag solo ya probado es
insuficiente: falta la rama de decodificación en `rtextures.c` de este fork).
