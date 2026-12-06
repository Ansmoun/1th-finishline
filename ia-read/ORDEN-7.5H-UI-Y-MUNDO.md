> **SUPERSEDIDA (ACTUALIZACION-2026-12-05).** Esta orden fue REEMPLAZADA por
> `docs/PLAN-PRODUCTO.md` (§0 mandato, §3 lista maestra, §4 hitos). Sus presupuestos
> de horas por tarea quedan sin efecto. NO ejecutar desde aquí.

# ORDEN DE SESIÓN AGÉNTICA — 7.5 h (UI + Mundo) — 2026-12-05

Emitida por el administrador. Destinataria: IA agéntica de sesión larga (posibles 2 IA en
paralelo). Complementa (no reemplaza): `PRIMORDIAL.md`, `DIRECCION.md`, `BACKLOG-CALIDAD-DE-JUEGO.md`,
`docs/HOJA_DE_RUTA.md`. Ante conflicto manda esta orden para los alcances que define.

---

## 0. Reglas inmutables (leer antes de tocar nada)

1. **PROHIBIDO portear/converter coches de otros juegos.** Orden del admin 2026-12-05: los coches
   nuevos se modelan en Wings 3D por el admin. NO regenerar ae86/s2000/r32/e30m3/rx7fd, NO tocar
   `joe2glb.py`, NO descargar datos VDrift/Stunt Rally. El catálogo actual (14 coches) queda
   CONGELADO tal cual hasta que el admin produzca reemplazos.
2. **NO tocar** `assets/characters/*.vrm` (21 VRMs, gzip intacto, descompresión en runtime).
3. **NO borrar assets ni pistas** sin orden explícita del admin (ver `DECISIONES.md`).
4. Commits en **español**, atómicos, directos a `main` (si hay 2 IA, ver §5 ramas). Push con
   `git push origin main`. Nada de assets binarios grandes por git.
5. Sandbox: build `RAYLIB_BASE=/workspace/raylib-src RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`;
   smoke headless 25 s (exit 124 = OK). El renderer RLSW **no tiene shaders**, permuta R/B en
   screenshots y hace Y-flip: las capturas son para DIAGNÓSTICO, el veredicto visual es del admin.
6. Conexión del admin lenta (26-56 KiB/s): nada grande por git; binarios → release de GitHub.
7. Celeron 847 es el mínimo soportado: cero PBR, cero postproceso, presupuesto de frame primero.

## 1. Estado verificado (hechos, con evidencia)

- Máquina de estados `include/common.h:4-15`: LOGO, MENU, OPTIONS, TRACK_SELECT, CAR_SELECT,
  GAMEPLAY, PAUSE, EXTRAS, DIALOG, QUIT. **No existe GARAGE** (el tuning se accede con teclas
  sueltas en car select: `TAB-modelo C-color`, ver `hud.c:169`).
- **HUD roto por diseño** (`src/hud.c`, 174 líneas):
  - `DrawLapHud` y `DrawTrackStrip` dibujan el MISMO rect (10,10,940,32) → solape directo.
  - `DrawTrackStrip:166` pinta un cheat-sheet de TODOS los controles (texto debug) dentro del HUD.
  - Velocidad DUPLICADA abajo-derecha: speedo PNG (150 px) + panel numérico 210x130 se pisan;
    el banner DRIFT (`hud.c:145`) pisa el panel.
  - Todo en píxeles fijos: se rompe a ≠960x540.
- Mundo abierto: `src/japon.c` (tiles con slots `JPN_TILE_SLOTS`, reloj `s_hmClock`) +
  `src/world.c` (chunks 6x6 de 256 m, carga/descarga por cámara en `world.c:943-961`).
  Ya hay streaming básico; sin presupuesto de tiempo ni carga async.
- **Regen del mundo PENDIENTE**: fixes de intersecciones/guardarrail (6d10810) aplicados al
  generador pero assets NO regenerados (`tools/mundo_japon/build_japon.py`).
- Personalización: `tuning.c` (spoilers oem/ducktail/GT/biplano + color), `vinyl.c` (decals PNG
  del usuario compuestos en CPU), `parts.c` (specs mecánicas), `economy.c` (dinero), `save.c`
  (persiste tuning+vinilos por coche). **Falta**: rines como piezas, UI decente para todo esto.
- Menús: `menu.c` (principal: carrera/extras/opciones/salir), `select.c` (track select con cards
  + thumbs; car select overlay mínimo).

## 2. Órdenes de trabajo (prioridad y presupuesto)

### T1 — HUD nuevo (1.5 h)  [IA-A]
Rehacer `hud.c` con layout por zonas ancladas y escala `min(sw/960, sh/540)`:
- **Barra superior única (h≈32 px)**: dinero (izq) | vuelta/CP (centro) | pista (der).
  Un solo fondo; `DrawTrackStrip` y `DrawLapHud` se FUSIONAN aquí. El cheat-sheet de controles
  sale del HUD → se mueve a pausa (T4).
- **Cluster inferior derecha ÚNICO**: speedo PNG + aguja + marcha + km/h + barra RPM dentro del
  mismo panel (nada duplicado). Banner DRIFT encima del cluster, sin pisarlo.
- **Inferior izquierda**: nitro. Sin recortes a 960x540 ni 1920x1080; margen mínimo 8 px.
- Aceptación: cero solapes, capturas en `docs/verificacion/hud_v2/`, smoke 25 s OK.

### T2 — Fraccionamiento del mapa + regen (2 h)  [IA-B]
- Regenerar el mundo con los fixes 6d10810 (`tools/mundo_japon/build_japon.py`) y verificar
  intersecciones transitables + guardarrail (capturas).
- Definir la **partición oficial** del mundo en regiones jugables (touge/montaña, ciudad, rural):
  bounds, ruta por región y orden de construcción, como DATOS (meta JSON/py) leíbles por el
  generador y el runtime — NO hardcode. Documentarla en `docs/MUNDO_ABIERTO.md` (sección nueva
  "Fraccionamiento v1") para que el admin apruebe y las próximas tandas se construyan por región.
- Aceptación: mundo regenerado + doc de fraccionamiento + capturas de 2 intersecciones.

### T3 — Streaming en mapas grandes (1.5 h)  [IA-B]
Sobre el streaming existente (world.c:943-961, japon.c slots):
- Presupuesto de tiempo por frame para construir/descargar (medir con `japon_debug` F1;
  no exceder ~4 ms/frame de trabajo de streaming).
- Carga/descarga anticipada por dirección de velocidad (no por radio).
- Ningún hitch >1 frame por chunk: diferir builds largos entre frames.
- Verificar descarga completa (sin fugas: `UnloadModel` en cada unload; conteo de Models vivos
  en F1).
- Aceptación: métricas F1 muestran presupuesto cumplido; smoke + 60 s de autoplay sin crecimiento.

### T4 — Menús y pantallas decentes (2 h)  [IA-A]
- Nuevo `GAME_STATE_GARAGE` (common.h + main.c) con pestañas: Rendimiento (parts.c) /
  Carrocería (spoilers+color, TuningCycle*) / Vinilos (vinyl.c, carga PNG del usuario) /
  Rines (T5). Entrada desde car select y menú principal.
- Car select: escena rotando el coche (ya existe `s_showYaw`) + panel con specs de parts.c +
  precio; track select: grid de cards con thumbs + panel info (longitud, CPs, dificultad de
  kCards).
- Pausa: añade pestaña/ventana de CONTROLES (el cheat-sheet expulsado del HUD en T1).
- Aceptación: capturas de cada pantalla en `docs/verificacion/menus_v2/` para veredicto admin.

### T5 — Personalización: rines + economía (1 h, si queda presupuesto)  [IA-A]
- 2-3 estilos de rin procedural (reusar patrones mg_rim de `joe2glb.py` como referencia de
  geometría, pero generados en runtime C como los actuales) + slot de selección en GARAGE +
  precio en economy.c + persistencia en save.c.
- Aceptación: cambiar de rin en GARAGE se ve in-game y sobrevive save/load.

### T6 — Arquitectura documentada (0.5 h, final)  [ambas]
Actualizar `docs/SISTEMAS.md`: diagrama de estados actualizado (con GARAGE), mapa de módulos
(quién llama a quién), flujo de datos (mundo→streaming→render, tuning→save). 30 líneas máx por
sistema, con file:line.

## 5. Reparto si son 2 IA (partición de archivos DISJUNTA)

| | IA-A (UI) | IA-B (Mundo) |
|---|---|---|
| Dueña de | hud.c, menu.c, select.c, ui_core.c, options.c, dialog_ui.c, tuning.c, vinyl.c, parts.c, economy.c, save.c, common.h, main.c | world.c, japon.c, track.c, track_model.c, route.c, decor.c, tools/mundo_japon/*, regen de assets |
| Tareas | T1, T4, T5, (T6 su parte) | T2, T3, (T6 su parte) |
| Prohibido | tocar src/{world,japon,track,route,decor}.c y tools/mundo_japon | tocar common.h, main.c y todo src/ui/* |

- **IA-A commitea common.h+main.c (estado GARAGE) en sus primeros 30 min**; IA-B parte de ese
  commit (rebase/pull) y desde ahí NO toca esos 2 archivos.
- Ramas: IA-A `vibe/ui-7h`, IA-B `vibe/mundo-7h` (push a origin; el admin o la sesión siguiente
  integran con merge --no-ff a main). Si solo hay 1 IA: todo directo a main.

## 6. Verificación estándar (obligatoria por commit)

```bash
RAYLIB_BASE=/workspace/raylib-src RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh
# smoke: copiar src+include a /tmp/smoke, sed FLAG_VSYNC_HINT fuera, gcc con
# /workspace/raylib-src/src/libraylib.a, correr 25 s → exit 124
tools/build_harnesses.sh   # car_audit + japon_test deben seguir en TODO OK
```

## 7. Cierre de sesión (obligatorio)

1. Todos los commits pushed; smoke verde en el último.
2. Crear `ia-read/ENTREGA-UI-MUNDO-<fecha>.md`: qué quedó hecho por tarea, qué quedó a medias
   (con file:line de dónde se quedó), qué necesita veredicto del admin (lista de capturas).
3. Actualizar `docs/HOJA_DE_RUTA.md` (estados reales tras la sesión).
4. NO dejar nada sin commitear; el admin valida visualmente con `git pull && bash install.sh`.
