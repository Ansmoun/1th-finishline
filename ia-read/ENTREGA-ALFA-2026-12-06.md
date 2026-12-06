# ENTREGA ALFA — 2026-12-06

Sesión de trabajo autónomo. Arranque 02:47 UTC, cierre programado 10:17 UTC
(7 h 30 min efectivos, base 1796525245 + 27000 s). Rama `vibe/alfa`,
commit+push cada <= 20 min. Condición única de parada: el reloj.

## Tareas hechas (sesión completa, commits `79ceb59`..HEAD)

**Bucle de eventos / sprint (U7, J4)**
1. **U8 — ficha de pista**: longitud de vuelta jugable real en las 4 tarjetas
   ("Vuelta jugable: 6.35 km / 3.77 km / touge ~400 m / 46.4 km (ida y vuelta)"),
   medida con el nuevo `tools/track_len_probe` (construye cada pista y lee
   `TrackLapLength()`; Akagi verificado analiticamente contra
   `assets/mundo_japon/roads.bin`: 5819 puntos, extremos a 19 m, circuito
   cerrado = ida y vuelta). `src/select.c`.
2. **Fix de layout crítico en la ficha**: "Record" y "Te espera: ..." caían
   por debajo de y=540 en la resolución base 960x540 (solo visibles a 720p+).
   Ficha compactada (miniatura 250→220, paso 25→20). Verificado por píxeles:
   8/8 filas visibles en 4 resoluciones, ambos modos.
3. **`DrawEventGoalHud` (src/hud.c)**: el objetivo del sprint armado es visible
   durante TODA la carrera — "SPRINT vas N% - meta M% - objetivo m:ss.hh" con
   progreso en vivo (`TrackProgressAt`/`WorldProgressAt`). Antes solo se veía
   en EXTRAS y en el toast de 4 s al cobrar.
4. **Continuidad del evento armado**: la selección de coche muestra
   "Evento armado: <desc>" (dorado) y confirmar otra pista lo desarma
   (`EventosDisarm`) — decisión: el reto armado es de una sola carrera.
5. **Panel de resultados de sprint**: muestra "+ $ N RECOMPENSA DEL EVENTO"
   (dorado) o "SIN RECOMPENSA - objetivo no batido" (naranja) + "OBJETIVO … -
   TU …" (lima/naranja) en lugar del desglose BASE/POS (que es 0 en sprint).
   `src/hud.c` `DrawResultsHud`, datos en `ResultsInfo` (include/hud.h).
6. **PAUSA recuerda el reto**: línea dorada "RETO ARMADO: <desc> - objetivo T"
   bajo el objetivo de campaña. `src/menu.c` `DrawPauseState`.

**Feedback y juice**
7. **J3 — aviso de SP rota (estilo TXR)**: cartel instantáneo 3.5 s al cruzar
   la SP a 0 ("¡SP DEL RIVAL ROTA! - aguanta hasta la meta" lima / naranja el
   propio), con fundidos 0.5 s. `DrawSpFlashHud` (src/hud.c) + disparo en el
   drenaje de SP de main.c.
8. **Flotante de cobro**: "+ $ N" lima junto al HUD de dinero al ganar dinero
   (sube 18 px, se apaga en 1.4 s; cobros consecutivos se acumulan).
   `DrawMoneyHud` (src/hud.c).
9. **Consejo al perder el duelo**: "Consejo: mejora el coche en el TALLER"
   (naranja) bajo "SU VUELTA"; panel crece +24*s. Verificado por píxeles
   (consejo filas 422-431, borde inferior 513 a 1280x720). `src/hud.c`.
10. **Juice de gasto en el TALLER**: la etiqueta de dinero añade flotante
    "- $ N" naranja / "+ $ N" lima al variar el dinero (0.9 s). Verificado
    (flash x1136-1183, etiqueta x1204-1255, sin solape). `src/garage.c`
    `DrawMoneyTag`.

**Herramientas de verificación**
11. `tools/uisnap_extras` ahora aplica la misma fórmula de `UI_SetScale` que
    main.c (antes capturaba a escala 1.0); 36 capturas regeneradas; barrido
    640x360 de EXTRAS 9/9 sin cortes.
12. `tools/uisnap_hud`: modo "sprint" (argv[4]) que arma
    `sprint_alpina1_mitad` y captura el HUD completo del bucle de evento.
13. `1TH_AUTOPLAY_SPRINT` (main.c): autoplay que arma un sprint para validar
    el bucle completo (ASan 75 s limpio). Nota shell: usar `env 1TH_...=1`
    (los nombres de variable no pueden empezar por dígito en sh).
14. **Barrido de SELECCION** (nuevo `tools/uisnap_select.c`): fichas U8 y
    overlay de coche con evento armado a 3 resoluciones (6 capturas) sin
    cortes nuevos; linea "Evento armado" verificada en su ancla 74*s.
15. **Barrido del TALLER** (nuevo, esta parte final): 12 capturas
    (3 resoluciones x 4 pestañas) sin texto cortado en bordes; gancho de
    verificación `1TH_GARAGE_TAB` en `src/garage.c` (patrón `1TH_*`).
16. Refresco de capturas viejas de la maqueta Q4 (la ficha de selección no
    llevaba la línea dorada de U8).

## Verificación de cierre

- Build limpio (`RAYLIB_BASE=… RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`).
- Smoke headless 25 s: exit 124 ✓.
- ASan/UBSan autoplay 75 s: exit 124, 0 errores ✓.
- Tests lógicos 9/9 "TODO OK": save, save_q2, economy, world, worldprog,
  japon, liga, codigos, capitulos ✓.
- Multires 12/12 de la sesión anterior sin regresiones; barridos nuevos de
  EXTRAS (9/9 a 640x360) y TALLER (12/12).

**Critico de ultima hora (U13/P6)**
17. **Retrato del dialogo desbordaba el panel**: se dibujaba a tamano natural
    de la textura (DrawTextureRec, 256 px) en vez de escalarse al hueco
    (`portraitSize`): en 960x540 y 640x360 el retrato salia del panel por
    debajo y se cortaba con el borde de la pantalla. Fix con DrawTexturePro
    escalado (`src/dialog_ui.c`, `DrawDialogState`). Descubierto al arreglar
    `tools/uisnap_dialogo` (no aplicaba `UI_SetScale`, capturas irreales que
    enmascaraban el bug). Verificado por pixeles a 4 resoluciones: 0 px
    cortados, contenido dentro del panel.

18. **Panel de dialogo anti-desborde (preventivo)**: el panel ahora crece
    con las opciones del nodo (22*s por opcion, capado a pantalla); antes un
    nodo con 6 lineas + opciones habria dibujado las opciones fuera del
    panel. Sin cambio visual en el nodo inicial (verificado a 3 res).

19. **uisnap_multires con escala real**: solo PAUSA aplicaba UI_SetScale;
    EXTRAS/OPCIONES salian a escala 1.0. Arreglado y re-barrido
    (12 capturas escala_real_* a 4 resoluciones): 0 cortes.

20. **Menu principal barrido** (640/960/1280, capturas
    menu_principal_*.png): sin cortes de texto; toques de borde = cinta
    deslizante y decoracion (por diseno).

21. **A5 completo**: sonido "atras" en todos los cierres con ESC/BACKSPACE
    (menu, EXTRAS y subpantallas, OPCIONES, seleccion pista/coche, dialogos)
    y confirmacion al saltar el logo. Build+smoke+ASan verdes. El tutorial tambien suena: confirmacion al
    completar cada paso y cobro al acabarlo (src/tutorial.c, helper StepTo). 22. **Frase del menu a prueba de datos**: la caja de frase recorta el
    texto al ancho de pantalla (frases.txt es editable; antes una frase
    larga desbordaria). Captura del menu regenerada sin cambios visuales. 23. **Tiempo dorado con record**: el tiempo del panel de resultados se
    tine de dorado cuando hay NUEVO RECORD (parpadeo del cartel ya existia).
    Verificado por pixeles (duelo_record_1280x720.png).
    Tambien el TALLER suena "atras" al salir (src/garage.c).

## Verificacion de la maqueta Q4 (fin de sesion)

Las 4 capturas que usa `docs/web/maqueta.html` (icono, duelo_hud_1280x720,
extras_liga/menu/select_duelo a 1280x720) son frescas de hoy y la ficha de
seleccion muestra la linea dorada de U8 (1124 px dorados) — la maqueta esta
al dia, sin regeneraciones pendientes. Descarte: barrido del HUD en Japon a
baja resolucion depende del minimapa pintado de BRAVO (japon_debug.c,
MapReady() = false en headless no dibuja), no verificable de forma fiable
sin tocar archivos prohibidos.

## Estado final de validacion (cierre)

- Build limpio, smoke 25 s exit 124.
- ASan/UBSan autoplay 75 s: 0 errores (ultima ejecucion tras TODOS los
  cambios de la sesion).
- Tests 9/9 TODO OK + data_check + dialog_check OK.
- capitulos_test / save_q2_test / economy_test re-ejecutados bajo
  ASan/UBSan: 0 errores.
- working tree limpio; todo commiteado y pusheado a origin/vibe/alfa.

## Medias tareas

Ninguna abierta: el consejo de derrota (tarea a medias al cortarse la parte
anterior) quedó terminado y verificado en esta parte final (commit `7bdbd57`,
`src/hud.c` `DrawResultsHud`, bloque `dueloPerdido`).

## PROPUESTAS pendientes de veredicto del administrador

- **P2** toon shading: `docs/PROPUESTA-P2-TOON.md` (+ `docs/P2-TOON-PROPUESTA.md`).
- **U1** tipografía (Rajdhani, OFL): `docs/PROPUESTA-U1-FUENTE.md`.
- **P4** elenco final (8 candidatos + licencias): `docs/PROPUESTA-P4-ELESCO.md`.
- **H3** guion: `docs/PROPUESTA-H3-GUION.md`.
- **H4** economía balanceada: `docs/ECONOMIA-PROPUESTA-H4.md`.
- **A1** música procedural (bus propio): pendiente de aprobación (CHANGELOG).

## Decisiones tomadas sin veredicto (documentadas, revertibles)

1. **Longitudes de vuelta hardcodeadas** en la ficha (valores de sonda sobre
   assets deterministas) en vez de construir las 4 pistas en el menú.
2. **Akagi = 46.4 km "(ida y vuelta)"**: la ruta es un circuito cerrado según
   roads.bin; se etiqueta así para no prometer un punto a punto.
3. **Evento armado = carrera única**: se desarma al confirmar otra pista.
4. **Ficha compactada** para que las 8 filas quepan en 960x540 (base).
5. **Gancho `1TH_GARAGE_TAB`** en garage.c para verificación headless (mismo
   patrón que `1TH_AUTOPLAY` en main.c).
6. **Consejo de derrota único y estático** ("mejora el coche en el TALLER"):
   no adapta texto al dinero del jugador para no acoplar hud.c a precios.

## Primera tarea recomendada de la sesión siguiente

1. Verificar las capturas de la maqueta Q4 (icono/branding) tras los cambios
   de UI de esta sesion (regenerar las copiadas en su momento si el admin
   las usa para decidir).
2. Si hay veredictos del admin sobre las PROPUESTAS: ejecutar el que toque
   (P2 toon F1 o U1 fuente son los de mayor impacto visual).
3. Continuar pulido Q6 según `docs/verificacion/CHECKLIST-Q6.md`
   (quedan items de playtest manual HUMANO).
