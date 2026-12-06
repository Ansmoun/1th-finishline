# ENTREGA BRAVO — 2026-12-06

Sesión de trabajo del agente BRAVO ("El mundo y las máquinas"). Rama `vibe/bravo`,
todo pusheado a `origin`. Estado al cierre: árbol limpio, japon_test 64 OK,
ghost_test 17 OK, build 0 warnings, smoke 25 s exit 124.

## 1. Tareas hechas (cerradas)

### De la lista del plan (§3)
| Tarea | Commits | Notas |
|---|---|---|
| M1 regen del mundo con fixes 6d10810 | c6cda34, 9c90d6c (tanda anterior) | cruces validados, capa fina bit-exacto |
| M2 barreras consistentes | 6d10810 + regen | valida_cruces OK |
| M3 asfalto + variación por región | 6a4a41e (RibbonTint + repavimentación) | intensidades = PROPUESTA |
| M4 fraccionamiento como datos | ebeee27 | 82.5% touge / 13.6% rural / 3.7% ciudad → PROPUESTA |
| M5 ciclo día/noche (ventanas, farolas) | tanda anterior + a1caca0 | ventanas alpha 254 + LampGlowDraw |
| M6 niebla + recorte nocturno | tanda anterior | fog horneada + LOD |
| M7 tráfico NPC | tanda anterior | luces nocturnas 05221cc |
| M8 peatones | tanda anterior | billboards urbanos |
| M9 vegetación por región | 087159c | atlas veg.png 2x2 por altitud |
| M10 mobiliario urbano | 4103def (semáforos), 6dc06ce→**corregido en a1caca0**, 295f3b7 (cebras), 98674bb (farolas de noche) | ver fixes críticos abajo |
| M12 clima (lluvia + auto + asfalto mojado) | 035f084, 1201790 | ciclo determinista |
| C2 IA de rivales | 239e1ef | 4 sondas de curvatura anticipatoria + esquiva rival-rival |
| C3 ghost por coche | f777053 | `TrackSetGhostCar()` |
| Cámaras (game feel) | 106b0de | FOV dinámico, roll por G, kick, vibración |
| J1 sectores de contrarreloj | d5f9e15 | APIs en track.h con gancho ALFA |
| J2-J6 modos | 61e43ca | SP duel, sprint, drift, huida, liga |
| Q1 presupuesto Celeron 847 | f337e51 | tools/bench.c + docs/PRESUPUESTO-CEL847.md |
| Q7 release + install.sh | 598ae47, 462afdd | tag v0.5.0 |

### Trabajo de esta mañana (pulido autogestionado + QA)
| Commit | Contenido |
|---|---|
| 98674bb | M10 pulido: `LampGlowDraw()` — farolas con cubo cálido brillante de noche |
| a1caca0 | **FIXES CRÍTICOS** (ver §2) + capturador headless `tools/captura_japon.c` |
| e89d9a4 | Audit del BACKLOG-CALIDAD-DE-JUEGO.md: estados reales con evidencia |

## 2. Fixes críticos encontrados por QA visual (a1caca0)

1. **El mundo se quedaba vacío en los puertos de montaña**: los chunks sin hornear
   se testeaban contra el frustum con bounds `y=0`; en cota >1000 m el test 3D los
   rechazaba SIEMPRE → jamás se horneaban. Fix: `FrustumSphereH()` (4 planos
   laterales) para chunks sin hornear (src/japon.c:3174, uso en src/japon.c:4300).
   Probable causa raíz parcial del "la carretera se corta" del backlog (#6).
2. **Mobiliario urbano con memoria sin inicializar**: la generalización de 6dc06ce
   dejó el antiguo header de `FurnitureBuild()` DENTRO del bucle por pueblo
   (`malloc(512)` reasignaba `s_furn` en cada iteración) → el pueblo 1 se perdía y
   80 entradas basura se horneaban en chunks. Fix en src/japon.c:2677.
3. `UnloadChunk()` dejaba structs Model colgantes que envenenaban
   `JaponTriangleCount()` (lectura de memoria liberada).

## 3. Medias tareas (con file:line)

- **Town2 inalcanzable** (ver §5, decisión 1): el mobiliario de town2 no existe
  porque el bucle recorre la ruta principal y no pasa por allí
  (src/japon.c:2684-2690, filtro `s_routeP` vs `JPN_TOWN2`).
- **QA nocturno por capturas**: `tools/captura_japon.c` está integrado y funciona
  (town/town2/touge × día/noche/lluvia), pero no está enganchado a
  tools/build_harnesses.sh (los harness de escritorio no enlazan en este sandbox
  por falta de libGL; limitación conocida de Q7).

## 4. PROPUESTAS pendientes de veredicto (IA+HUMANO)

1. **M3 tintes de región**: intensidades de `RibbonTint()` (hormigón en pueblos,
   asfalto cálido rural) — ajustar al gusto del admin.
2. **M4 regiones como datos**: `build/propuesta_regiones.json` +
   `ia-read/PROPUESTA-M4-REGIONES.md` (4 preguntas dentro).
3. **U7 resultados**: `ia-read/PROPUESTA-U7-RESULTADOS.md` — inventario de APIs
   para la pantalla de resultados de ALFA (3 preguntas para ALFA).

## 5. Decisiones sin veredicto

1. **El pueblo OSM (town2) es inalcanzable en juego**: los 8.671 edificios OSM
   están centrados en (479, 20714) pero el punto de ruta más cercano está a
   10.4 km. Opciones: (a) regenerar el corredor pasando por el pueblo (coste
   alto, otra sesión), (b) tramo secundario accesible con cartel de desvío,
   (c) aceptarlo como escenografía lejana. Decidí NO tocar la ruta en esta
   sesión (riesgo de regen) y dejarlo documentado.
2. **Semáforos 16 s fijos**: ciclo determinista (`JaponSignalPhase`), sin
   detección de tráfico real. Suficiente para identidad; ajustable después.
3. **Ciclo de lluvia auto determinista** (70-160 s por paso) en vez de aleatorio:
   repetible para pruebas y grabaciones; apagado por defecto.

## 6. Ganchos ALFA pendientes de conexión (documentados en headers)

- `ChaseCamKick(mag)` (camera.h) — sacudida en colisiones (main.c).
- `TrackSetGhostCar(carId)` (track.h) — al elegir coche en select.c/garage.
- Sectores J1: `TrackSectorLast/Best/Delta`, `TrackLastLapTime/BestLapTime`
  (track.h) — HUD de contrarreloj.
- `JaponSetRainAuto(true)` (japon.h) — al empezar partida.
- SP/sprint/drift/rank: `JaponSpActive/SpResult/SpPlayer/SpRival`,
  `JaponSprintProgress`, `JaponDriftScore/Current`, `JaponRaceRank/RaceTotal`
  (japon.h) — HUD y resultados (ver PROPUESTA-U7).
- `JaponRouteCount/Point`, `JaponFurniturePos` (japon.h) — minimapa.
- `JaponPerfLine()` (japon.h) — tecla de debug.

## 7. Primera tarea recomendada de la sesión siguiente

**Decidir el futuro del pueblo OSM (§5.1)** y si la respuesta es (a) o (b),
empezar por el regen del corredor (`tools/mundo_japon/extract_corredor.py`) —
es la pieza que desbloquea M4 (regiones con orden de construcción) y le da
segundo núcleo jugable al bucle. Si el veredicto es (c), pasar a conectar los
ganchos de HUD/resultados con ALFA (§6) que ya tienen datos listos.

## 8. Verificación al cierre

- `RAYLIB_BASE=… RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh` → 0 warnings.
- `tools/japon_test.c` → 64 checks TODO OK.
- `tools/ghost_test.c` → 17 checks TODO OK.
- Smoke headless 25 s → exit 124 (sin crash).
- Capturas QA: docs/verificacion/mundo_noche/ (local, gitignored) — town2 y
  touge pasan de cielo puro a mundo renderizado tras a1caca0.
