# ENTREGA ALFA — sesión 2026-12-07 (rama `vibe/alfa-1207`, PR #17)

Jornada de 7 h 30 min de TRABAJO EFECTIVO. Admin dormido: todas las decisiones
se tomaron con `docs/PLAN-PRODUCTO.md` como criterio y quedan marcadas.

## 1. Tareas hechas (ruta A1-A9 completa)

| Tarea | Estado | Evidencia |
|---|---|---|
| A1 #32 tutorial una sola vez | HECHA | flag persistido + guardado inmediato; `tools/tutorial_test.c` (en CI) |
| A2 #16 exclusión mutua de modos | HECHA | sprint dicta el modo; sin duelo SP simultáneo; `tools/modos_test.c` (en CI) |
| A3 #18 música (PROPUESTA) | HECHA (propuesta) | 3 candidatos Bach eurobeat; `docs/PROPUESTA-A3-MUSICA-BACH.md`; `assets/audio/candidatos/`; audio_sys INTOCADO |
| A4 #31 menú de vinilos | HECHA | galería + categorías + compra persistida + preview en vivo; `tools/vinyl_test.c`; capturas `docs/verificacion/garage_vinilos/` |
| A5 #25/#26 pintura + rines | HECHA | selectores contra contrato con BRAVO; stubs `src/alfa_stubs.c`; persistencia paintbody/paintinterior/wheelsrc; `tools/paint_test.c`; capturas a5_* |
| A6 #14 VRM P0 (parte automatizable) | HECHA | ver §3 (mucho más de lo previsto) |
| A7 #29 HUD de derrape | HECHA | ángulo + cadena + banco + multiplicador x1-x3; `tools/drift_test.c` (en CI) |
| A8 hooks de BRAVO | HECHAS | ChaseCamKick (main.c), TrackSetGhostCar(curSlot+1) en ResetRace, JaponSetRainAuto(true), sectores J1 en HUD |
| A9+ auto-objetivos | HECHAS | ver §4 |

## 2. A6 en detalle (P0 #14)

- **El juego cargaba siempre los VRM completos de `assets/characters/`**
  (7-16 MB gzip) mientras `assets/characters_opt/` (35 archivos lo6000/lo16000)
  no era referenciado por NADA en `src/`. Ahora `portrait.c` prefiere
  `<id>__lo16000.vrm` (fallback lo6000, fallback original). Medición (Sierra):
  663.6 ms → 307.7 ms (lo16000) → 107.1 ms (lo6000); texturas 61 → 37 → 6.2 MB.
- **Precarga de retratos de diálogo** en `DialogUiLoad` (fuera del primer frame).
- **Instrumentación**: `LoadPortraitVrm` loggea el coste de cada carga.
- **`tools/chars/vrm_metrics.c`** (nuevo, en build_harnesses.sh): coste de carga,
  triángulos, huesos, draw calls, memoria de texturas y coste de animación por
  modelo. Hallazgos de método: RLSW tiene tope de ~128 objetos de textura por
  proceso (medir UN modelo por proceso) y los temporales de /tmp colisionaban
  entre procesos (fix: nombre con PID en `vrm_loader.h`).
- **Paquete de veredicto de los 15 indeterminados**:
  `docs/personajes/PAQUETE-VEREDICTO-15.md` + 60 capturas
  (`docs/personajes/veredicto15/capturas/`, 4 vistas x 15 modelos). Outlier:
  Serika10th (90 draw calls, 152 MB texturas, 1.46 s de carga) → recomendación
  de descarte del elenco base.
- **Animación**: horneado ~11 ms y 1.9 MB por retrato; coste por frame escala con
  huesos (67-189 transforms), no con el tamaño del modelo. 2 retratos animados
  simultáneos es asumible; HUD ya usa retratos estáticos.

## 3. Fix CRÍTICO fuera de ruta (descubierto por el fallo de CI)

- **`assets/vinilos/` estaba silenciado por la regla `vinilos/` del
  `.gitignore`**: los 7 PNG de la galería del A4 NUNCA se habían subido (un
  clon fresco tenía el menú de vinilos vacío; `vinyl_test` fallaba en CI).
  Fix: regla anclada a raíz (`/vinilos/`) + alta de los 7 PNG + LICENSES.md
  (commit a23a3ec). Auditoría posterior: ningún otro directorio de assets
  afectado (los 15 directorios verificados están íntegros en git).

## 4. Auto-objetivos (§0.4 del plan)

1. **U2 completada**: la línea de pista vive dentro del panel de vuelta;
   `DrawTrackStrip` eliminada (hud.h/hud.c/main.c/uisnap_hud.c). Capturas
   `docs/verificacion/hud_v2/` a 960x540, 1280x720, 1920x1080.
2. **J1 en resultados (U7)**: los tiempos por sector del hook de track.h ahora
   se muestran en el panel de resultados (delta last-best, verde/rojo).
3. **Q5**: `assets/vinilos/LICENSES.md` (7 PNG propios, CC0). audio y diálogos
   ya tenían LICENSES.md.
4. **Issue #8 cerrado por nuestra parte**: comentario con la verificación de
   que garaje/save no cachean índices del catálogo (claves por ruta).
6. **Minimapa de Japon enriquecido (A9, hooks §6 de BRAVO)**: ruta
   (`JaponRouteCount/Point`), POIs de la pista activa (taller dorado,
   reunion celeste, salida verde), mobiliario (tiendas naranja, semaforos
   violeta) y leyenda de 2 filas; `src/japon_debug.c` + harness
   `tools/minimap_snap.c`. Captura `docs/capturas/minimapa_akagi.png`;
   verificación píxel a píxel (10 tiendas, 6 semáforos, POI taller en el
   píxel proyectado exacto).
7. **P4 #17 verificado con evidencia dura**: la transform
   minimapa<->mundo está bien acoplada — `tools/minimap_align.c` (en CI)
   mide 95/95 muestras sobre la ruta pintada de `preview.png` (100%,
   margen 2 px = 16 m). Informe: `docs/VERIFICACION-MINIMAPA-17.md`;
   veredicto publicado en el hilo del PR #17.
8. **Paquete de capturas de sesión**: 28 capturas (HUD base/sprint/drift,
   garaje CARROCERIA/PINTURA/RINES, diálogo, EXTRAS) a 3 resoluciones en
   `docs/verificacion/sesion_1207/` + índice
   `docs/PAQUETE-CAPTURAS-SESION-2026-12-07.md`.
9. **Verificado ya-implementado (adicional)**: la robustez de save ante
   corrupción ya existe (checksum FNV + cuarentena `.corrupt` en
   `LoadIni`, src/save.c:556-570); no requiere trabajo.
11. **Test de sectores J1** (`tools/sectors_test.c`, en CI): 13 checks con
    dos vueltas simuladas por `TrackSetListener` — partición de sectores,
    suma = vuelta, best/delta. Cierre del hook J1 con red de seguridad.
12. **drift_test ampliado a 20 checks**: gap exacto de 1.0 s (encadena),
    basePoints <= 0, techo de pending/banco (5000 pts = $10,000).
13. **Auditoría de balance del drift** (`docs/ECONOMIA-BALANCE-A7.md`):
    el multiplicador hace que una vuelta de drift moderada pague ~4.7x una
    de duelo limpia; 4 opciones de ajuste de una constante para el
    veredicto del admin (pendiente #4).
14. **Checklist del admin** (`docs/CHECKLIST-ADMIN-1207.md`): veredictos
    pendientes ordenados por valor con paquetes listos (10-15 min, GL real).
15. **Suelo de escala 640x360 verificado**: HUD OK; garaje verificado por
    geometría (panel 90..420·s cabe en 360 px) y recortes — capturas en
    `docs/verificacion/sesion_1207/`.
16. **Fix devMode**: el minimapa de Japón se dibujaba DOS veces en carrera
    (DrawMinimap + bloque devMode); ahora solo fuera de carrera o con el
    panel de resultados abierto (src/main.c).
17b. **FIX J4 (bug real)**: la meta del sprint en Japon salia de caminar la
     carretera por respawn y se desviaba (quedaba en u=1.0, d>30 m — el punto
     dorado del sprint mal colocado). Ahora sale de la centerline (u=0.499
     para meta=0.5). Test `sprint_meta_test` (7 checks) en CI.
17. **Hooks §6 de BRAVO auditados al 100%**: todos conectados o con
    decisión documentada (`JaponSprintProgress` queda como API de repuesto —
    el sprint armado usa fracción de ruta completa coherente entre meta y
    jugador, verificado en eventos.c:216-285; `JaponDriftSample` sin
    conectar a propósito). Petición no bloqueante de `TrackGhostDelta` en
    el issue coord #18.
18. **Verificado ya-implementado** (no requieren trabajo): A2 SFX completos
   (skid/wind/rumble/crash/shift/nitro en audio_sys.c:376-414), H1/H6 capítulos
   (capitulos.c wired en main.c:196,639 y menu.c), H2 plantillas de eventos
   (duelo/tiempo/entrega/sprint en eventos.c + assets/data/eventos.txt), U6
   fondo nocturno animado + transiciones (ui_core.c:116-312), U8 selecciones
   con thumbs/ficha/dificultad (select.c), U10 rebinding (options.c:152,428),
   U11 volúmenes separados (options.c:80-85,339-342), U12 minimapa en carrera
   (main.c:851).
19. **eventos_test (J5/A2, 19 checks)**: red de seguridad de la lógica de
   eventos, que no tenía test propio (solo sprint_meta_test). Fija: continuidad
   por pista (los Notify* ignoran pista equivocada — eventos.c:116,140,196),
   guard lapTime<=0, objetivo no cumplido no paga, pago de UNA sola vez
   (eventos.c:125-127), entrega exige vuelta limpia H2 (eventos.c:122-124),
   duelo solo paga con victoria (eventos.c:135), sprint exitoso paga+desarma,
   sprint fallido desarma sin pagar (eventos.c:203-210), sprint ya hecho no se
   re-arma (eventos.c:166-170), armado de id desconocido desarma. Sin GL ni
   persistencia en disco; último del loop de CI para no alterar el save que
   esperan los tests previos.
20. **J2: veredicto del duelo testeable**: la decision de puesto y victoria
   estaba embebida en LapUpdate (main.c). Extraida a `src/duelo.c`
   (`DuelRank`/`DuelBeatRival`, main.c:201-206 y main.c:225-230 la consumen);
   comportamiento identico (main.c sin warnings, binario OK). Test
   `tools/duelo_test.c` (14 checks) en CI: sin rival, rival sin vueltas,
   empate, SP del rival roto perdona vuelta lenta, SP del jugador roto pierde
   siempre (y manda sobre el SP rival roto).
21. **FIX REAL: UIAnchor con doble escala en el HUD** (J5/U2/U3/U7). Cuatro
   llamadas de `src/hud.c` (:96 vueltas, :226 velocímetro, :286 drift,
   :350 resultados) pasaban offsets PRE-escalados a `UIAnchor`, que ya
   multiplica por `UIHudS()` (ui_core.c:69-70) → offset ∝ s². Invisible a
   960×540 (s=1); a 640×360 el panel de drift quedaba CORTADO 46 px por el
   borde derecho y el velocímetro 24 px; a 1280×720 el panel de drift
   flotaba en el centro de la pantalla. Detectado por scan de píxeles de las
   capturas RLSW (la visión no lo vio nunca). Fix: pasar unidades base
   (convención de hud.c:48/516). Verificado post-fix en 4 resoluciones
   (dx=0..-1 px, márgenes exactos): `docs/VERIFICACION-FIX-UIANCHOR-HUD.md`.
   Capturas HUD regeneradas (16). Solape preexistente resultados↔drift
   documentado en esa verificación (veredicto pendiente).
22. **dialog_test (M4, 22 checks)**: el motor de diálogos no tenía test de
   lógica (solo captura). Dos partes: integridad de las 6 escenas reales de
   `assets/dialogos/` (todas cargan y TODOS los `siguiente`/`opcion` resuelven
   a nodo existente o "fin" — hubiese cazado typos como un target mal escrito)
   y comportamiento del motor con escena temporal (cadena siguiente, set de
   banderas al entrar, opciones con cond en la navegación, opción sin flecha
   → fin, salto a id desconocido cierra sin colgar, retratos por hablante).
   Sin GL; registrado en CI.

### Pendiente hallado por dialog_test (no corregido, propuesta)
- **DialogAdvance dispara opciones ocultas por cond** (`src/dialog.c:197-198`, dentro de DialogAdvance 192-202):
  usa `options[d->selected]` directamente; si la opción seleccionada (por
  defecto la 0) tiene `cond` inactiva, ENTER la sigue aunque no se muestre.
  LATENTE: ningún diálogo actual usa `cond` en opciones (verificado con el
  test de integridad). Propuesta: en DialogAdvance, si la opción seleccionada
  no está visible, saltar a la primera visible. Requiere veredicto porque
  cambia semántica del motor.
23. **Capturas EXTRAS a 640x360** (escala mínima 0.667): las 9 subpantallas
   (`docs/verificacion/sesion_1207/extras_min/`), footers verificados por
   píxeles, sin cortes. Nota operativa: el segfault inicial fue error de
   invocación del HARNESS (`uisnap_extras <dir> <w> <h>`, dir primero; con
   otro orden hace InitWindow(w,0)); el juego no está afectado.
24. **options_test (U10/U11/A1, 13 checks)**: OptionsApplyPersisted — defaults
   (FOV 60, brillo 0, música 1.0), valores fuera de rango IGNORADOS sin
   corromper índices (options.c:101-140), valores válidos aplicados y
   expuestos por los getters puros, vsync forzado a 0 en software
   (options.c:113-118), AudioSysSetVolumes tolera audio no iniciado. Con
   InitWindow por SetWindowSize/rlGetVersion; en CI.
25. **CI ampliada a 19 tests**: liga_test, codigos_test y capitulos_test
   existían pero NO estaban en el loop de CI (solo se corrían a mano);
   save_q2_test además no estaba ni en build_harnesses.sh. Los 4 pasan en
   local (exit 0) y entran al loop (al final, tras options_test, para no
   alterar el save que esperan los previos — save_q2_test limpia slots).
26. **FIX CI: check de vsync de options_test plataforma-independiente**:
   el primer intento (`3e34f2d`) rompió CI — el check `vsync == 0` solo vale
   en RLSW; en CI (PLATFORM_DESKTOP + Xvfb + GL real) `OptionsApplyPersisted`
   (options.c:111-118) respeta el valor persistido. Ahora el test obtiene el
   modo con `rlGetVersion()` y espera 0 en RLSW / 1 en GL real
   (tools/options_test.c:56-64). Falla en local RLSW ✓ y en CI ✓.
27. **Cobertura de capturas a 640×360 completada** (escala mínima): pestañas
   del garaje `garage_tab{1,2,3}_min_640x360.png`, `options_min_640x360.png`
   (el harness `uisnap_options` ahora acepta `<out> [W H]`; default 1180x560)
   y `select_{fichas,coche}_min_640x360.png`. Todas verificadas por scan de
   píxeles de bordes (contenido en banda exterior ≤1.6% y identificado como
   título/pestañas/panel/footer con margen propio — el HUD da 44% porque sus
   paneles SE anclan a bordes): SIN CORTES. Metodo en
   `docs/PAQUETE-CAPTURAS-SESION-2026-12-07.md`.
28. **Cobertura de escala mínima COMPLETA**: ya no queda ninguna pantalla
    del juego sin captura a 640×360 verificada por scan de píxeles: garaje
    (3 pestañas), OPCIONES, selección (fichas/coche), diálogo, PAUSA y
    MENÚ principal (harness nuevo `tools/uisnap_menu.c`, registrado).
    Capturas comparadas con su contraparte a 960×540: layouts idénticos,
    sin cortes. Verificación extra del FIX UIAnchor en el límite del clamp
    (2560×1440, s=2.0): panel de drift con bbox EXACTA (dx=0, dy=0).
29. **garage_test (21 checks, en CI)**: coherencia de las tablas del
    TALLER (precios de rendimiento y llantas, multiplicadores de
    motor/neumáticos/frenos): etapa 0 gratis y neutra, crecimiento
    monótono, fuera de rango = -1 (no corrupción de índices). Requirió
    3 accesores puros nuevos en garage.c/garage.h
    (`GaragePerfPrecio`/`GaragePerfMult`/`GarageWsetPrecio`); el cobro
    incremental ya era correcto (garage.c:285: `precio[cand]-precio[inst]`).
30. **Persistencia verificada en los tests de lógica**: liga_test +2 (flush
    a disco con `SavePersist` + save nuevo → 9 checks) y codigos_test +4
    (canjes y dinero sobreviven a la recarga; re-canje rechazado → 16
    checks). Hallazgo de API documentado: `SaveInit` NO recarga si el save
    ya está cargado (`s_loaded`) — en tests hay que llamar
    `SaveResetForTest()` antes; añadidos `LigaResetForTest` (existía) y
    `CodigosResetForTest` (nuevo) para forzar la recarga.
31. **CI: data_check entra al loop** (integridad referencial de
    assets/data vs código: pistas, triggers, códigos, capítulos, POIs; sin
    GL ni persistencia) → 21 harnesses en el loop.
32. **Higiene de harnesses**: `uisnap_garage` y `uisnap_select` estaban sin
    registrar en build_harnesses.sh (se compilaban a mano); registrados y
    verificados en build limpio. NO añadidos a CI a propósito:
    phys_test/ghost_test/rim_test/worldprog_test son de BRAVO (decisión de
    la sesión anterior); worldprog_test pasa en local (0 fallos) — si el
    admin quiere, BRAVO puede incorporarlo a CI.
33. **ui_test (6 checks, en CI)**: fija la convención del fix UIAnchor en
    el propio código: offsets en UNIDADES BASE multiplicados UNA vez por
    `UIHudS()` (ui_core.c:71-75), clamps [0.55,2.0] verificados en los dos
    límites (320×240 y 2560×1440), y el caso del panel de drift
    (hud.c:286, offset -266,-196) cuyo esperado (2028,1048) a s=2.0
    coincide EXACTO con la verificación por píxeles de la captura
    `hud_drift_2560x1440.png`. Un cambio futuro que reintroduzca la doble
    escala rompe CI. NOTA CI: con Xvfb el display virtual puede recortar
    `InitWindow(2560,1440)`, así que los esperados a esa resolución se
    derivan del tamaño REAL de ventana (`SEsperado()`); el check exacto
    (2028,1048) solo se exige si el display lo permite. Falló una vez por
    esto (run 47758395381) y quedó robusto (run 47758979591 PASS).
34. **Auditoría UIAnchor completa**: las 6 llamadas restantes en hud.c
    (48/96/226/286/350/516) pasan unidades base; UIAnchor solo se usa en
    hud.c. Banderas de diálogo: por diseño por sesión (no persisten),
    cubiertas por dialog_test; tope de drift 5000 pts ya testado en
    economy_test y drift_test.
35. **input_test (10 checks, en CI)**: mapping de acciones de input.c
    (U10): defaults WASD/SPACE/SHIFT, remapeo en runtime con restauracion,
    guardas de rango (GetActionKey=0, SetActionKey no-op). La persistencia
    del remapeo en save ya la cubria save_test:49-68. input.c no tiene
    dueño asignado en PLAN-PRODUCTO §2 (ni ALFA ni BRAVO); el test solo
    ejercita su API publica, sin tocar el archivo.

## 4b. Tareas a medias (requieren a BRAVO o al admin)

1. **A4/A5 stints del contrato BRAVO**: los pickers de pintura/rines/vinilos
   están completos y persisten, pero aplican a través de stubs
   (`src/alfa_stubs.c`, contrato en ORDEN-ALFA §2). La máscara real por
   material/UV (`ModelVinylRegion`, model.c) y el montaje de geometría de
   rueda (parts.c/model.c) son de BRAVO; al integrarlos la UI ya los
   consumirá sin cambios.
2. **A8 hook `TrackGhostDelta`** (track.c, BRAVO): petición no bloqueante
   en issue coord #18; el HUD de vueltas sigue sin delta de ghost hasta
   integración.
3. **#14 VRM (P0)**: parte ALFA hecha (retratos optimizados, precarga,
   paquete de veredicto); el triage de trabas reales es MANUAL en máquina
   del admin con GL real (`./build/vrm_viewer --snap /tmp/snaps`).
4. **#17 minimapa**: acople verificado 95/95 en sandbox; re-verificación
   visual final en máquina del admin.

## 5. PROPUESTAS pendientes de veredicto del admin

1. **Música (A3)**: elegir 1 de los 3 candidatos de `assets/audio/candidatos/`
   con la comparativa de `docs/PROPUESTA-A3-MUSICA-BACH.md` (BPM, RMS, costura).
2. **15 indeterminados de personajes**: veredicto visual QUEDA/DESCARTADO con
   `docs/personajes/PAQUETE-VEREDICTO-15.md` + capturas (en el sandbox el canal
   R/B sale invertido; en tu máquina se ven correctos). Recomendación interna:
   descartar Serika10th del elenco base por coste (90 draws).
3. **Alan `3930719021866106395`**: sin ficha de licencia; resolver o descartar.
4. **Multiplicador de derrape x1-x3 en 6 s** (A7): cambia el balance de la
   economía del drift (los puntos crecen más rápido). Revertible con una
   constante (`Economy_DriftMult`, src/economy.c).
5. **Variante VRM por defecto lo16000** (A6): calidad vs coste de carga; cambiar
   a lo6000 ahorra otro ~60% en retratos del HUD si el veredicto visual lo
   permite a 72-256 px.
6. **Solape resultados↔drift en duelo**: el panel de resultados (hud.c:350,
   266 px desde y=96·s) tapa la fila superior del panel de drift mientras
   dura (~5 s); ocurre también a resolución base desde antes del FIX
   UIAnchor. Opciones: ocultar resultados al derrapar o acortar hold.
   Documentado en `docs/VERIFICACION-FIX-UIANCHOR-HUD.md`.
7. **DialogAdvance dispara opciones ocultas por cond** (dialog.c:197-198):
   latente (ningún diálogo real usa cond en opciones); propuesta: saltar a
   la primera opción visible. Cambia semántica del motor.

## 6. Decisiones sin veredicto (tomadas por la regla §0)

- Ids de ghost por coche = `curSlot + 1` (0 lo reserva track.c como modo
  legado). Semántica anotada en src/track.c:197 y respetada.
- El banco del HUD de drift muestra los créditos pendientes de liquidar esta
  vuelta (`(int)(pending * $2/pt)`), no un banco histórico.
- Eliminado `DrawTrackStrip` (código muerto tras la fusión U2) en vez de
  mantenerlo por compatibilidad de harnesses; `tools/uisnap_hud.c` actualizado.

## 7. Verificación de la sesión

- `RAYLIB_BASE=<ruta> RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`: sin
  warnings en todos los builds (12+ builds de la jornada).
- Smoke headless: 25 s (varias veces), 60 s y 300 s → exit 124, 0 errores en el log.
- Tests lógicos 23/23 en el loop de CI (save, economy, world, tutorial,
  modos, vinyl, paint, garage, ui, input, drift, minimap_align, sectors,
  sprint_meta, eventos, duelo, dialog, options, liga, codigos, capitulos,
  data_check, save_q2). CI PASS tras el fix de vsync (runs 47752669076 y siguientes);
  los únicos fallos intermedios (47751600447, 47752509860) fueron el check
  de vsync, corregido en el objetivo 26.
- CIERRE (09:05 UTC): build.sh rc=0 sin warnings, smoke 60 s exit 124 con
  0 errores, barrido local 23/23 tests rc=0, build_harnesses.sh limpio
  (36 harnesses), árbol limpio y todo pusheado.
- Capturas headless verificadas visualmente (sin cortes/solapes): garage
  (pestañas y 3 resoluciones A4 + a5_*), hud_v2 (3 resoluciones),
  veredicto15 (60).

## 8. Primera tarea recomendada de la sesión siguiente

**Cierre del veredicto visual de personajes en máquina del admin** (10-15 min
con el paquete listo): correr `./build/vrm_viewer --snap /tmp/snaps` con GL
real sobre los 15 indeterminados, decidir QUEDA/DESCARTADO con
`docs/personajes/PAQUETE-VEREDICTO-15.md` en mano, y aplicar el resultado al
elenco (rivales/dialogos/capitulos ya referencian por id, el reemplazo es
solo datos). Desbloquea P4 (elenco final) y parte del guion H3.

Segunda recomendación: elegir el candidato de música (A3) — los 3 están
renderizados y medidos; integrarlo en `MusicUpdate` (src/main.c:68) es un
cambio de ~10 líneas una vez elegido.
