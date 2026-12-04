# Hoja de ruta: trabajo nocturno con 2 agentes en paralelo

Contrato de coordinacion para dos agentes autonomos trabajando en simultaneo.
Antes de empezar, LOS TRES deben leer:

1. `README.md` (objetivo del proyecto: C puro + raylib, corre en Celeron 847,
   geometria generada por codigo, cero PBR, cero postproceso).
2. `docs/SANDBOX_LIMITACIONES.md` (artefactos del sandbox: DrawText no pinta,
   R/B intercambiados, screenshots Y-flip, VS_HINT segfault).
3. `docs/HALLAZGO_UV_VFLIP.md` (estado del diagnostico de texturas).
4. `docs/INFORME_CARS_MIDPOLY.md` y `assets/cars/LICENSES.md`.

## Agentes y ramas

| Agente | Rama                       | PR          | Alcance |
|--------|----------------------------|-------------|---------|
| A      | `vibe/assets-noche-<slug>` | nuevo draft | coches, sonidos, assets |
| B      | `vibe/world-noche-<slug>`  | nuevo draft | mundo abierto, terreno, pistas |
| C      | `vibe/systems-noche-<slug>`| nuevo draft | guardado, economia, garaje, piezas, vinilos |

Base de ambas: la cabeza de `vibe/touge-assets`. Rebase sobre esa cabeza al
empezar; si una de las dos avanza y la otra rebase, AVISAR en el PR. Prohibido
force-push y tocar la rama del otro.

## Reconstruccion del entorno (el sandbox es efimero)

Los datos fuente usados hasta ahora vivian en `/tmp` de una sesion anterior y
puede que ya no existan. Si faltan, re-descargar SOLO con git/pip:

- Datos SR (coches Ogre, 27 coches):
  `git clone --depth 1 https://github.com/StuntRally/stunt-rally /tmp/sr`
  (los coches estan en `data/cars/`; previews en `data/cars/_previews/`).
- Datos VDrift (5 coches JOE): el SVN oficial no es git; alternativa con
  espejo git (buscar "vdrift-data github mirror") o pip `svn` no existe:
  usar `pip install --user wheel` no aplica; si no hay espejo git usable,
  continuar solo con los GLB ya commiteados en `assets/cars/` + backups en
  `assets/` y documentarlo.
- raylib para compilar: el repo lo busca en `RAYLIB_BASE` (ver README);
  en sandbox ya se usaba un clon en `/workspace/raylib-src-6`.
- Xvfb/renderer software para smoke: ver `docs/SANDBOX_LIMITACIONES.md`.
- NOTA: sin wget/curl; todo via git/pip. Los assets ya convertidos viven
  commiteados en `assets/cars/` y `assets/cars_backup` no esta en git.

## Tabla de propiedad de archivos (no cruzar la linea)

| Archivo/directorio            | Dueño | Nota |
|-------------------------------|-------|------|
| `tools/cars/**`               | A     | conversores |
| `assets/cars/**`              | A     | GLB + LICENSES.md |
| `src/model.c`, `src/car.c`    | A     | escala/camara incluidos |
| `src/audio_sys.c`             | A     | soporte WAV de motor |
| `src/track_model.c`, `src/track.c`, `src/route.c`, `src/decor.c` | B | terreno/mundo |
| `src/save.c`, `src/economy.c`, `src/garage.c`, `src/vinyl.c` (+.h) | C | sistemas nuevos, archivos propios |
| `src/parts.c` | C | extender con builds multiples |
| `src/common.h`, `src/main.c` | C | GameState y hooks de init/update/draw |
| `src/options.c` | C | persistir opciones y remapeo en el save |
| `src/hud.c` | C | solo mostrar dinero/ganancias |
| `src/menu.c`, `src/select.c`  | B     | A no toca UI de pistas; si A necesita UI de coches, avisar en PR y coordinar |
| `assets/tracks/**`            | B     | |
| `docs/`                       | AMBOS | archivos distintos, nunca editar el mismo .md |
| `src/select.c`                | B + C | B: pista; C: coche/garaje; nunca tocar la seccion del otro |
| `src/menu.c`                  | B + C | B: submenu de pistas; C: entradas garaje/tienda; un bloque por agente |

Conflictos esperados: `common.h`/`main.c` son de C (A y B solo leen). Si A o
B necesitan un estado o hook de main, lo piden en su PR y C lo integra al
rebase. C rebasea ultimo: los estados nuevos de main podrian romper la
compilacion de A/B si rebasean antes sin C.

Regla general: si un cambio exige tocar un archivo del otro agente, NO tocarlo;
dejarlo anotado en el PR como "necesita coord".

## Agente A — Assets (coches, sonidos)

Orden de trabajo (cada item = 1 commit):

1. **Cerrar el diagnostico UV** siguiendo `docs/HALLAZGO_UV_VFLIP.md`:
   implementar el toggle debug F7 (`uvFlipV`) en el shader del coche,
   preparar la comparacion carsnap3 (marcadores de mundo), y dejar el
   resultado escrito en ese mismo documento. NO regenerar los 14 coches
   hasta tener el veredicto (evita re-trabajo).
2. **Regenerar coches VDrift** (ae86/s2000/e30m3/rx7fd) con la convencion
   resultante + rines espejados por lado + bake de `brake.png` como mapa
   de piloto/freno (VDrift lo trae por coche).
3. **Luces**: VD: componer luces frontales/pilotos en el bake (los .car
   declaran secciones de luces y texturas). SR: usar el par
   `body00_brake`/`carColour` como ya hace el shader de SR; FN verde con
   `CAR_PAINT` de SR (FN = verde 0.1/0.6/0.1 aprox, leer `cars.txt`).
4. **S8 (sr_58)**: reconstruir con textura por nombre de material
   (`tex_for(role, matname)`) y remap UV [-1,1] para FN/S8.
5. **Reemplazar naves V1/V3** por coches reales de SR: candidatos en
   `/tmp/sr/data/cars`: HI (hatch), OT (sedan), TU, TW, HR, MO, O, U6, U8,
   UV, Y7, BV, BE, FR4 (27 disponibles; elegir los 2 con mejor
   preview/estado y licencia documentada). Actualizar LICENSES.md.
6. **Sonidos de motor reales (opcional pero deseado)**: VDrift trae
   `engine.wav` por coche (ej. `/tmp/vdcars/TL2/engine.wav`). Agregar a
   `src/audio_sys.c` un modo "WAV con pitch por RPM" como alternativa al
   sintetizador (mantener el procedural como fallback). Cuidado con
   licencias GPL del dato: documentar en LICENSES o docs.
7. **Escala y camara** (`src/model.c`): coche con tamano coherente con la
   pista (objetivo: largo ~4.4 m en unidades del juego, comparar con el
   ancho de via de las pistas actuales) y camara de persecucion mas cerca
   (reducir distancia/altura ~25-35%). Verificar con capturas carsnap y
   dejar el "antes/después" en `docs/verificacion/`.
8. **Verificacion final**: `python3 tools/cars/check_glb.py assets/cars/`,
   smoke test de 25 s (ver SANDBOX_LIMITACIONES #2), galeria carsnap de
   los 14 coches, y tabla de veredictos actualizada en
   `docs/HALLAZGO_UV_VFLIP.md` o informe.

Regla de oro de A: **ninguna decision de textura basada en renders de
sandbox de orientacion V** sin antes completar el punto 1.

## Agente C — Sistemas (guardado, economia, garaje, vinilos)

Estado real del codigo que C encontrara (verificado hoy):

- `src/parts.c` YA tiene el catalogo de piezas con datos reales de VDrift/SR
  (motores con curva de par, cajas con relaciones, chasis, neumaticos,
  frenos) y `PartsCompose(CarSpec*, const CarBuild*)` ya compone la fisica
  desde un build. `PartsPowerHp/PartsMassKg/PartsLayout` ya dan stats.
- NO existe ningun sistema de guardado (cero SaveFileText/SaveFileData en
  src/): opciones, remapeo de input y dictamenes del visor sobreviven cada
  uno a su manera o no sobreviven.
- El color de carroceria ya existe (tecla C en el juego) pero no se guarda.
- El README promete pegatinas PNG (ImageDraw + UpdateTexture) sin
  implementacion todavia.

Orden de trabajo (cada item depende del anterior, 1 commit por item):

1. **`src/save.c` — el cimiento.**
   - Archivo unico, texto plano tipo INI versionado (`ver=1`), mismo
     espiritu que `build/cars_verdicts.txt`: secciones `[money]`,
     `[options]`, `[input]`, `[car:<id>]`, `[record:<track>]`. C99 puro.
   - Ruta: seguir la convencion del visor (`build/`) o XDG
     (`$XDG_DATA_HOME/1th-finishline/`); decidir y documentar.
   - API `Save_Load/Save_Save/Save_Autosave` + getters/setters tipados.
   - Migrar de inmediato: opciones, remapeo de input, dictamenes.
   - Autosave al cambiar cualquier cosa.
2. **`src/economy.c` — economia.** Precios estaticos en C (sin data
   files). Ganancias: carrera por posicion, vuelta limpia, puntos de drift
   (el drift YA se mide en car.c). Solo se gana via
   `Economy_Add(reason, amount)` que escribe en save.
3. **Garaje (`src/garage.c`) esqueleto minimo primero:** coches del
   jugador (al inicio 1 coche gratis), por coche: color persistido, build
   por categoria con el catalogo existente de parts.c, stats
   antes/despues con los getters de parts.c, vender al 50%.
4. **Piezas jugables:** 2-3 builds por categoria (calle/deportiva/carrera)
   como variantes del dato ya existente (multiplicadores de par, masa,
   agarre). Cambiar build = PartsCompose = fisica distinta gratis.
   Bloquear builds no comprados.
5. **Tienda:** pestanas coches (catalogo = GLB en assets/cars, precio por
   entrada) y piezas. Coche no comprado no aparece en el garaje. Reusar
   widgets de ui_core.
6. **Vinilos custom (`src/vinyl.c`) — diseño concreto:**
   - Carpeta escaneada con LoadDirectoryFiles (`vinyls/` del juego y en
     datos de usuario); el usuario suelta PNGs ahi.
   - Composicion en CPU sobre la textura ALBEDO del GLB
     (ReadTexturePixels -> blend RGBA de capas -> UpdateTexture). Coste
     cero en runtime: solo se recompone al editar. Tope 1024x1024.
   - Editor minimo por teclado (posicion flechas, escala PGUP/PGDN,
     rotacion Q/E), lista de capas, persistido por coche en save.
   - Validar el compositor con captura carsnap ANTES de hacer UI fina.
7. **Records locales:** mejor vuelta por pista+coche en save, mostrada en
   el selector de pista y en HUD fin de vuelta.

Alcance realista de una noche: 1-5 completos. El 6 como prototipo
funcional del compositor aunque la UI sea burda; pulir queda para la
sesion siguiente. El 7 si sobra tiempo.

Regla de oro de C: **save.c primero, nada de UI sin estado persistido
detras**.

## Agente B — Mundo abierto (terreno, touge, ciudad)

Orden de trabajo:

1. **Leer primero** `src/track_model.c`, `src/track.c`, `src/route.c`,
   `src/decor.c` y `tools/` (los conversores de pistas TORCS) para entender
   el sistema actual: GLB con texturas embebidas, altura por raycast,
   pendiente por diferencias finitas, mascaras .road/.rail por indice de
   malla, salida sobre asfalto.
2. **Diseño del mundo** (escribir `docs/MUNDO_ABIERTO.md` ANTES de codificar):
   - Mundo por regiones dentro de un solo heightmap grande generado por
     codigo (splines de carretera talladas sobre el terreno, no al reves).
   - Region 1: montaña touge (2-3 passes con horquillas, desnivel 300-600 m).
   - Region 2: ciudad (manzanas, cruces en retícula, calles anchas).
   - Region 3: conectores (carretera rural costera/rural entre ambas).
   - Chunking: terreno en tiles (ej. 256x256 m) para culling; niebla para
     acortar draw distance en el Celeron.
   - Presupuesto: < 250k tris visibles, 1 textura atlas horneada por chunk,
     cero PBR.
3. **Prototipo minimo primero**: 1 solo tile con carretera spline tallada +
   colision + spawn sobre asfalto, integrado al selector de pistas como
   "Mundo (prototype)". Solo despues de eso escalar a la region touge.
4. **Ciudad**: reticula de calles + decor (reusar conos/cajas de
   `assets/decor/` y generacion por codigo; edificios low-poly con ventanas
   en la textura horneada).
5. **Integracion**: nuevas entradas en el selector (src/menu.c o select.c,
   dueño B), minimapa/captura como las pistas actuales.
6. **Verificacion**: smoke test 25 s, capturas de cada region en
   `docs/verificacion/mundo/`, y medicion de tris visibles (F1 telemetria
   o trace de raylib en logs).

Regla de oro de B: **primero el prototipo de 1 tile funcionando end-to-end
(spawn, altura, colision, camara), luego expandir**. No construir el mundo
completo sobre un sistema que aun no carga.

## Cadencia y entregables de la noche

- Commits pequenos y frecuentes (1 unidad de trabajo = 1 commit), push
  continuo a la rama propia.
- Al amanecer: cada agente deja en su PR un comentario con: que quedo hecho,
  que quedo pendiente, comandos de verificacion ejecutados y su resultado.
- El usuario verifica visualmente en maquina real (la ultima palabra SIEMPRE
  es del usuario, especialmente en texturas/orientacion).
