# CHANGELOG — 1th-finishline

Formato: tipo de tarea + resumen. Ramas de trabajo IA: `vibe/alfa`.

## [0.5.0-alpha] — sesión de trabajo autónomo ALFA (día 3)

### CRÍTICOS
- H1: el parser de triggers de capítulos exigía 3 tokens y los triggers de 2 tokens (`vueltas N`, `dinero N`, `liga N`) parseaban con valor 0 → prólogo, cap2, cap3 y cap5 se AUTO-COMPLETABAN al arrancar; `ParseTrigger` soporta ambos formatos y `TriggerMet` rechaza valor 0. Test end-to-end `capitulos_test` (23 checks) valida la campaña completa prólogo→cap5.
- J4: sprint en pistas no-modelo nunca se disparaba (bloque tras el retorno) y las vueltas del Mundo eran inalcanzables (duelo de Rin y trigger cap1); ver MODOS y CALIDAD.

### PERSONAJES
- P4: PROPUESTA de elenco final (8 candidatos con roles y tabla de licencias en `docs/PROPUESTA-P4-ELESCO.md`) + hoja de contactos de los 21 VRMs (`docs/verificacion/retratos/contact_sheet.png`); diagnosticado bug de RLSW (pool de 128 texturas no reciclado al UnloadModel, solo headless).
- P5: clips de pose por datos en diálogos: la escena admite `anim = <clip>` (`assets/animations/*.anim`, p.ej. `thinking` en cap5, cap2 y cap4); talking prima mientras el texto se escribe; `dialog_check` valida que el clip exista.
- H6: ENTER en EXTRAS/HISTORIA repite la intro del último capítulo completado (recap), la del FINAL si la campaña acabó, o la intro general.

- P6: retrato del rival en el panel de resultados (precarga en ResetRace para evitar tirones).

### UI / HUD / PANTALLAS
- CRITICO (U13/P6): el retrato del panel de dialogo se dibujaba a tamano
  natural de la textura (DrawTextureRec) en vez de escalarse al hueco del
  panel: desbordaba el panel por debajo (y se cortaba con la pantalla) en
  toda resolucion con portraitSize < textura, incluida la base 960x540.
  Ahora DrawTexturePro escalado a portraitSize (src/dialog_ui.c); verificado
  por pixeles a 4 resoluciones (0 px cortados, contenido dentro del panel).
- Verificacion: `tools/uisnap_dialogo` ahora aplica la formula de escala de
  main.c (antes capturaba a escala 1.0 y enmascaraba el bug anterior).
- Verificacion: nuevo `tools/uisnap_select` (fichas U8 + overlay de coche con
  evento armado, 6 capturas multires sin cortes; la linea "Evento armado"
  aparece en las 3 resoluciones).
- A5 completo: sonido "atras" de UI al salir con ESC en menus, EXTRAS
  (liga/stats/eventos/codigo/creditos), OPCIONES, seleccion de
  pista/coche y dialogos (antes solo navegacion y confirmacion).
- Juice de gasto en el TALLER: la etiqueta de dinero anade un flotante
  "- $ N" naranja (o "+ $ N" lima) al variar el dinero (0.9 s, espejo del
  flotante del HUD de carrera); verificado con captura.
- Consejo al perder el duelo: el panel de resultados anade "Consejo: mejora el coche en el TALLER" en naranja bajo "SU VUELTA" (altura del panel +24*s); siguiente paso claro dentro del bucle de progresion.
- Feedback TXR en duelo (J3): cartel instantaneo al romperse una SP (lima/naranja, 3.5 s) via nuevo `DrawSpFlashHud`; antes el veredicto solo llegaba al completar la vuelta.
- Juice del cobro: "+ $ N" flotante en lima junto al HUD de dinero al ganar dinero (sube y se apaga en 1.4 s, cobros consecutivos se acumulan); verificado con captura.
- Sprint en el panel de resultados (U7/J4): muestra "+ $ N RECOMPENSA DEL EVENTO" y "OBJETIVO m:ss.hh - TU m:ss.hh" en lima/naranja en vez del desglose de pago de vuelta (que es 0 en sprint); la recompensa ya no vive solo en el toast de 4 s.
- Pulido del bucle: nuevo `DrawEventGoalHud` (hud.c) — el objetivo del evento armado (sprint) es visible durante TODA la carrera: "SPRINT vas N% - meta M% - objetivo m:ss.hh" con progreso en vivo hacia la meta (antes solo se veia en EXTRAS y en el toast de 4 s al cobrar). Panel anclado bajo la etiqueta de pista, sin solapes (verificado por pixeles con `tools/uisnap_hud ... sprint`).
- U8: la ficha de pista en selección muestra la LONGITUD DE VUELTA JUGABLE real ("Vuelta jugable: 6.35 km" Alpina 1, "3.77 km" Alpina 2, "touge ~400 m" Mundo, "46.4 km (ida y vuelta)" Akagi). Valores medidos con el nuevo `tools/track_len_probe` (construye cada pista y lee `TrackLapLength()`; la ruta de Akagi es un circuito cerrado de 46.4 km según roads.bin). Además, fix de layout: "Record" y "Te espera: ..." quedaban CORTADOS en 960x540 (caían en y=552/577); ficha compactada (miniatura 220 px, paso 20 px) para que las 8 filas entren en la base. Verificado por píxeles en 4 resoluciones, ambos modos (8/8 filas).
- U13: `tools/uisnap_extras` ahora aplica la misma fórmula de `UI_SetScale` que main.c (antes capturaba siempre a escala 1.0, sin reflejar el juego real en resoluciones pequeñas).
- U10: INGRESAR CODIGO en EXTRAS (tecla G): códigos data-driven (`assets/data/codigos.txt`), input A-Z/0-9, recompensa única persistida (`cod:<id>`), feedback verde/rojo; test permanente `codigos_test` (12 checks).
- U12+: el punto naranja del rival ya se dibuja también en el minimapa de Japón (mapeo `japon_meta.h`).
- U13 (2ª pasada): CRÍTICO — `UI_SetScale()` nunca se llamaba, todo el escalado de UI era código muerto; ahora por frame `UI_SetScale(clamp(min(w/960, h/540), 0.55, 1.0))` (solo encoge bajo la base 960x540). OPCIONES y PAUSA reescaladas (la lista de 19 filas se salía incluso de 960x540); capturas multires de OPCIONES/PAUSA verificadas por píxeles 10/10 (`docs/verificacion/UISNAP-U13.md`).
- U13: barrido de verificación a 5 resoluciones (640x360 → 2560x1440) con `tools/uisnap_multires.c`; sin cortes ni regresiones (`docs/verificacion/UISNAP-U13.md`).
- U11: nueva opción "Calidad de decorado" (BAJA/MEDIA/ALTA, persiste `decorq`, por defecto ALTA) lista para que BRAVO la consuma con `SaveGetOptionInt("decorq", 2)`.
- U7/P6: panel de resultados con `+X.XX` de delta contra el MEJOR tiempo y "SU VUELTA m:ss.hh" del rival en duelos; altura del panel dinámica (fix de desborde del contenido de duelo).
- H1/UX: PAUSA muestra el objetivo de campaña vigente (título del capítulo actual o "CAMPAÑA COMPLETADA").
- J4: sprint punto-a-punto como tipo de evento data-driven (`meta` en progreso 0..1, armado desde EXTRAS, termina en la meta con panel 'SPRINT COMPLETADO'); 2 eventos en datos.
- J4 CRITICO corregido: el bloque de sprint estaba tras el retorno de pistas no-modelo y el sprint de Akagi nunca se disparaba; movido antes del guard (`if (TrackIsJaponTrack()) return;`) y checkpoints exigidos solo en pistas modelo.
- J4: meta de sprint en cualquier tipo de pista: `EventosSprintMeta()` (indice de centerline en modelo/Mundo; caminata por la carretera cacheada en Japon con JaponRespawnNearest), marcador 3D (pilones dorados) y punto dorado en los 3 minimapas.
- J5: puntuacion de drift en vivo: el indicador DRIFT del HUD muestra los puntos pendientes creciendo y los retiene 1.5 s al cerrar la cadena.

### MODOS DE JUEGO
- J1: modo CONTRARRELOJ en selección de pista (tecla T, persistente): corre sin rival por el récord; sin rival activo no hay veredicto de duelo ni victoria de liga (anti-farmeo); panel de resultados etiqueta CONTRARRELOJ.
- H2: los eventos de ENTREGA exigen vuelta limpia (sin choques), no solo el tiempo.
- J2: posicion del duelo (1o/2o) en el panel del rival y en el pago (Economy_OnLapComplete con puesto real).
- J3: batalla estilo TXR - barras de SP duales en el HUD; el que va detras sangra; SP a 0 decide el veredicto (rendicion).
- J4: sprint punto-a-punto como tipo de evento data-driven (`meta` en progreso 0..1, armado desde EXTRAS, termina en la meta con panel 'SPRINT COMPLETADO'); 2 eventos en datos.
- J6 (v1): LIGA NOCTURNA en EXTRAS (L) - orden de rivales con pista, récord de cada pista junto al rival, victorias del duelo real persistidas, bolsa de campeon (+$3000 una vez); modulo `src/liga.c` + `liga_test` (7 checks).
- J6 (v2): la LIGA permite elegir rival con flechas (marcador `>`) y lanzar su duelo con ENTER desde la propia pantalla.
- H1/J6: nuevo disparador de capitulo `liga <N>` en capitulos.c; cap5 FINAL se dispara al vencer 4 rivales de la liga (antes por vueltas).
- CRITICO corregido: las vueltas en "Mundo (prototipo)" nunca se completaban (guard `TrackIsModelTrack()` excluye ese tipo); el duelo de Rin y el trigger del cap1 (record en Mundo) eran inalcanzables; ahora el Mundo usa `RaceProgressAny()`/`WorldProgressAt`; test permanente `worldprog_test` (monotonia y cierre de vuelta sobre la ruta).

### HISTORIA
- H3: PROPUESTA de guion completo (intro + cap1–cap5 con nuevas elecciones/flags y 2 finales; `docs/PROPUESTA-H3-GUION.md`); validador permanente `tools/dialogs/dialog_check.c` (6 escenas, 0 errores).
- H2: los eventos tipo "duelo" se completan con el duelo real (`EventosNotifyDuel`: paga + toast al ganar; `EventosNotifyLap` ya no los evalúa por tiempo estático).
- H2: 3 eventos sandbox nuevos — sprint de media vuelta en el Mundo ($500), sprint en la mitad nevada de Alpina 2 ($500) y crono completo de Akagi ($800); objetivos derivados de los tiempos de duelo vigentes, validados por `data_check`.

### AUDIO
- A3: costuras de loop de motor arregladas de verdad (de-click smoothstep de 128 muestras hacia la primera muestra en los 5 WAVs; medición RMS 11697 → 0) y saturación suave de pitch fuera de [0.45, 2.2].

### COCHE (aporte a BRAVO, en main.c)
- C4: colisión física jugador-rival: empujón mutuo con separación mínima 2.2 m y golpe amortiguado con cooldown de sonido.

### CALIDAD
- CRÍTICO corregido: heap-buffer-overflow leyendo WAVs estéreo de motor (`FillEngineWav` mezclaba índice de muestra y de frame); reescrito en unidades de frame. ASan del juego completo: 0 errores (antes abortaba a los ~28 s). Barrido ASan de harnesses (rival_snap x4 pistas, dialog_check, uisnap_options): limpio.
- EXTRAS: navegador de eventos con lanzamiento directo y pantalla de ESTADISTICAS real (dinero, slot, campaña, eventos, liga, codigos, records por pista).
- A1/A5: jingle de resultados (arpegio ascendente) al completar vuelta o sprint.
- dialog_check: detecta ids de nodo duplicados y nodos sin texto.
- UX INGRESAR CODIGO: BACKSPACE ya no cierra la pantalla (solo borra) y G es una letra del código (salida con ESC o G con buffer vacío).
- Verificación EXTRAS/SELECCION: `tools/uisnap_extras` barre 9 pantallas x 4 resoluciones (36 capturas verificadas por píxeles, `docs/verificacion/EXTRAS-SNAPS.md`); `japon_test` registrado en build_harnesses (pasa, 0 fallos).
- Q5: licencias de `assets/data` y `assets/dialogos` (trabajo propio, CC0).
- Q4: maqueta de página web al día (SP duels, liga, sprint, contrarreloj, códigos, drift); README con teclas de selección de pista y EXTRAS.
- H1/Q2: reparación automática de guardados contaminados por el bug de triggers (capítulos marcados hechos que su trigger monótono no justifica se invalidan en cadena; `dinero` no se verifica porque se gasta); +6 checks en `capitulos_test` (TODO OK).
- U9: el tutorial guía el bucle completo — nuevo paso TALLER (proximidad al POI, todas las pistas tienen uno junto a la salida) y cierre apuntando a EXTRAS (eventos/liga/códigos).
- U12/U7/Q6: el minimapa se oculta junto al HUD del duelista mientras el panel de resultados está en pantalla, y la caja del rival en Japón se coloca debajo del mapa fijo de 220 px (lo pisaba a 640x360).
- U2/J3 fix: las barras SP del duelo se dibujan debajo del panel de vuelta (antes tapaban las filas ULTIMA/MEJOR en todas las resoluciones).
- A5: sonidos de UI en los diálogos (navegación de opciones y confirmar/avanzar).
- U10: gamepad en los últimos puntos de menú con teclas crudas (logo, confirmación de salida, redeem de código, scroll de créditos usan los wrappers `IsMenu*`).
- U7/Q6: el HUD del duelista (caja de rival y barras SP) se oculta mientras el panel de resultados está en pantalla (se solapaban); nuevo harness `uisnap_hud` del stack completo de HUD en carrera a 4 resoluciones, sin cortes.
- Q6/Q1: validador `tools/data_check.c` de integridad referencial de `assets/data/*.txt` (triggers/intros de capítulos, tipos/pistas/objetivos de eventos, coches y frases de rivales, pistas de liga, pois, códigos); 0 avisos, registrado en build_harnesses.

### PROPUESTAS (pendientes de veredicto del admin)
- H4: economía balanceada — curva precios/pagos por capítulo, agujero de farmeo en contrarreloj (paga 1º siempre) y techo de drift $10.000/vuelta documentados (`docs/PROPUESTA-H4-ECONOMIA.md`).
- U1: fuente con identidad — 4 candidatas OFL renderizadas sobre texto real del juego y verificadas por cmap/píxeles; recomendada Chakra Petch Bold (`docs/PROPUESTA-U1-FUENTE.md`, capturas en `docs/verificacion/u1_fuentes/`).
- P2: estilo toon/cel-shading — mocks sobre frames reales de `rival_snap` (posterización 6/4 niveles + contorno Sobel, ~10% de píxeles de contorno medidos) y 3 fases de aplicación respetando el presupuesto Celeron 847 (`docs/PROPUESTA-P2-TOON.md`).
- ASan/UBSan del juego completo y harnesses de lógica: 0 errores.

## [0.4.0-alpha] — sesión de trabajo autónomo ALFA (día 2)

### PERSONAJES
- P1: variantes VRM optimizadas (21 × 2 LODs, 870k → 150k tris; regenerables con `tools/chars/vrm_optimize.py`).
- P5: diálogos con máquina de escribir y retratos idle/talking.
- P6: rivales con identidad (loader data-driven `rivales.txt`, frases de reto/victoria/derrota; nombres PROPUESTA).

### UI / PANTALLAS
- U4: telemetría real F1 (G-G, slip por eje, transferencia de carga, inputs).
- U11: opciones extendidas (volúmenes master/motor/efectos + música, FOV, brillo).
- U5: TALLER completo (`GAME_STATE_GARAGE`): pestañas rendimiento/carrocería/vinilos/rines, compra con dinero, stats instalado vs candidato, etapas aplicadas a la física.
- U6: menús con identidad: carretera nocturna pseudo-3D por código, iconos geométricos, transición de fundido.
- U8: selección de pista con miniaturas por fila y dificultad coloreada; selección de coche con barras de stats comparativas.
- U9: tutorial/onboarding en la primera carrera (5 pasos, persistente, saltable con T).
- U10: gamepad en menús y conducción.
- U12: minimapa/GPS general en carrera.

### HISTORIA
- H1+H6: sistema de capítulos data-driven (`assets/data/capitulos.txt`) con disparadores (record/dinero/vueltas), intros al completar y progreso persistente; escenas provisionales cap1–cap4.
- H2: eventos sandbox por datos (`assets/data/eventos.txt`): duelo, reto de tiempo, entrega; recompensa única con toast.
- H4: PROPUESTA de economía balanceada (`docs/ECONOMIA-PROPUESTA-H4.md`) — pendiente de aprobación.

### AUDIO
- A1: música procedural (loops menú/carrera, bus propio; PROPUESTA pendiente de aprobación).
- A4: ambiente por región (grillos/viento en touge, viento en montaña).
- A5: sonidos de UI (navegar, confirmar, atrás, cobrar).

### CALIDAD
- Q2: save robusto — 3 slots con meta, checksum FNV-1a con backup `.corrupt`, versionado, selector en OPCIONES, test permanente `save_q2_test`.

## [0.3.0-alpha] — sesión anterior ALFA

- U1 (fuente Rajdhani OFL, PROPUESTA), U2, U3, U4, U7, U13, P1, P5, P6, H6 parcial, A2/A3 parciales.

## [0.2.0-alpha] — primer bloque ALFA

- Smoke headless verde, U13 escalado, A2 revisión SFX, U3/U4 base.
