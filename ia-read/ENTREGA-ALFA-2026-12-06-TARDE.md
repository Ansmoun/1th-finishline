# ENTREGA ALFA — 2026-12-06 (sesión activa de la tarde)

Segunda sesión del día (la nocturna está en `ENTREGA-ALFA-2026-12-06.md`).
Arranque ~15:07 UTC, cierre programado ~18:55 UTC (7 h 30 min efectivos).
Rama `vibe/alfa`. Orden del admin al abrir la sesión: escanear main (tenía
la fusión nocturna + su veredicto en `docs/DECISIONES.md` + los candidatos
VRM ronda 3) y seguir la jornada completa sin esperar feedback.

## 0. Escaneo del main al arrancar

- Main avanzó `a261055 -> dc60d5e` (otro agente, 14:57 UTC): capturas del
  visor VRM de los 14 candidatos ronda 3 + métricas exactas
  (`docs/personajes/candidatos/capturas_viewer/README.md`). Lectura clave
  para mi línea: 100Avatars = plug-and-play (1 skin/1 material), LBG =
  inversión (7 skins/24 materiales, requiere optimización) y el TECHO COMÚN
  es el P0 #14. Refuerza la recomendación de elenco CC0 de
  `docs/PROPUESTA-P4-ELESCO.md`.
- Merge de origin/main a `vibe/alfa` hecho al empezar (519a789).

## 1. Tareas hechas

**Consolidación documental (pide el §4 del feedback: "registro documental")**
1. Los 3 pares de propuestas duplicados quedaron en UN doc canónico cada uno
   (`docs/PROPUESTA-P2-TOON.md`, `PROPUESTA-U1-FUENTE.md`,
   `PROPUESTA-H4-ECONOMIA.md`): el contenido único del duplicado viejo se
   absorbió como anexos (toon ramp GLSL + inverted hull para builds GL;
   jerarquía tipográfica de 7 roles; alternativa de economía evaluada y
   descartada CON datos — sus valores "actuales" no coincidían con el código
   medido) y los duplicados se eliminaron.

**P6 — identidad de rivales**
2. **Banner del reto**: al arrancar un duelo se muestra nombre + frase "reto"
   del rival (rivales.txt) en un panel arriba-centro que se apaga solo
   (6.5 s, fundidos). La frase era dato muerto: solo victoria/derrota se
   veían, y al final. `src/hud.c` (HudRivalBanner/DrawRivalBanner) +
   hook en `ResetRace` y en el bloque HUD de `src/main.c`. Capturas:
   `docs/verificacion/p6_reto/` (Alpina 1 y Mundo). smoke 25 s exit 124.

**P1 / #14 — el gran hallazgo de la sesión**
3. Las 42 variantes optimizadas `assets/characters_opt/` (lo6000/lo16000,
   generadas en la nocturna) estaban como **assets muertos**: ningún código
   las referenciaba. Cableado en `PortraitPathOf` (src/portrait.c): el
   retrato ahora prefiere `__lo6000` con fallback al original.
4. Medición con el nuevo `tools/portrait_lo_probe` (añadido a
   `tools/build_harnesses.sh`): carga del modelo 763-925 ms → 119-129 ms;
   con animaciones + render de retrato (`portrait_preload_probe`):
   **645-744 ms → 166-179 ms por VRM (~4x)** — el "se traba cada vez que
   aparecen" del #14 baja 4x en la parte de mi área (el render buggeado en
   GL real sigue pendiente del triage del admin).
5. Calidad: en el retrato 256x256 la diferencia es marginal (92-96% del
   interior idéntico, mayormente silueta/sombreado). Comparativa
   antes/después del diálogo real:
   `docs/verificacion/p14_retratos_lo/`. Volver atrás = `PORTRAIT_LO_TRIS`
   a 0 en portrait.c (documentado en DECISIONES).

**P3/P4 — soporte al veredicto**
6. **EXTRAS - [V] galería ELENCO** (nueva): revisor in-game de los 21 VRMs
   con sus asignaciones reales (rivales, diálogos) o "SIN ASIGNAR" — para
   que el admin haga P3 (mapeo hablante→VRM) y P4 (elenco) DENTRO del juego
   con GL real. `src/menu.c` + `include/menu.h`. Capturas:
   `docs/verificacion/uisnap/extras_elenco_*.png`.
7. Hoja de contactos regenerada con la variante lo6000 (la calidad REAL que
   verá el admin) + script reproducible
   `tools/chars/portraits_sheet_regen.py`:
   `docs/verificacion/retratos/contact_sheet_lo6000.png`.

**Regresión con sanitizers (pre-playtest)**
8b. Juego completo bajo ASan+UBSan (autoplay 40 s, estados reales
    LOGO→MENÚ→JAPÓN→GAMEPLAY): exit 124, **0 errores de sanitizer**. Los 5
    tests lógicos (save/economy/capitulos/liga/codigos) bajo ASan+UBSan:
    0 errores. Cubre el código nuevo del día (banner, galería, retratos lo).

**Test roto detectado y arreglado**
8. `capitulos_test` fallaba (2 asertos): quedó obsoleto con el fix de datos
   de cap1 (75→240 s). Actualizado a los valores verificados por el probe
   (300 s no completa, 200 s completa). Batería completa verde:
   save/economy/capitulos/liga/codigos/data_check = 0 fallos.

**Registro**
9. Capturas U13 de diálogo refrescadas a 4 resoluciones con retratos lo6000;
   malla multires re-capturada (idéntica píxel a píxel: sin regresión).
   `dialog_check`: 6 escenas, 0 errores.
10. Índice de docs actualizado (PROPUESTAS, checklist Q6, notas BRAVO,
    presupuesto); H3 actualizada a los triggers vigentes (cap1 240 s,
    cap5 = liga 4/4) y enlazada con la galería ELENCO.
11. Checklist de playtest Q6: nueva sección 5b "Personajes" con los
    veredictos pendientes (calidad lo6000 de cerca, SIN ASIGNAR, banner del
    reto, traba al cambiar hablante).

## 2. Decisiones sin veredicto (esta sesión)

- **lo6000 como variante de retrato por defecto** (ver §1.4-5): maximiza la
  reducción de la traba del #14; reversible con 1 línea. El admin valida
  visualmente en su máquina (checklist Q6 §5b).
- **Banner del reto no bloqueante** en vez de escena de diálogo al iniciar
  el duelo: no cambia de estado ni corta el flujo de carrera; la escena
  introductoria queda para el guion H3.
- **Galería ELENCO en EXTRAS** en vez de ampliar el doc P4: el veredicto de
  elenco es visual y depende de la máquina del admin (GL real); la galería
  le da el dato SIN ASIGNAR por VRM.

## 3. PROPUESTAS pendientes de veredicto (acumuladas)

- P2 toon (F1 recomendada ya; F2/F3 con BRAVO) — `docs/PROPUESTA-P2-TOON.md`.
- P4 elenco (~8 de 21) — `docs/PROPUESTA-P4-ELESCO.md` + galería [V].
- U1 fuente (Chakra Petch única recomendada) — `docs/PROPUESTA-U1-FUENTE.md`.
- H3 guion (borrador jugable) — `docs/PROPUESTA-H3-GUION.md`.
- H4 economía (§4.1 contrarreloj, §4.2 drift, §4.4 eventos + 3 complementos
  opcionales del §8) — `docs/PROPUESTA-H4-ECONOMIA.md`.
- #18 música recompuesta (night-drive) — pendiente de oídos.
- #15 rivales IA rework — pendiente de carrera real en la máquina del admin.

## 4. Primera tarea recomendada de la sesión siguiente

Se actualiza al final de la sesión (ver §7).
