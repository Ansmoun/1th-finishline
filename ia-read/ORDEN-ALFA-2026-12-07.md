# ORDEN AGENTE ALFA — sesión 2026-12-07 (7 h 30 min)

Eres el agente ALFA ("la cara y la progresión"): HUD, menús, garage, vinilos,
economía, personajes/VRM, historia, audio, save. Este documento es tu orden
operativa completa. Sustituye al §2 de `ia-read/ORDEN-SESION-2026-12-07.md`
(el resto de ese archivo y `docs/PLAN-PRODUCTO.md` §0/§2 siguen mandando).

## 0. Mandato (NO negociable)

- **7 h 30 min de trabajo efectivo. La ÚNICA condición de parada es el reloj.**
- El admin duerme: **ninguna otra condición de parada es válida** — ni bloqueos,
  ni dudas de diseño, ni "esperar validación", ni acabar la lista.
- Si acabas tus objetivos antes de tiempo: **te pones objetivos coherentes tú
  mismo** (siguiente tarea de este documento, luego del plan §3, luego pulido
  autogestionado guiado por los 6 criterios del plan §1) y **sigues trabajando**.
  Registra cada objetivo auto-asignado en la entrega.
- Ante algo que pediría feedback: decide con este documento + plan como criterio,
  implementa la mejor versión razonable y anótala como DECISIÓN SIN VEREDICTO.

## 1. Reglas duras (de la sesión de mapas 6-7 dic — obligatorias)

1. **PROHIBIDO sleeps largos.** Procesos lentos (smoke 25 s, builds) en BACKGROUND
   (`nohup ... &`), trabajo de otra tarea entremetido, poll cada 5-15 s.
2. **Un build solo confirma, no explora.** Nada de dos builds para separar hipótesis.
3. **Commit + push cada ≤ 20 min** (WIP vale; mejor un WIP subido que trabajo perdido).
4. Verificación por commit: `RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh` + smoke
   25 s exit 124 + harnesses TODO OK + barridos `tools/uisnap_*` si tocaste UI.
   El sandbox NO tiene GL de escritorio: los colores reales solo se ven en la
   máquina del admin — entrega capturas + candidato, no asumas el render final.
5. Rama: `vibe/alfa-1207` desde main `a028da8`. Commits en español.
6. NO toques archivos de BRAVO (world.c, japon.c, track*, route.c, decor.c,
   camera.c, car.c, model.c, model_vd.c, tools/mundo_japon/*). Si necesitas un
   gancho ahí, expón la petición como función en TU cabecera y anótala en la
   entrega para que se conecte en integración.

## 2. Tareas (en orden; criterio de aceptación en cada una)

**A1 — #32 tutorial solo una vez (quick win, primero):**
flag persistente en save (`SaveTutorialSeen`); el tutorial se dispara SOLO en la
primera partida o si el jugador lo pide en EXTRAS/OPCIONES. Criterio: seleccionar
pista 3 veces seguidas = tutorial 0 veces tras la primera partida; test de save.

**A2 — #31 menú de vinilos pulido:**
galería con preview del vinilo sobre EL COCHE (rotación), categorías, compra con
dinero, vinilos guardados por coche en save. Criterio: comprar y aplicar un
vinilo end-to-end desde el garage sin consola.

**A3 — #25/#24 UI de pintura y vinilos por máscara (lado tuyo):**
selectors de color de carrocería y de interior + aplicación de vinilo, todos
contra las máscaras que expone BRAVO (`ModelVinylRegion` / pintura por parte —
ver su orden B5). Tu lado: UI en garage, persistencia en save, preview.
Pactar con BRAVO la firma de las funciones y documentarla en tu entrega.

**A4 — #26 ruedas intercambiables (lado datos/UI):**
slot de rueda en parts.c con 3 sets que reutilizan la geometría de ruedas de
modelos del catálogo actual (catálogo de sets = tabla de datos, no assets nuevos);
UI en garage con preview girando y stats. El montaje 3D es de BRAVO (B6).

**A5 — #29 drift (lado HUD/juice):**
puntuación J5 visible en carrera (ángulo, cadena, banco, multiplicador), colores
de estado, feedback de "drift limpio/perdido". La física la ajusta BRAVO (B7);
tu contrato ya existe (`JaponDriftScore/Current`).

**A6 — #18 recomponer la pieza musical (Bach eurobeat/j-rave):**
melodías de **Bach = dominio público (m. 1750)** — arregla con `tools/gen_music.py`
(BPM 150-160, 4-on-the-floor, bajo contratiempo, supersaw/arpegios, sirenas para
j-rave). NUNCA samplees grabaciones o arreglos de terceros (esos SÍ tienen
derechos). El motor de música está APROBADO: no toques audio_sys. 3 candidatos
(mp3/ogg) + comparativa para veredicto del admin.

**A7 — #14 VRM (P0, parte automatizable):**
presupuesto por VRM: carga perezosa, atlas/dedup de texturas, límite de draw
calls, nº simultáneo; métricas exactas por modelo con `tools/chars/vrm_viewer` y
`vrm_audit`. Referencial de estilo: Sierra + ALLMIND (TRIAGE-2026-12-07.md);
15 modelos están INDETERMINADOS — genera capturas correctas y deja el paquete
de veredicto listo (el render real es en la máquina del admin).

**A8 — Si queda tiempo:** conectar ganchos huérfanos de BRAVO (ENTREGA-BRAVO
2026-12-06 §6): `ChaseCamKick`, `TrackSetGhostCar`, sectores J1 en HUD de
contrarreloj, `JaponSetRainAuto(true)` al empezar partida. Luego: U2 (fusionar
HUDs solapados), U13 residual, H1 (sistema de capítulos) si hay tiempo.

## 3. Si te bloqueas

No paras: pasa a la siguiente tarea y anota el bloqueo con file:line en la
entrega. Un bloqueo de "necesito veredicto visual" se resuelve dejando el
candidato + capturas + métricas documentados y sigues adelante.

## 4. Cierre (a las 7 h 30 min, esté donde esté)

Commit + push de lo estable y escribe `ia-read/ENTREGA-ALFA-2026-12-08.md`:
tareas hechas, medias (file:line), PROPUESTAS pendientes de veredicto,
decisiones sin veredicto, objetivos auto-asignados, y la primera tarea
recomendada de la sesión siguiente. Nada sin commitear.
