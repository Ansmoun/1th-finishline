# Q6 — Playtest estructurado (lista de verificación para el admin)

Preparada por ALFA (2026-12-06). Objetivo: validar el BUCLE COMPLETO y los
6 criterios de §1 del PLAN-PRODUCTO en una sesión manual. Los ítems [NUEVO]
cambió o se añadió en la sesión día 3. Marcar OK/FALLO + nota.

## 0. Preparación

- [ ] Borrar `save.ini` (empezar campaña limpia) o usar un slot libre desde OPCIONES.
- [ ] Build fresco: `RAYLIB_BASE=<ruta> bash build.sh` + smoke 25 s (exit 124).

## 1. Primer arranque y prólogo

- [ ] [NUEVO] El prólogo NO se auto-completa al arrancar (fix crítico de
      triggers): CAMPANA 0/6 en EXTRAS y sigue en "prologo".
- [ ] Intro del prólogo se lanza tras completar la primera vuelta (no antes).
- [ ] El tutorial de primera carrera (5 pasos) aparece y es saltable con T.

## 2. Bucle completo (criterio 1)

- [ ] EXTRAS → EVENTOS SANDBOX: cada evento muestra etiqueta de color
      ([DUELO] salmón, [CRONO] azul, [ENTREGA] naranja, [SPRINT] dorado),
      pista y objetivo en m:ss.hh.
- [ ] Correr un CRONO: se paga al bajar el objetivo (toast + $).
- [ ] [NUEVO] Correr la ENTREGA con un choque: NO se paga; sin choques: se paga.
- [ ] Cobrar → GARAGE: comprar una etapa de motor y una llanta; stats
      antes/después visibles.
- [ ] Cap2 se dispara con $2500 (no antes).

## 3. Modos de carrera

- [ ] [NUEVO] SELECCION DE PISTA: [T] alterna MODO: DUELO/CONTRARRELOJ y
      persiste tras reiniciar el juego.
- [ ] [NUEVO] CONTRARRELOJ: sin rival en pista ni barras de SP ni panel
      1º/2º; resultados dicen "CONTRARRELOJ - a por el record".
- [ ] [NUEVO] CONTRARRELOJ en una pista con rival (p.ej. Mundo): al ganar
      la vuelta NO cuenta como victoria de liga ni completa duelos.
- [ ] [NUEVO] DUELO: barras de SP duales; el que va detrás sangra; SP a 0
      decide el veredicto; panel muestra 1º/2º y el pago sigue el puesto.
- [ ] Drift: el indicador DRIFT muestra puntos en vivo y los retiene ~1.5 s.
- [ ] SPRINT: desde EXTRAS, corre hasta la meta (pilones dorados + punto
      dorado en minimapa) y muestra "SPRINT COMPLETADO".

## 4. Liga nocturna y códigos

- [ ] [NUEVO] EXTRAS → LIGA NOCTURNA: 4 rivales con su pista y el récord
      actual de cada pista; estados [VENCIDO]/[PENDIENTE].
- [ ] Vencer los 4 duelos: bolsa de campeón +$3000 (una sola vez) y cap5
      FINAL se dispara.
- [ ] [NUEVO] INGRESAR CODIGO: escribir TOUGE2026 → +$500 una vez (verde);
      un código inventado → mensaje rojo; BACKSPACE borra sin cerrar;
      la letra G se puede escribir.

## 5. Historia y personajes

- [ ] EXTRAS → HISTORIA/CAMPANA [ENTER]: repite la intro del último
      capítulo completado (recap).
- [ ] cap2/cap4: el retrato hace pose "thinking" durante la escena.
- [ ] Resultados: el panel muestra el retrato del rival sin tirones.
- [ ] ESTADISTICAS: dinero, campaña, eventos, liga, códigos y records
      por pista coinciden con lo jugado.

## 6. Audio

- [ ] Jingle de resultados al completar vuelta/sprint.
- [ ] Motor sin costuras audibles en las 5 marchas; música de menú y
      carrera en sus buses; volúmenes separados en OPCIONES.

## 7. UI a cualquier resolución (criterio 6)

- [ ] Ventana a 640x360 y 2560x1440: sin texto cortado en menús, EXTRAS,
      liga, códigos, eventos ni selección de pista (referencia:
      docs/verificacion/EXTRAS-SNAPS.md, 36 capturas).

## 8. Save y robustez (Q2)

- [ ] Cambiar de slot en OPCIONES conserva dinero/campaña por slot.
- [ ] Matar el proceso a mitad de carrera: al reabrir, el autosave (10 s)
      perdió como mucho la última vuelta.

## 9. Anadido en la sesion del 06-12 (tramo tarde)

- [ ] [NUEVO] Tutorial (6 pasos): tras el nitro guia hasta el TALLER (baliza
      + ENTER) y cierra apuntando a EXTRAS; saltable con T.
- [ ] [NUEVO] En duelo, al salir el panel de resultados NO se ve la caja del
      rival ni el minimapa detras del panel (5 s).
- [ ] [NUEVO] Barras de SP debajo del panel de vuelta (no tapan ULTIMA/MEJOR).
- [ ] [NUEVO] En Japon, la caja del rival queda debajo del minimapa fijo.
- [ ] [NUEVO] Sonido de navegacion/confirmacion tambien en los DIALOGOS
      (opciones 1/2 con flechas y ENTER).
- [ ] [NUEVO] Reparacion de save: si un save viejo tiene capitulos marcados
      en falso, al arrancar EXTRAS muestra la campana coherente (0/6 o los
      legitimos).
- [ ] [NUEVO] 3 eventos nuevos: sprint mitad del Mundo ($500), sprint mitad
      de Alpina 2 nevada ($500), crono completo de Akagi ($800) — objetivos
      alcanzables (veredicto del admin tras probarlos).
- [ ] [NUEVO] Gamepad navega logo, menu principal, pausa, confirmacion de
      salida, redeem de codigo y scroll de creditos.
- [ ] [NUEVO] Con un sprint armado, el HUD muestra durante toda la carrera
      "SPRINT vas N% - meta M% - objetivo T" con progreso en vivo (captura
      docs/verificacion/uisnap/sprint_hud_1280x720.png).
- [ ] [NUEVO] La seleccion de coche recuerda el evento armado ("Evento
      armado: ... - objetivo T" en dorado) y elegir otra pista en
      seleccion lo desarma (el armado es de una sola carrera).
- [ ] [NUEVO] Validacion end-to-end: 1TH_AUTOPLAY con 1TH_AUTOPLAY_SPRINT
      arma un sprint y recorre seleccion->carrera->resultados con el HUD
      de objetivo activo; ASan/UBSan 75 s sin errores.
- [ ] [NUEVO] Duelo (feedback TXR): al romperse una SP aparece al momento
      un cartel centrado ("SP DEL RIVAL ROTA" lima / "TU SP SE ROTO"
      naranja, 3.5 s con fundidos) sin esperar al fin de la vuelta.
- [ ] [NUEVO] Al cobrar, "+ $ N" flotante en lima junto al HUD de dinero
      (sube y se apaga en 1.4 s; los cobros consecutivos se acumulan).
- [ ] [NUEVO] PAUSA recuerda el sprint armado ("RETO ARMADO: ... - objetivo
      T" en dorado, bajo el objetivo de campana).
- [ ] [NUEVO] El panel de resultados de sprint muestra la recompensa del
      evento ("+ $ N RECOMPENSA DEL EVENTO" o "SIN RECOMPENSA") y el
      veredicto del objetivo en lima/naranja (antes: BASE 0 POS 1 + $ 0).
- [ ] [NUEVO] Ficha de pista (U8): muestra la longitud de vuelta jugable real
      (medida con tools/track_len_probe) y ya no corta "Record" ni "Te espera"
      en 960x540 (verificado por pixeles a 4 resoluciones, ambos modos).
- [ ] [NUEVO] Resultados: el tiempo grande se tine de DORADO cuando es
      NUEVO RECORD (coherente con el parpadeo del cartel); verificado por
      pixeles (duelo_record_1280x720.png: tiempo dorado filas 184-203;
      duelo_perdido_1280x720.png: tiempo blanco sin record).
- [ ] [VERIFICADO] HUD sprint regenerado a 4 resoluciones (640/960/1280/1920,
      hud/sprint_hud_*.png): dinero (filas 4-21*s), etiqueta de pista y panel
      dorado del objetivo sin solapes incluso a 640x360.
- [ ] [NUEVO] TALLER: salir con ESC suena como atras.
- [ ] [PREVENTIVO] Menu principal: la caja de frase (data-driven
      assets/data/frases.txt) recorta la frase al ancho de pantalla; antes
      una frase larga desbordaria la caja.
- [ ] [NUEVO] Tutorial: cada paso completado suena (confirmacion) y el
      final del tutorial suena como cobro.
- [ ] [NUEVO] PAUSA: reanudar (ESC/gamepad) suena como confirmacion.
- [ ] [NUEVO] Logo: confirmar salta la pantalla con sonido de UI.
- [ ] [NUEVO] A5: sonido "atras" en todos los cierres con ESC/BACKSPACE
      (menu, EXTRAS y subpantallas, OPCIONES, seleccion, dialogos).
- [ ] [VERIFICADO] Menu principal barrido a 3 resoluciones (640/960/1280,
      menu_principal_*.png): panel y opciones sin cortes; los unicos toques
      de borde son la cinta deslizante superior y decoracion del fondo.
- [ ] [VERIFICADO] uisnap_multires ahora aplica UI_SetScale a TODAS sus
      capturas (antes solo PAUSA: EXTRAS/OPCIONES salian a escala 1.0).
      Barrido escala_real_* a 4 resoluciones (12 capturas): 0 cortes.
- [ ] [PREVENTIVO] Panel de dialogo: crece con el numero de opciones del nodo
      (22*s por opcion, capado al alto de pantalla) para que texto + opciones
      no desborden nunca por debajo; capturas a 3 res sin cambio visual en el
      nodo inicial (sin opciones).
- [ ] [CRITICO] Fix del retrato del dialogo: se dibujaba a tamano natural
      (256 px) y desbordaba el panel por debajo en 960x540 y 640x360;
      ahora escalado al hueco (DrawTexturePro). Capturas regeneradas a 4
      resoluciones (dialogo_dialogo_*.png): 0 px cortados en el borde
      inferior, todo dentro del panel. Causa del descubrimiento:
      uisnap_dialogo no aplicaba UI_SetScale (captura irreal).
- [ ] [NUEVO] Barrido de SELECCION (nuevo tools/uisnap_select): fichas U8 y
      overlay de coche con "Evento armado" a 3 resoluciones (6 capturas
      select_{fichas,coche}_{640,960,1280}*.png): sin cortes nuevos en bordes
      (los px del borde inferior/izquierdo ya estaban en la captura previa a
      la sesion: elemento decorativo preexistente) y la linea dorada del
      evento armado aparece en las 3 resoluciones en su ancla 74*s.
- [ ] [NUEVO] Barrido del TALLER a 3 resoluciones x 4 pestañas (12 capturas,
      garage_t{0..3}_{640,960,1280}*.png): sin texto cortado en bordes y las
      4 pestañas renderizan contenido distinto. Nuevo gancho de verificacion
      1TH_GARAGE_TAB (garage.c, mismo patron que 1TH_AUTOPLAY en main.c).
- [ ] [NUEVO] TALLER: flotante de gasto junto a la etiqueta de dinero
      ("- $ N" naranja / "+ $ N" lima, 0.9 s); captura garage_gasto_1280x720.png
      (flash x1136-1183, etiqueta x1204-1255, sin solape).
- [ ] [NUEVO] Al perder un duelo, el panel de resultados anade "Consejo:
      mejora el coche en el TALLER" (naranja, bajo SU VUELTA); panel crece
      +24*s y el consejo queda dentro del borde (verificado por pixeles:
      consejo en filas 422-431, borde inferior en 513 a 1280x720;
      captura duelo_perdido_1280x720.png).
- [ ] [NUEVO] Verificacion automatica de esta sesion: tools/uisnap_hud (HUD
      completo a 4 resoluciones), tools/uisnap_dialogo (panel de dialogo a 3
      resoluciones), tools/data_check (integridad de datos), capitulos_test
      con reparacion de saves.
