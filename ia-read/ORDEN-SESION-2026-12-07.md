# ORDEN SESIÓN PASIVA 2 — noche 2026-12-07 (7 h 30 min)

Complementa y RESPETA `docs/PLAN-PRODUCTO.md` (§0 mandato, §2 reparto, §3 tareas)
y `ia-read/PRIMORDIAL.md` + `ia-read/DIRECCION.md`. Esta orden añade lo que cambió
desde la sesión 1 (ENTREGA-ALFA/BRAVO-2026-12-06) y las reglas duras nuevas.
Condición ÚNICA de parada: 7 h 30 min efectivos. El admin duerme: no esperes feedback.

## 0. Base de trabajo

- **Partir del estado de PR #16** (`vibe/mapa-build-optim-fbeb43`): build de Japón
  optimizado (~50 s), ciudades por partes con acceso por secciones en el selector
  (`select.c`), assets del build 44 (roads.bin v2, 52.7 km, perfil apex fusionado).
  Si al arrancar PR #16 sigue abierto, ramificad desde esa rama, NO desde main
  (main tiene assets y pipeline viejos).
- Ramas de esta noche: `vibe/alfa-1207` y `vibe/bravo-1207`, desde la base indicada.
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

## 2. Primera tarea de cada agente (en orden, antes de volver al plan §3)

### BRAVO — el defecto del ribbon del heightmap (HANDOVER §9c.4)
El fix apex de PERFIL ya está y se queda (k1 21.2%→13.7%), pero el ribbon del
HEIGHTMAP empeoró (peor 1.403→3.674 m, bins 58/106). Hipótesis a discriminar
OFFLINE (replay sobre dumps del build 44, `/tmp/profilesK.json*` si vive, si no
regenerar dumps con un build único de confirmación al final):
- (a) el escalón de la rampa clamp (13.7%) cae DENTRO del quad ±5 m del test
  (mezcla right@i con left@(i+1));
- (b) radio del stamp IDW (rad_px 1.5 celdas = 12 m) insuficiente cuando los dos
  carriles de un ápice estampan las mismas celdas.
Solo cuando el replay muestre el defecto reproducido y el fix simulado por debajo
de guarda, UN build de confirmación + cadena completa de la regla 3.
Después: conectar lo que falte de M (tráfico/peatones ya existen; pulido Q1 con
`tools/bench.c`).

### ALFA — conectar los ganchos huérfanos de BRAVO (ENTREGA-BRAVO §6)
Ya tienen datos listos y nadie los enchufó: `ChaseCamKick`, `TrackSetGhostCar`,
sectores J1 (`TrackSectorLast/Best/Delta`) en HUD de contrarreloj,
`JaponSetRainAuto(true)` al empezar partida, y el paquete SP/sprint/drift/rank
(`JaponSpActive/SpResult/...`) en HUD + resultados (ver `ia-read/PROPUESTA-U7-RESULTADOS.md`).
Todo en archivos de ALFA (main.c, hud.c, select.c, garage.c). Después: U2/U12/U13
del plan si queda tiempo.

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
