> **HISTÓRICO — ACTUALIZACION-2026-12-05.** Existe un BRAVO NUEVO (ver
> `docs/PLAN-PRODUCTO.md` §2: mundo y máquinas, rama vibe/bravo, misión §3).
> El trabajo de este documento (primera noche del mundo abierto) ya está en main.

# BRAVO — Mundo abierto + sistemas (histórico; jornada de entonces: 8 h)

> **ROLES HISTÓRICO (2026-12-04).** BRAVO como rol ya no existe: los roles
> vigentes son **ALFA y BETA** (`ia-read/DIRECCION.md` §3). El alcance de
> mundo+sistemas de este documento pertenece hoy a **BETA**
> (`ia-read/BETA.md`). Este archivo se conserva solo como registro del
> trabajo de la primera noche (ya integrado en `main`).

Rama: `vibe/bravo-world-<slug>`. PR: draft nuevo desde `main`/`vibe/touge-assets`.
Lee PRIMORDIAL.md primero (§0 ANTES que nada, y el POSTMORTEM-2026-12-04).
Tienes 7 horas con 20 minutos: corta por bloque horario, pushea todo.

## Misión

Diseñar y construir el primer mundo abierto jugable (terreno + touge + ciudad)
y sentar la capa de progresión (guardado, economía, vinilos). Alcance enorme
para una noche: el orden de abajo es estricto, corta por bloque horario.

## Contexto verificado del código (no re-descubrir)

- `src/track_model.c`: pistas = GLB con texturas embebidas, altura por raycast
  contra la malla, pendiente por diferencias finitas, máscaras `.road`/`.rail`
  por índice de malla, spawn sobre el asfalto orientado al sentido de la vía.
- 9 pistas actuales (TORCS convertidas) con selector y capturas.
- `src/parts.c`: catálogo de piezas REAL ya existente (motores con curva de
  par, cajas, chasis, neumáticos, frenos) + `PartsCompose(CarSpec*, build)`.
- NO existe sistema de guardado (cero SaveFileText/SaveFileData en src/).
- El drift ya se mide en `src/car.c` como métrica FX (dinero barato).
- El color de carrocería existe (tecla C) pero no se persiste.

## Lista de tareas priorizada

**P0 — cimiento (sin esto, nada de lo demás vale):**
1. H0-H1: `src/save.c`: INI versionado (`ver=1`) en C99 puro (espíritu
   `build/cars_verdicts.txt`): secciones `[money]`, `[options]`, `[input]`,
   `[car:<id>]`, `[record:<track>]`. API Load/Save/Autosave, escritura
   atómica (tmp+rename), primera ejecución sin crash, save corrupto no tira
   el juego. Migrar opciones + remapeo + dictámenes del visor.
   Nuevos GameState en `common.h`/`main.c` (archivos tuyos).
2. H1-H3: **prototipo 1 tile end-to-end** del mundo: heightmap por código,
   carretera spline TALLADA en el terreno, asfalto con atlas horneado, chunk
   GLB integrado como pista "Mundo (prototype)" con altura+colisión+spawn.
   El coche recorre 400 m sin atravesar el suelo ni flotar. Antes: escribir
   `docs/MUNDO_ABIERTO.md` (regiones, chunking ~256 m, niebla, <250k tris,
   presupuesto Celeron 847). NO escalar nada hasta que esto funcione.
3. H3-H3.5: pedir a ALFA (issue `coord-`) la escala final del coche para
   fijar ancho de vía; mientras tanto asumir 4.4 m.

**P1 — sistema de economía + mundo jugable:**
4. H3.5-H4.5: `src/economy.c`: precios estáticos en C; ganancias por
   posición, vuelta limpia y puntos de drift; única vía `Economy_Add()`;
   dinero en HUD (solo lectura).
5. H4.5-H6: región touge jugable: 2-3 passes con horquillas, desnivel
   300-600 m, taludes/muros, decor de `assets/decor/` (lo que ALFA extraiga;
   si aún no existe, decoración generada por código). Tris medidos por chunk.

**P2 — si el tiempo lo permite (en este orden):**
6. H6-H7: **vinilos** — prototipo del compositor (`src/vinyl.c`): carpeta
   `vinyls/` escaneada con LoadDirectoryFiles; componer en CPU sobre la
   textura ALBEDO del GLB (ReadTexturePixels → blend RGBA de capas →
   UpdateTexture); editor mínimo por teclado; persistido por coche en save.
   Validar con captura ANTES de UI fina. La UI fina queda para otra sesión.
7. H7-H7.5: garaje mínimo (`src/garage.c`): coches leídos de `assets/cars/`
   dinámicamente (NUNCA índices de `g_modelPaths`), color persistido, build
   por categoría con stats de parts.c, venta al 50%.
8. H7.5-H8: records por pista+coche en save, mostrados en el selector y HUD
   fin de vuelta. Ciudad (retícula de manzanas) queda para la próxima sesión
   si no alcanzó.

## Criterios de aceptación

- Regresión cero: sin save, el juego se comporta exactamente como hoy.
- El prototipo de 1 tile es INDESPENSABLE: sin él, nada de lo demás cuenta.
- Presupuesto de rendimiento medido (no estimado) y documentado en
  `docs/MUNDO_ABIERTO.md`.
- Al cierre: smoke 25 s, capturas por región en `docs/verificacion/mundo/`,
  formato del save documentado en `docs/SISTEMAS.md`, reporte final según
  PRIMORDIAL #2.3.

## Si terminas todo y aún quedan horas

Aplica PRIMORDIAL #2.11: auditoría completa del repositorio + nuevos
objetivos de pulido (ejemplos en tu dominio: presupuesto de rendimiento
del mundo medido y optimizado por chunk, robustez del save ante cortes de
luz/corruptos, revisión de la cámara y el feel de conducción con las
capture del juego, mapa de deuda de docs). Deja los nuevos objetivos en
tu reporte para validación del administrador.
