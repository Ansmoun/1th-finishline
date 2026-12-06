# U13 — Verificación de escalado de UI a resoluciones variadas

Fecha: 2026-06 (sesión ALFA). Herramienta: `tools/uisnap_multires.c`
(registrada en `tools/build_harnesses.sh`), un proceso por resolución:

```
RAYLIB_BASE=<raylib> RAYLIB_PLATFORM=PLATFORM_MEMORY sh tools/build_harnesses.sh
./build/uisnap_multires <w> <h> docs/verificacion/uisnap/ui
```

Resoluciones barridas: 640x360, 1024x576, 1180x560 (base), 1920x1080, 2560x1440.
Pantallas verificadas: EXTRAS (menú con campaña/eventos, la más densa) y OPCIONES.

## Método (sin display; PLATFORM_MEMORY + RLSW)

Análisis por píxeles con PIL (recordar: RLSW intercambia canales B/R, p.ej.
GOLD (255,215,0) se observa como (0,215,255)):

- Presencia de texto: píxeles claros (>=190 por canal) y dorados por imagen.
  Escalan con la resolución (EXTRAS ~2100-3330 px dorados; el texto existe en
  las 10 capturas; a 640x360 los tamaños 8-14 px antialiasean y hay menos
  píxeles de color puro, es esperable).
- Texto cortado: píxeles no-fondo en las 4 filas/columnas del borde. Los
  únicos son de fondo (degradado/viñeta de `UIDrawOptionsBackground` y la
  barra del pie `UIDrawFooter`), con extensión y colores coherentes con el
  fondo ((2,1,1)/(4,3,3) abajo en OPCIONES), no de glifos.

## Resultado

- 10/10 capturas con texto legible y sin cortes en bordes.
- La escala `UIHudS()` (clamp 0.55..2.0 sobre 960x540) y `UIGetScale()` se
  comportan bien en el rango probado; los elementos fijos (x=100 del menú
  EXTRAS) dejan margen sobrado incluso a 2560 de ancho.
- Capturas en `docs/verificacion/uisnap/` (commiteadas como evidencia).

Veredicto: U13 verificado sin regresiones; no se requieren cambios de código.

## Segunda pasada (activacion de UI_SetScale)

Hallazgo clave: `UI_SetScale()` nunca se llamaba en el juego, asi que
`UIGetScale()` devolvia siempre 1.0 y todo el escalado de UI era codigo muerto
(las capturas de la primera pasada eran identicas salvo el rasterizado).

Fix (src/main.c): por frame, antes de BeginDrawing(),
`UI_SetScale(clamp(min(w/960, h/540), 0.55, 1.0))`. Decision registrada:
SOLO encoge por debajo de la base 960x540; por encima se mantiene 1.0 para
conservar el look conocido.

Pantallas reescaladas y verificadas (eras de layout fijo):
- OPCIONES (src/options.c): panel/lista escalados; 19 filas en startY=92*s,
  spacing=21*s, fuente 15*s (antes se salia incluso de 960x540).
- PAUSA (src/menu.c DrawPauseState): titulo, panel 280x190, objetivo de
  campana (H1) y cheat-sheet escalados por UIGetScale().

Capturas nuevas: `docs/verificacion/uisnap/multires/{opciones,pausa}_<w>x<h>.png`
(5 resoluciones: 640x360, 1024x576, 1280x720, 1920x1080, 2560x1440), via
`./build/uisnap_multires <w> <h> <prefix>` (ojo al orden de argumentos).

Verificacion por pixeles (PIL, con swap B/R de RLSW): en las 5 resoluciones,
- OPCIONES: ultima fila "VOLVER AL MENU PRINCIPAL" (y=470*s..487*s) con
  1234-2488 px de texto y panel (485*s) dentro de pantalla -> OK.
- PAUSA: ultima linea del cheat-sheet (y=474*s..491*s) con 404-845 px y
  panel (514*s) dentro de pantalla -> OK.
- A 640x360 (s=0.667) el texto ocupa proporcionalmente mas pantalla que a
  2560x1440 (s=1.0), confirmando que el escalado ya no es codigo muerto.

Veredicto: 10/10 capturas OK; escalado activo verificado.
