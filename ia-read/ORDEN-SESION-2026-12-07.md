# ORDEN SESIÓN PASIVA 2 — noche 2026-12-07 (7 h 30 min)

> SUPERSEDIDO 2026-12-07: las órdenes operativas de esta noche son ahora
> `ia-read/ORDEN-ALFA-2026-12-07.md` y `ia-read/ORDEN-BRAVO-2026-12-07.md`
> (una por agente, autocontenidas). Este archivo queda como referencia de
> las reglas duras y del contexto de base.


Complementa y RESPETA `docs/PLAN-PRODUCTO.md` (§0 mandato, §2 reparto, §3 tareas)
y `ia-read/PRIMORDIAL.md` + `ia-read/DIRECCION.md`. Esta orden añade lo que cambió
desde la sesión 1 (ENTREGA-ALFA/BRAVO-2026-12-06) y las reglas duras nuevas.
Condición ÚNICA de parada: 7 h 30 min efectivos. El admin duerme: no esperes feedback.

## 0. Base de trabajo

- **Partir de main `ca8a48a`** (ya incluye PR #16): build de Japón
  optimizado (~50 s), ciudades por partes con acceso por secciones en el selector
  (`select.c`), assets del build 44 (roads.bin v2, 52.7 km, perfil apex fusionado).
  Si al arrancar PR #16 sigue abierto, ramificad desde esa rama, NO desde main
  (main tiene assets y pipeline viejos).
- Ramas de esta noche: `vibe/alfa-1207` y `vibe/bravo-1207`, desde main `ca8a48a`.
- Commit + push cada ≤ 20 min (regla del plan, sin excepciones).
- Leer además: `docs/HANDOVER_MAPA_GUNMA.md` (contrato del mapa, §9c.1–9c.4) y
  las dos entregas de la sesión 1 en `ia-read/`.

## 1. Reglas DURAS nuevas (de la sesión de mapas del 6-7 dic)

1. **PROHIBIDO sleeps largos.** Nada de esperar minutos bloqueados: los procesos
   lentos (build de assets ~9-11 min, smoke 25 s) corren en BACKGROUND (`nohup ... &`)
   y mientras tanto se trabaja en otra tarea; el poll es cada 5-15 s con trabajo
   entremetido. Optimizar la verificación, no sufrirla.
2. **Un build solo confirma, no explora.** Antes de cualquier build de assets del
   mundo: replay OFFLINE (numpy sobre los dumps de `JPN_DUMP_PROFILES`:
   `<path>.pre.json`, `<path>.main.json`, `<path>.hmap_pre.f32`) que replique el
   defecto a ±0.05 m. El sim YA demostró replicar al build exacto. Nunca dos builds
   para separar hipótesis.
3. **Cadena de regeneración obligatoria** cuando `roads.bin` cambia:
   `build_japon.py` → `build_fine.py` (con `JPN_PROFILES=<dump>`) → reconstruir
   `japon_test` (el meta se compila DENTRO del binario) → `valida_cruces.py`.
   Un asset desfasado invalida el test.
4. **Cache de datos**: `JPN_DATA_DIR=/workspace/akagi-cache` (persistente, ya tiene
   OSM+DEM z15). NUNCA `/tmp/akagi` (efímero). Con cadena existente, además
   `JPN_CHAIN=/workspace/akagi-cache/chain_from_roads.json`.
5. Verificación por commit: `build.sh` (PLATFORM_MEMORY) + smoke 25 s exit 124 +
   `japon_test` / harnesses TODO OK + barridos uisnap si tocaste UI.

## 2. Primera tarea de cada agente (orden del veredicto P4 del admin,
#14-#23 en ia-read/BACKLOG-CALIDAD-DE-JUEGO.md — ANTES de volver al plan §3)

### ALFA (`vibe/alfa-1207`)
1. **#16 exclusión mutua de eventos** (rompe el bucle de juego): un solo modo
   activo por carrera (SP duel/sprint/drift/liga/contrarreloj), dictado por el
   evento armado en EXTRAS; sin evento = carrera libre sin modos. Con test.
2. **#14 VRM (P0, parte AUT)**: coste de integración medible en sandbox — carga
   perezosa, presupuesto de draw calls/texturas por VRM, número simultáneo,
   métricas con el visor existente. OJO: las trabas reales solo se ven con GL
   de escritorio en la máquina del admin (C4 de la hoja de ruta): deja métricas
   + candidato documentado, NO asumas que el sandbox las reproduce.
3. **#18 recomponer la pieza musical** con `tools/gen_music.py` (armonía,
   timbrica, tempo); el MOTOR de música está APROBADO, no tocar audio_sys.
   Fuente de melodías aprobada por el admin: **Bach (dominio público, m. 1750)**
   con arreglo eurobeat/j-rave propio; NUNCA samplear grabaciones o arreglos ajenos.
4. **A1 porteo de coches street/stunt rally**: la prohibición de porteo quedó
   LEVANTADA (orden admin 2026-12-07; plan Wings en pausa indefinida). Portear
   de fuentes libres con licencia verificada por asset (patrón
   `assets/decor/LICENSES.md`); el loader nativo `.joe` ya existe (model_vd.c).
5. Si queda tiempo: conectar ganchos huérfanos de BRAVO (ENTREGA-BRAVO §6):
   `ChaseCamKick`, `TrackSetGhostCar`, sectores J1 en HUD, `JaponSetRainAuto`.
4. Si queda tiempo: conectar ganchos huérfanos de BRAVO (ENTREGA-BRAVO §6):
   `ChaseCamKick`, `TrackSetGhostCar`, sectores J1 en HUD, `JaponSetRainAuto`.

### BRAVO (`vibe/bravo-1207`)
1. **#20 iluminación nocturna no percibida** (re-verificación fallida): reproducir
   con `tools/captura_japon.c`; sospechas: estado día por defecto en el juego real
   o shader uNight con GL de escritorio. Entregar capturas comparativas + fix.
2. **#19 carretera en curvas** ("solo gira un png"): UV/vertex en radios pequeños;
   CONNECTAR con el defecto ribbon del heightmap (HANDOVER §9c.4, hipótesis (a)
   escalón de rampa dentro del quad del test, (b) radio del stamp IDW): replay
   OFFLINE sobre dumps (JPN_DUMP_PROFILES) ANTES de cualquier build (regla 2).
3. **#17 minimapa desacoplado**: unificar transform con TrackProgressAt/
   WorldProgressAt y verificar por captura con el coche en hitos conocidos.
4. **#15 rivales legibles**: trazada clara, frenada anticipada PERCIBIDA;
   capturas de una carrera completa para el veredicto del admin.

## 3. Estado de la lista §3 (deltas de la sesión 1 — no repetir lo hecho)

Hechas y verificadas (no rehacer): M1, M2, M3 (tintes = propuesta), M4 (propuesta),
M5, M6, M7, M8, M9, M10 (con fixes a1caca0), M12, C2, C3, C4, J1-J6 (hooks),
Q1, Q7, U7-parcial, U8, A5, P6-parcial.
PROPUESTAS esperando veredicto del admin (NO implementar de nuevo): P2 toon, U1
fuente, M3 tintes, M4 regiones, U7 resultados.
Decisiones sin veredicto vigentes: town2 inalcanzable (BRAVO §5.1 — requiere
decisión del admin, NO regenerar el corredor sin orden), semáforos 16 s, lluvia auto.

## 4. Cierre (idéntico al plan §0)

Al llegar a 7 h 30 min: commit + push estable y escribir
`ia-read/ENTREGA-<ALFA|BRAVO>-2026-12-07.md` (tareas hechas, medias con file:line,
propuestas, decisiones sin veredicto, primera tarea recomendada). Nada sin commitear.

## 5. PROMPTS DE LANZAMIENTO FINALES (version 2026-12-07 v2 — pegar tal cual)

**ALFA:**
> Eres el agente ALFA de 1th-finishline (la cara y la progresión). Jornada de
> TRABAJO EFECTIVO: 7 horas y 30 minutos. La ÚNICA condición de parada es el
> reloj; ninguna otra es válida (ni bloqueos, ni dudas, ni acabar la lista).
> El admin duerme: no esperas feedback. Si acabas tus objetivos antes de tiempo,
> te pones objetivos coherentes tú mismo y sigues trabajando.
>
> PASOS OBLIGATORIOS EN ORDEN, ANTES DE TOCAR NADA:
> 1. Clona el repo y lee EN ESTE ORDEN: `ia-read/ORDEN-ALFA-2026-12-07.md`
>    (tu orden operativa completa con tu ruta A1-A9), `ia-read/PRIMORDIAL.md`,
>    `ia-read/DIRECCION.md`, `docs/PLAN-PRODUCTO.md` (§0 y §2: tus archivos),
>    `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md` (§P4 y §P5), `docs/HOJA_DE_RUTA.md`,
>    `ia-read/ENTREGA-ALFA-2026-12-06.md`.
> 2. INSTALA TU ENTORNO: `git clone --depth 1 https://github.com/raysan5/raylib`
>    + `cd raylib/src && make PLATFORM=PLATFORM_DESKTOP` (sin display, compila y
>    enlaza con `RAYLIB_PLATFORM=PLATFORM_MEMORY`).
> 3. VERIFICA ANTES DE EMPEZAR: `RAYLIB_BASE=<ruta> RAYLIB_PLATFORM=PLATFORM_MEMORY
>    bash build.sh` compila sin warnings + smoke headless 25 s con exit 124.
>    Sin esto verde NO empiezas.
> 4. Crea tu rama `vibe/alfa-1207` desde main y empieza por A1 de tu ruta
>    (estrictamente serial; solo tus archivos).
>
> REGLAS SAGRADAS: commit + PUSH cada 20 MINUTOS como máximo (WIP vale; mejor
> subido que perdido). PROHIBIDO sleeps largos: procesos lentos en background
> con trabajo entremetido y poll de 5-15 s. Sandbox sin GL: los colores reales
> se ven en la máquina del admin — entregas capturas + métricas + candidato.
> Commits en español. No toques archivos de BRAVO.
>
> CIERRE a las 7h30 (esté donde esté): push de lo estable + escribe
> `ia-read/ENTREGA-ALFA-2026-12-08.md` (hechas, medias con file:line, propuestas,
> decisiones sin veredicto, objetivos auto-asignados, primera tarea recomendada).
> Nada sin commitear.

**BRAVO:**
> Eres el agente BRAVO de 1th-finishline (el mundo y las máquinas). Jornada de
> TRABAJO EFECTIVO: 7 horas y 30 minutos. La ÚNICA condición de parada es el
> reloj; ninguna otra es válida. El admin duerme: no esperas feedback. Si acabas
> tus objetivos antes de tiempo, te pones objetivos coherentes tú mismo y sigues.
>
> PASOS OBLIGATORIOS EN ORDEN, ANTES DE TOCAR NADA:
> 1. Clona el repo y lee EN ESTE ORDEN: `ia-read/ORDEN-BRAVO-2026-12-07.md`
>    (tu orden operativa completa con tu ruta B1-B10 y el contrato fijo §2),
>    `ia-read/PRIMORDIAL.md`, `ia-read/DIRECCION.md`,
>    `docs/PLAN-PRODUCTO.md` (§0 y §2: tus archivos),
>    `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md` (§P4 y §P5), `docs/HOJA_DE_RUTA.md`,
>    `docs/HANDOVER_MAPA_GUNMA.md` (§5 invariantes y §9c.4 ribbon),
>    `ia-read/ENTREGA-BRAVO-2026-12-06.md`.
> 2. INSTALA TU ENTORNO: `git clone --depth 1 https://github.com/raysan5/raylib`
>    + `cd raylib/src && make PLATFORM=PLATFORM_DESKTOP` (sin display, compila y
>    enlaza con `RAYLIB_PLATFORM=PLATFORM_MEMORY`).
> 3. VERIFICA ANTES DE EMPEZAR: build.sh sin warnings + smoke 25 s exit 124 +
>    `japon_test` TODO OK (65 OK / 1 FAIL conocido). Sin esto verde NO empiezas.
> 4. Crea tu rama `vibe/bravo-1207` desde main y empieza por B1 de tu ruta
>    (estrictamente serial; solo tus archivos).
>
> REGLAS SAGRADAS: commit + PUSH cada 20 MINUTOS como máximo. PROHIBIDO sleeps
> largos: build de assets (~50 s) y smoke en BACKGROUND con trabajo entremetido,
> poll 5-15 s. UN BUILD SOLO CONFIRMA: replay OFFLINE (numpy sobre dumps de
> JPN_DUMP_PROFILES) antes de cualquier cambio del mapeador; nunca dos builds
> para separar hipótesis. Cadena de regen obligatoria si roads.bin cambia:
> build_japon.py → build_fine.py → reconstruir japon_test → valida_cruces.py.
> Cache: `JPN_DATA_DIR=/workspace/akagi-cache` (NUNCA /tmp/akagi); con cadena:
> `JPN_CHAIN=/workspace/akagi-cache/chain_from_roads.json`. Commits en español.
> No toques archivos de ALFA.
>
> CIERRE a las 7h30 (esté donde esté): push de lo estable + escribe
> `ia-read/ENTREGA-BRAVO-2026-12-08.md` (hechas, medias con file:line, propuestas,
> decisiones sin veredicto, objetivos auto-asignados, primera tarea recomendada).
> Nada sin commitear.
