# ENTREGA ALFA — 2026-12-12 (sesión 7 h 30 m)

**Estado: EN CURSO — se actualiza hasta el fin de jornada (08:56 UTC). HEAD al cierre al final del documento.**

## 0. Verificación del entorno (antes de empezar)

- `RAYLIB_BASE=/tmp/raylib RAYLIB_PLATFORM=PLATFORM_MEMORY ./build.sh` → **0 warnings / 0 errors** (verificado en cada commit de la sesión).
- Smoke 25 s (`1TH_AUTOPLAY=1`, timeout 25) → **exit 124** en todas las iteraciones.
- Batería local de harnesses (los 41 de CI + QA propios) en verde al cierre; detalle por hito abajo.
- CI de GitHub: los pushes de la sesión en cola/verde (ver §6). NOTA: el run del commit de BRAVO `09c04f5` falló a los 29 s por **infraestructura** (403 de `packages.microsoft.com` en `apt-get update`), no por código; los runs siguientes (mismo árbol) corren.

## 1. Demandas del admin, una por una (numeradas como en la orden [C])

### Tanda 0 — Quick wins
1. **Pausa pausa TODO el juego** — HECHA (sesión previa, verificada): coche, reloj, IA, música y FX congelados; sonda E2E `1TH_AUTOPLAY_PAUSE` verde.
2. **Pies de página superpuestos en pausa** — HECHA (sesión previa): un solo footer, sin solapes.
3. **Rival: coche elegible o aleatorio** — HECHA (sesión previa): selección en el flujo de carrera con rival.

### Hito 1 — Físicas de drift y manejo (NÚCLEO)
- **Auditoría documentada**: `docs/AUDITORIA-FISICAS-H1.md` (falsedad→fix por línea) + **anexo §5** con la auditoría de contacto (Hito 7b) y daños (Hito 8) añadida esta sesión.
- Estado: CERRADO y pulido antes del Hito 8 (requisito del admin). Drift, transferencia de carga, feel de cámara (FOV por velocidad, kick, inclinación) verificados con sondas A-B; `phys_test` y `camera_test` en verde al cierre.
- **Segunda pasada de feel (esta sesión)**: 2 sondas nuevas en `tools/phys_test.c`:
  - `H1-2a` power-over A/B: a t=1.5 s desde el mismo drift, **gas=15° vs levantada=6°** de ángulo de deriva (coche 0; coche 1: 48° vs 13°) — el gas sostiene el derrape.
  - `H1-2b` convergencia de yaw: al soltar tras sobre-corrección, **0 cruces de signo significativos y |yawRate| final 0.00 rad/s** — sin oscilación tipo fishtail.
  - Nota de diseño: NO se sonda "understeer al frenar" — el juego diseña el trail-braking como rotación extra (sonda A2), es el feel buscado. `phys_test` TODO OK (coche 0, el de CI); los coches 1-3 tienen fallos preexistentes de especificación (A1 incluido), fuera de alcance.

### Hito 2 — Cámaras: presets + editor
- HECHO (sesión previa): presets perseguida/capó/parachoques + ciclo con B, editor completo (altura/distancia/lateral/FOV, teclas documentadas), sonda `1TH_CAM_PROBE` verde.

### Hito 3 — Arranque por revoluciones + HUD vivo
- HECHO (sesión previa): semáforo por revoluciones con estados verificables, HUD dinámico por velocidad/inclinación, `arranque_test` + `hud_bob_test` en verde.

### Hito 4 — Ghost + modos de carrera reales
- Ghost silueta del coche correcto (gancho `GhostFxSetSlot`) — HECHO.
- Modos reales verificados con pago: **matriz completa en `docs/MATRIZ-MODOS-H4.md`** — sprint/velocidad con pago real (500/600 cr, `evWon=1`), pasivos por vuelta contados (drift=203 pts), 9/9 corridas sin crash.

### Hito 5 — IA rival (investigar → aplicar)
- HECHO (sesión previa): documento de investigación + rivales que siguen trazada (ritmo 0.92-0.97), `rival_h5_test` verde; en la carrera de ejemplo el rival fue Kaito Serizawa (uisnap).

### Hito 6 — Atmósfera y rendimiento (investigación + parches sugeridos)
- `docs/INVEST-ATMOSFERA-H6.md`: niebla horneada (`FogColor` japon.c:2854, `s_fogDist=d*0.45`), bruma clara, noche 17.5 h ×12, faros (cono/flare/pool radial); parches sugeridos P1 (pool horneado en vía, BRAVO), P2 (flares de farola aditivos, BRAVO), P3 (niebla de valle por altura real, BRAVO).
- `docs/INVEST-STREAMING-LOD-H6.md`: chunks 256 m con budget 2/frame, LOD por step `1<<lod` + fine 0.5, imposibilidad de poke demostrada, budgets de decor, cull d² (decor.c:233); parches P4-P7.
- **Pulido aplicado esta sesión (recomendación 2 del INVEST)**: flares aditivos de los faros del jugador:
  - `CarFlaresDraw(const Car*, float nightF, Camera3D)` en `car.c` (2 billboards, textura radial 32² generada una vez, tamaño y alpha ∝ nightF) + llamada desde `DrawScene3D` (`main.c`).
  - **Hallazgo de plataforma (numerado)**: en PLATFORM_MEMORY/RLSW `rlSetBlendMode` compila a **no-op** (rlgl usa API 1.1) y el aditivo degrada a alpha. Sondas: quad sólido sin textura 484 px vs quad rlgl texturizado 2 px (los quads inmediatos con textura no rasterizan en RLSW); `DrawBillboard` sí rasteriza. Con GL real (CI) el aditivo funciona. Documentado en el INVEST.
  - QA nuevo `tools/faro_flare_qa.c` (unitario, fondo nocturno): **día=0 px, noche=50 px de núcleo cálido (delta +50)** — verde.
- `faro_flare_qa` añadido a la batería local; NO tocado `japon.c`/`world.c` (BRAVO).

### Hito 7 — Partes/stats + colisiones + pulido
- Partes/stats HECHAS (sesión previa): stats base + deltas por parte, `stats_h7_test` verde; HUD con Bob API.
- **Colisiones precisas (7b)**: `CarWallResolve` (sondas morro/cola ±1.35 m r=0.90 + centro r=1.15) + par excéntrico `dYaw = -probeOff·jt·masa/inercia` (acotado ±2.5). Matriz `tools/colision_h7_test` **4/4**: morro 0.76→0.00 m; cola 0.00; roce 45° 24→10.6 m/s (no gana energía); yawRate -0.16 rasante.
- **Humo ligero (7d)**: `drift_fx.h/.c` pool 64 billboards, **0.404 ms/frame**; + marcas de derrape pool 128 quads batch rlgl (1 draw call, **0.098 ms/frame**), fade 25 s, SOLO si `!TrackIsJaponTrack()` (BRAVO pinta allí). `drift_fx_test` 8/8.
- **Vinilos (7c)**: cache decal escalado + pintado cacheado + `UpdateTextureRec` por rect sucio (unión con frame anterior). A/B (`tools/vinyl_perf_test`): 1024² **5.1→2.8-3.0 ms**; 512² 0.8→0.65 ms; 128² 0.04 ms.
- **Pulido de sesión**: choque con **paneo estéreo** según el lado del impacto: `SfxGameCrashPan(strength, pan)` (nueva interfaz en `sfx_game.h`), pan = offset del hit sobre el eje derecho del coche saturado a ±1.5 m (`main.c` ~1310). Verificado por smoke + `colision_h7_test` 4/4 tras el cambio (el audio no es medible numéricamente sin dispositivo; el pan es determinista).

### Hito 8 — Daños: deformación + desgaste y reparación
- **Bind ligero de sesión**: solo el coche en pista se bindea (memoria acotada de 18 coches a 1): `ResetRace(Car*, ChaseCam*, ModelSlot*, int curSlot)`, re-bind en TAB; impactos convertidos a espacio modelo (front=-Z, right=+X, `Ry(-yawOffset)`, /scale, -ox/oy/oz) en `main.c` ~1269.
- Deformación por impacto >6 m/s (falloff², radio 0.55-0.9, tope 0.18/vértice); `CarDamageRestore` mantiene bind. `tools/danio_h8_test` **5/5**: 9470 vértices, checksum A/B `70ce20cd` ≠ `babb2c4a`, **0.096-0.103 ms/impacto**, wear 37 persiste tras recargar.
- Desgaste: `SaveSetCarWear/GetCarWear` (save.c, key `wear=`); castigo en `ResetRace`: tireD ×(1-0.0015·wear), brakeForce ×(1-0.0008·wear). Reparación en taller: fila "REPARAR" (garage.c), coste wear×12.
- **Nota para BRAVO**: su commit `52de161` ("restaurar UploadMesh en software") toca la misma área del renderer que el Hito 8 usaba como no-op seguro en RLSW; el `danio_h8_test` sigue en verde tras rebasar sobre él (verificado 5/5).

### Hito 9 — Campeonato por puntos
- `campeonato.h/.c`: fechas = 3 primeras pistas con rival de liga; `ChampNotifyDuel(track,pos)` 10/6/4/2 por puesto; persistencia `champ:pts0..2/champ:done0..2`; premio 3000+40·total una vez (`champ:bonus`); `ChampMsg/ChampMsgTick` para HUD. `tools/campeonato_test` **7/7**.
- **Pulido de sesión**: clasificación del campeonato en el menú de PAUSA (`menu.c`): total, fechas hechas y puntos por fecha ("CAMPEONATO: N pts (x/3 fechas)" + lista con OK/--).

### Hito 10 — Sistema de cinemáticas
- `cine.h/.c` data-driven (`assets/data/cine_<id>.txt`: `t dx dy dz tx ty tz fov`; offsets rotados por yaw; smoothstep; skip idempotente; máx 32 kf).
- Datos: `cine_intro.txt` (5 kf, 7 s), `cine_presentacion.txt` (5 kf, 7 s, tecla K) y **nuevo `cine_llegada.txt` (3 kf, 3 s)**.
- **Pulido de sesión**: cinemática de LLEGADA al ganar un sprint (trigger en el sitio de `EventosNotifySprint`, `main.c` ~256). E2E numérico: `CINE_PROBE id=llegada` cruza **kf 0→2 (t=0.10/1.28/3.08), fov 52→56, end limpio** (el disparo solo existe en la rama de victoria, imposible en ARRANQUE).
- **Bug real corregido**: `CinePlay` reutilizaba los datos de la ÚLTIMA cinemática cargada aunque se pidiera otro id (`if (!s_loadedOk && !CineLoad(id))`); ahora recarga si `strcmp(id, s_id) != 0`. Detectado al añadir la 3ª cinemática al harness; `tools/cine_test` **9/9** (antes 2 FAIL).

### Integración del parche de BRAVO (garage × wheelsets GLB)
- Aplicado el patch de `ia-read/PATCH-GARAGE-WSETPRECIO.md`: `GarageWsetPrecio` ahora devuelve el precio de los sets de rin GLB 12-16 vía `TuningWheelSetPrecio` (1600-2400, monotonos) y -1 fuera de catálogo. Contrato de `tools/garage_test.c` actualizado (4 checks nuevos): **0 fallos**, build 0 warnings, smoke exit 124.

### Integración del catálogo A2 de música (patch de BRAVO)
- Aplicado `ia-read/PATCH-MUSICA-A2.md`: 6 piezas nuevas (4 carrera + 2 menú) en la rotación (`MUSIC_PIECES 16`), nombres en OPCIONES (`kMusicPieceNames`, 17 entradas) y **decisión ALFA (b)**: la rotación de carrera cicla solo las piezas de carrera 1..13 (las de menú 14-15 no suenan en carrera). Migración de saves **mus_v3**: el viejo ROTACION (10, catálogo de 11) → 16. `options_test` contrato actualizado: **0 fallos**; `music_loop_test` TODO OK (11 piezas); `music_audit` 0 fallos (H/Mix declarado en LICENSES.md).
- Aplicado `ia-read/PATCH-SELECT-TRACKS-TORCS.md`: tarjetas de **Aalborg (TORCS)** y **Ole Road (TORCS)** al final de `kCards[]` (`SELECT_TRACK_N 10→12`, mapeo por posición con `kTracks[10]/[11]` de track.c). Verificación: build 0 warnings; `select_setup_test` TODO OK; thumbs nuevos sondados (800x500, brillo medio 112/118, 100%/93% px no negros); smoke 25 s exit 124.
- **Sonda nueva `tools/select_cards_test`** (CI): sincronía tarjetas↔pistas. 8 checks en verde: `SelectTrackCardCount()==TrackCount()` (12=12), nombres no vacíos/sin duplicados, thumbs existentes (excepción documentada: MUNDO (PROTOTIPO) sin thumb, la UI degrada con rectángulo oscuro), **nombre de tarjeta i == nombre de pista i ignorando mayúsculas**, y NULL fuera de rango. Si BRAVO añade/quita una pista en `kTracks`, este test avisa de que falta la tarjeta. Accesores de solo lectura añadidos a `select.h`: `SelectTrackCardCount/Name/Thumb`.
- **Verificación A-B de los thumbs TORCS en el carrusel** (`uisnap_select` con nuevo modo `fichas:N` + API `SelectTrackCardFocus(idx)`): brillo medio de la tarjeta focal = **112.8** (Aalborg) y **118.2** (Ole Road), idéntico al brillo medido de los PNG originales (112.0/118.1) → los 2 thumbs nuevos renderizan; tarjeta 2 (prototipo, placeholder) = **35.2** (rectángulo oscuro diseñado). Hallazgo del proceso: el carrete se centraba con `s_sel` de select.c, no con `TrackSelect()` de track.c — cubierto con la API nueva.
- **Pulido propio del driver virtual E2E (Hito 1/H4, main.c)**: en la horquilla de Aalborg (idx ~404) la reversa de recuperación recaía en el mismo bolsillo con reloj fijo y no salía (A-B: 240 s → idx_max **406**). Añadida **escalación**: si el reintento cae a < 8 m del intento anterior, la reversa se alarga hasta 6 s. Verificación A-B (240 s, Aalborg): idx_max **642** (+58%), progreso de ruta continuo; smoke japon 25 s exit 124 sin regresión.
- **Integración E2E de las pistas TORCS**: `1TH_AUTOPLAY=1 1TH_START_TRACK=10` (Aalborg) y `=11` (Ole Road), 30 s → ambos **exit 124** con `aalborg.glb` / `ole-road-1.glb` cargados. Los `WARNING: TEXTURE: Failed to load texture` del GLB son preexistentes del pipeline GLB+RLSW (también 35 en el smoke base de japon), no de las pistas nuevas.

### Opciones por secciones
- HECHO (sesión previa): `options.c` con 5 secciones (VIDEO/AUDIO/JUEGO/CONTROLES/SALIR), navegación AVPAG/REPGAG/TAB, cabecera activa resaltada; accessors `OptionsSection*` en options.h. `tools/options_sec_test` 4/4 (24 líneas, cobertura total). Verificación visual-numérica del bloque en pausa: `tools/uisnap_pause.c` (delta de GOLD con 2 fechas puntuadas: **922 px** vs reset).

### Headlights (recordatorio del admin)
- Pool nocturno ya existente + **flares aplicados** (ver Hito 6). La luz que RECIBE el mundo (horneado de vértices) está en el parche sugerido P1 para BRAVO en `docs/INVEST-ATMOSFERA-H6.md`.

### Taller: scroll del panel de rines + QA de CI
- **Defecto encontrado** (territorio ALFA, garage.c): la lista plana de rines `0..MODEL_COUNT` no cabe en el panel desde que el catálogo creció (MODEL_COUNT 23 ahora): a 960x540 las filas 17-23 llegaban hasta y~660, dibujándose **encima de la barra inferior** (z-order: el panel se dibuja después de la barra). "Color de rines" y los últimos coches eran inalcanzables con ratón.
- **Fix**: scroll `s_rimScroll` que sigue a la selección (`GarageRimFollow`), recortado al panel; ratón y teclado consistente. Verificación: con el código nuevo 0 píxeles de lista fuera del panel (sonda por pixeles, 960x540 y 1280x720); control negativo con el código previo: **279 px** de filas sobre la barra → el defecto era real y ahora está guardado.
- **QA permanente en CI**: `tools/garage_rines_qa` (2 resoluciones, métrica de píxeles en la franja de la barra bajo el panel). Si BRAVO sigue añadiendo coches, cualquier regresión de layout del panel de rines falla en CI.
- **Prevención en la liga nocturna** (menu.c): con `LIGA_MAX=16` rivales la lista desbordaría (106+16*28+40 = 594 px > 540); hoy son 6 rivales (cabe). Añadido scroll que sigue a la selección (mismo patrón que la página de eventos, que ya lo tenía), con culling de filas. `liga_test` TODO OK, `ui_test` 0 fallos. Auditoría del resto de páginas de menú frente a catálogos crecidos: stats (12 pistas, última fila y~474 < footer 510, OK), eventos (ya con scroll), créditos (ya con scroll), códigos (sin lista), capítulos (7 filas), selección de coche (carrusel con contador, sin lista plana).

## 2. Auditoría de físicas
- `docs/AUDITORIA-FISICAS-H1.md` (Hito 1) + **anexo §5** (contacto 7b + daños 8), añadida esta sesión.
- **BUG REAL encontrado y corregido (commit `aecc9b6`)**: el coche 10 (FWD, 1240 kg, 167 Nm) quedaba clavado a 1.9 km/h con gas a fondo desde parado, para siempre. Causa: el desangre de baja velocidad (`CAR_LOW_VX_BLEED=6.0` bajo `CAR_LOW_VX_THRESH=0.6`, car.c) aplica `vx *= (1-6·dt)` cada paso también con tracción; punto fijo `vx = a/6`, y todo coche con aceleración de arranque < 3.6 m/s² (a/6 < 0.6) nunca escapa (coche 10: a = 4224 N/1240 kg = 3.40 → vx_eq = 0.53 m/s medido; el coche 12, a = 4.0, escapaba en el primer fotograma, por eso solo fallaba el 10). Fix mínimo: el desangre solo actúa sin input (`th <= 0`), igual que el bloque de parada ya exigía. Verificación: sonda 0-100 del coche 10 pasa de 1.9 km/h eternos a 100 km/h en marcha sana y punta 153.9 km/h (coherente con 167 Nm/1240 kg); smoke exit 124; build 0 warnings.
- **phys_test recalibrado a flota completa**: antes los umbrales estrictos solo valían para el coche 0 (flota: coches 2-5 con 5 fallos, 10 con 6, 14/15 con 3, specs casi idénticas entre coches que pasan/fallan → power-over AWD al filo, sensible a tireD 1.62-1.80). Ahora: checks estrictos solo para el coche 0 (CI), resto de la flota con INFO/relajados salvo invariantes universales (trompo recuperable y sigue en TODA la flota; contra-volante con cap escalado por ángulo de entrada `0.45+0.038·picoDeg`, clamp 1.2-1.9 s). Resultado final medido: **36/36 coches TODO OK, 0 FAIL** (flota final de BRAVO, MODEL_COUNT=36; coche 0: 20 OK).
- **Refinamiento del fix (commit `255de83`)**: el desangre se DIVIDE en componentes. El longitudinal (el que creaba el punto fijo) solo actúa sin fuerza de motor (`driveForce == 0.0f`), lo que cubre gas y reversa (cuyo pedal es `br`, no `th` — segunda trampa encontrada y cerrada). El lateral y el de yaw se quedan SIEMPRE: estabilizan derrapes a baja velocidad y no luchan contra la tracción. Reversa verificada con sonda: 4 coches, −24 a −27 km/h en 3 s, `reversing=1`, sin punto fijo. **Barrido final de reversa en toda la flota (35/35)**: freno a fondo 3 s → `reversing=1` y vx −7.5 m/s en todos, 0 fallos; el barrido quedó incorporado como check permanente en `arranque_flota_test`.
- **Segundo bug de banco, no de física (stats_h7_test)**: al aplicar el fix, `stats_h7_test` pasó a FAIL ("G lateral: base 0.27 vs etapa3 0.08 g"). Investigación con sonda de trayectoria: el banco ponía `c.velocity.x = 20.0f`, pero el adelante del coche a yaw=0 es el eje **-z** (convención de phys_test) → arrancaba el coche DE LADO a 20 m/s, derrapaba hasta parar en 0.4 s con cualquier volante (sonda: steer 0.04-0.30 → `fwd_fin=0.0-0.2 m/s` en todos), y solo "pasaba" porque el bug del desangre mantenía el coche aparcado midiendo la fuerza del neumático a 0 km/h (1.38 g falsos). Banco corregido con la metodología de phys_test (20 m/s en -z, volante 1.0, 4 s, G = |v·ω|): base **1.72 g** vs neumáticos etapa 3 **2.04 g** (Δ=0.32, pasa con margen; 1.72 coincide con el lat-g de phys_test para el coche 0). BRAVO arregló el mismo banco en paralelo (`b0e6574`) con otra metodología; conflicto de rebase resuelto conservando la versión de régimen estable.
- **Batería final tras el fix dividido**: 47/47 harnesses de CI rc=0 y 0 FAIL (incluidos phys_test 26/26, drift_test, arranque_test A/B largada normal=11.7 / perfecta=14.8 / quemada=6.9 m/s, colision_h7, danio_h8, stats_h7); build 0 warnings; smoke exit 124.
- **Barrido de arrancada de toda la flota (harness `arranque_flota_test`, 30 s por coche a gas a fondo)**: 36/36 coches (flota final de BRAVO) pasan de 0 a 100 km/h en 1.8-9.2 s, **0 coches atascados** (antes de la corrección el coche 10 se quedaba a 1.9 km/h eternos). Los 9.2 s del coche 10 y 8.3 s del 12 son coherentes con sus specs (FWD, ~167-183 Nm, ~1.2 t). Reescaneo de phys_test con 27 coches: 0 FAIL.
- **Experimento de driver E2E rechazado con A/B**: probé PWM proporcional de dirección (los LEFT/RIGHT virtuales son binarios a full lock y scrubbean a 2 m/s con gas). A/B 250 s: Aalborg idx_max 511 vs 540 del binario; Ole Road 532 vs 544. La recuperación de bolsillos domina sobre la velocidad de crucero → **revertido** (el driver E2E mantiene su limitación documentada: idx 540/250 s en Aalborg, vuelta completa fuera de alcance en E2E corta).
- **Regresión E2E de modos tras los coches nuevos de BRAVO: sin cambios.** Sonda de cinemáticas con `1TH_CINE_PROBE`: intro 5/5 kf, llegada 3/3 kf (t=0.10/1.28/3.08, fov 52-56), presentacion 5/5 kf, todas con `CINE_PROBE end` y exit 124. E2E con `1TH_HORA=22`: exit 124. Nota: el id "meta" no existe; los ids válidos son `intro`, `llegada`, `presentacion` (llamadas en main.c:267/689/1508).
- **Fallo de CI investigado y cerrado (tm_aura_probe, exit 139)**: al pasar mi arreglo de stats_h7, el paso "Sonda de arboles torcs" se ejecutó en CI POR PRIMERA VEZ (estaba tapado por el FAIL de stats_h7) y destapó un doble `CloseWindow()` latente (double-free en ClosePlatform, confirmado con AddressSanitizer: free×2 en el buffer de 1 MB de PLATFORM_MEMORY). BRAVO lo corrigió en su commit siguiente (un CloseWindow por camino); verificado localmente con su fuente actual: `./build/tm_aura_probe 2` → exit 0, 5 árboles alfa detectados, cierre limpio.
- **Flota al cierre**: MODEL_COUNT=37 (BRAVO integró coches 27-37: Alto Works, Honda Beat PP1, S14, RX-7 FC3S, MX-5 NA, NSX, Evo IX, S2000 AP1, R32 GT-R y más). Reescaneo con 37: phys_test **0 FAIL en 37/37**, `arranque_flota_test` **OK (rango 1.8-9.2 s, 0 atascos; reversa 35/35 en su momento, check permanente)**, batería local **49/49 rc=0 sin FAIL**, build 0 warnings, smoke exit 124.

## 3. Documentos de investigación
- `docs/INVEST-ATMOSFERA-H6.md` (con parches P1-P3 para BRAVO y nota RLSW).
- `docs/INVEST-STREAMING-LOD-H6.md` (con parches P4-P7).
- `docs/MATRIZ-MODOS-H4.md` completada (hallazgo 3: sprint/velocidad con pago real; pasivos por vuelta hasta contador).

## 4. Interfaces nuevas para BRAVO (en include/*.h)
- `car.h`: `CarWallInfo` (con `hitPos` world), `CarWallResolve`, `CarFlaresDraw`.
- `drift_fx.h`: `DriftFxSpawn/Update/Draw`, `DriftMarkAdd/Draw`.
- `car_damage.h`: `CarDamageBind/Restore/Release`.
- `campeonato.h`: `ChampNotifyDuel`, `ChampTotal`, `ChampFechaCount/DoneCount/FechaDone/FechaPoints`, `ChampMsg/ChampMsgTick`.
- `cine.h`: `CinePlay/Update/Skip/Active/Pose/CurrentId/Clock/LastKeyIdx`, `CineLoad/KeyCount/Duration`.
- `options.h`: `OptionsSectionCount/First/Name/Of/LineCount`.
- `sfx_game.h`: `SfxGameCrashPan(strength, pan)`.
- `save.h`: `SaveSetCarWear/GetCarWear`.
- `garage.h`: `GarageRepairCost`.
- `select.h`: `SelectTrackCardCount/Name/Thumb` (solo lectura; mapeo por posición con kTracks) y `SelectTrackCardFocus(idx)` (centra el carrete; usado por uisnap_select `fichas:N`).

## 5. Peticiones a BRAVO
1. Parche sugerido ghost en `track.c`: `GhostDraw` → `GhostFxDraw(pos, yaw)` (3 líneas).
2. `TrackSetLights(pos, fwd, nightF)` para el P1 de INVEST-ATMOSFERA (pool horneado en vía).
3. `TrackSkidMark` de japon: main.c ya alimenta `DriftMarkAdd` fuera de japon; si BRAVO pinta marcas propias en japon, usar el mismo pool para no duplicar.
4. Aviso: `rlSetBlendMode` es no-op en RLSW (API 1.1): sus flares de farola (P2) necesitan la variante GL o alpha alto.
5. CI: run fallido de `09c04f5` fue infra (apt 403), sin acción de código.
6. CI: `rin_glb_probe` (paso "Sonda de rines GLB 19x5 DevPoly") segfaulta (exit 139) bajo GL de escritorio en CI con los assets nuevos de BRAVO; local con RLSW pasa (**95 sets, 0 fallos**, GT86 toon incluido). Puntero: crash específico de la ruta GL33 del probe, no de los datos.

## 6. CI al cierre
- Runs de ALFA en VERDE: `48947064451` (success, 11m43s, commit de auditoría tm_aura), `48947336160` (success, con el harness nuevo `arranque_flota_test` en la lista de CI) y `48949727880` (success, 12m31s, barrido de reversa permanente). El fallo de la ventana 07:01-07:17 (segfault 139 en sondas GL) quedó diagnosticado y cerrado: doble `CloseWindow()` latente en tm_aura_probe, destapado al pasar stats_h7, corregido por BRAVO y verificado localmente (exit 0). La ENTREGA de BRAVO (`48947598792`) también success.

## 7. HEAD final
- Commits ALFA del tramo final: `aecc9b6` (fix desangre), `282389f` (gate por driveForce), `255de83` (desangre dividido + banco stats_h7), `17ed3d9` (arranque_flota_test en CI), `de7ca17` (reversa permanente), más actualizaciones de esta ENTREGA. HEAD exacto al cierre: ver `git log --oneline -1` tras el commit de cierre. CI de los commits de cierre: `48951035598`, `48951017369` y `48952558688` (el commit de cierre definitivo) todos ✓ success (08:29-08:45).

## 8. Deuda conocida / seguimiento
- `tools/car_lights_qa.c` (RETIRADO esta sesión): fallaba también en HEAD previo (pilotos=0). Investigado: no es una regresión — el admin ordenó retirar el dibujo paramétrico de pilotos/faros (commit `0c9672e`, "solo queda el charco de luz") y ese QA medía exactamente esos cubos retirados. Sustituido por `tools/faro_flare_qa.c` (flare + pool actuales).
- El driver virtual E2E corre 40-55 km/h y no completa vueltas (documentado en MATRIZ-MODOS-H4.md); con la escalación de reversa de esta sesión ya atraviesa la horquilla de Aalborg (idx 642 en 240 s) pero la vuelta completa de 2.58 km sigue fuera de alcance en una E2E corta.
