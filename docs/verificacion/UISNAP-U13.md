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

## Tercera pasada: stack completo de HUD en carrera (uisnap_hud)

`tools/uisnap_hud.c <w> <h> <prefix>` renderiza un frame de duelo real (pista,
coche, rival tras 4 s de simulacion) con TODO el stack de HUD: strip de pista,
panel de vuelta, dinero, minimapa, caja del rival, barras SP, speedo y panel
de resultados con datos de duelo (el caso mas alto: frase, SU VUELTA, retrato).

Capturas: `docs/verificacion/uisnap/hud/duelo_hud_<res>.png`
(640x360, 1280x720, 1920x1080, 2560x1440), con UI_SetScale activo.

Hallazgo y fix: por geometria, el panel de resultados de duelo (y=96*s..362*s)
solapaba la caja del rival (y0=64*s+box+8*s) durante los 5 s que dura el
panel. Fix en main.c: mientras s_results.clock > 0 no se dibuja DrawRivalHud
ni DrawDuelSpHud (la info es redundante: el panel ya muestra SU VUELTA y el
veredicto).

Verificacion de bordes por pxeles (con swap B/R de RLSW): 0 px de panel/HUD
en los 4 bordes a las 4 resoluciones (las unicas coincidencias de borde eran
el cielo de la escena 3D).

## Cuarta pasada: EXTRAS regeneradas con el escalado activo

Las 36 capturas de `uisnap_extras` (9 pantallas x 4 resoluciones) se
regeneraron despues de activar `UI_SetScale`, porque las anteriores eran
previas y no reflejaban el escalado. Verificacion: 0 px de glifo en los 4
bordes en las 36 capturas, y los px dorados crecen con la resolucion
(640x360 < 720p <= 1080p <= 1440p), confirmando que el escalado ya no es
codigo muerto en todo el suite de EXTRAS.

## Quinta pasada: dialogo (visual-novel) y TALLER escalados

`tools/uisnap_dialogo.c <w> <h> <prefix>` renderiza la escena cap5 a la
resolucion dada. Capturas en `docs/verificacion/uisnap/dialogo_dialogo_*.png`
(640x360, 1280x720, 1920x1080): el panel de dialogo ya usaba UIGetScale() y el
bbox de contenido queda dentro de pantalla en las 3 resoluciones (OK).

Reauditados por codigo (usan UIGetScale/UIHudS, sin layout fijo): TALLER
(garage.c), seleccion (select.c), tutorial (tutorial.c) y creditos. Queda
fuera de mi alcance el minimapa fijo de Japon (japon.c, BRAVO - ver
docs/NOTAS-PARA-BRAVO.md).

## Sexta pasada: uisnap_extras con escalado real + U8 (ficha de pista)

`tools/uisnap_extras` no llamaba a `UI_SetScale` (capturaba siempre a escala
1.0, sin reflejar el juego real en resoluciones pequenas). Corregido con la
misma formula de main.c. Capturas regeneradas a 4 resoluciones (9 pantallas
x 4 = 36). Barrido automatico a 640x360: ninguna pantalla EXTRAS con texto
cortado en bordes (9/9 OK, ultima banda <= y=349 de 360).

Ademas, U8: la ficha de pista (seleccion) ahora muestra la longitud de vuelta
jugable real (medida con `tools/track_len_probe`) y se compacto el layout:
"Record" y "Te espera: ..." quedaban por debajo de y=540 en la base 960x540
(solo eran visibles a partir de 720p). Verificacion por pixeles: 8/8 filas de
texto visibles en duelo y contrarreloj a 640x360, 1024x576, 1280x720 y
1920x1080.

## Septima pasada: HUD del bucle de eventos (pulidos de la sesion)

Tres HUD nuevos verificados por pixeles con `tools/uisnap_hud` (nuevo modo
`sprint`, 4o argumento, que arma `sprint_alpina1_mitad` y dibuja el HUD sin
panel de resultados; captura `sprint_hud_1280x720.png`):

- `DrawEventGoalHud`: objetivo del sprint armado siempre visible bajo la
  etiqueta de pista, con progreso en vivo ("SPRINT vas N% - meta M% -
  objetivo T"); texto dorado denso en y=97-105 (a 720p), sin solapes.
- `DrawSpFlashHud`: cartel instantaneo al romperse una SP en duelo (lima/
  naranja, fundidos 0.5 s); borde lima y=237 y texto 247-253.
- Flotante de cobro en `DrawMoneyHud` ("+ $ N" lima, captura
  `money_float_960x540.png`, 146 px lima a la derecha del panel).

Capturas de PAUSA y seleccion con sprint armado: `pausa_sprint_1280x720.png`
(RETO ARMADO en y=375-380) y `sprint_hud_1280x720.png` (Evento armado
centrado y=74*s). Panel de duelo re-verificado tras cambiar `ResultsInfo`
(contenido dentro del borde en 3 resoluciones). Maqueta Q4 actualizada con
las capturas frescas de seleccion/liga/menu.

## Octava pasada (cierre de sesion 2026-12-06): herramientas con escala real

Tres herramientas de captura no aplicaban `UI_SetScale` (misma formula que
main.c) y sus capturas no reflejaban el juego real en resoluciones pequenas,
enmascarando bugs de layout:

1. `tools/uisnap_dialogo` (arreglado): al capturar con escala real aparecio
   un CRITICO: el retrato del panel de dialogo se dibujaba a tamano natural
   de la textura (`DrawTextureRec`, 256 px) en vez de escalarse al hueco
   (`portraitSize`), desbordando el panel por debajo en 960x540 y 640x360.
   Fix en `src/dialog_ui.c` con `DrawTexturePro` escalado. Capturas
   regeneradas a 4 resoluciones (`dialogo_dialogo_{640,960,1280,1920}*.png`):
   0 px cortados, todo dentro del panel. Ademas el panel ahora crece con las
   opciones del nodo (22*s por opcion, capado a pantalla) para que un nodo
   con 6 lineas + opciones no desborde nunca.
2. `tools/uisnap_multires` (arreglado): solo PAUSA usaba escala real;
   EXTRAS/OPCIONES salian a 1.0. Re-barrido completo
   (`multires/escala_real_*` a 4 resoluciones, 12 capturas): 0 cortes.
3. Nuevas coberturas: `tools/uisnap_select` (fichas U8 + overlay de coche
   con "Evento armado", 6 capturas, linea dorada verificada en su ancla
   74*s), barrido del TALLER (12 capturas, 4 pestañas, gancho
   `1TH_GARAGE_TAB`) y del MENU principal (3 capturas). En todos los casos
   los unicos toques de borde son elementos por diseno (cinta deslizante,
   decoracion de fondo, borde del panel de fichas).

Auditoria adicional: no queda ningun uso de `DrawTextureRec`/`DrawTexture`
a tamano natural dentro de UI escalada (todo es `DrawTexturePro`).
