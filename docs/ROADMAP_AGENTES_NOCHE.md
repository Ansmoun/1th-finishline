# Hoja de ruta: trabajo nocturno con 2 agentes en paralelo

Contrato de coordinacion para dos agentes autonomos trabajando en simultaneo.
Antes de empezar, AMBOS deben leer:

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
| `src/menu.c`, `src/select.c`  | B     | A no toca UI de pistas; si A necesita UI de coches, avisar en PR y coordinar |
| `src/main.c`                  | AMBOS | solo sumar 1 linea de init si es imprescindible; resolver conflicto con rebase |
| `assets/tracks/**`            | B     | |
| `docs/`                       | AMBOS | archivos distintos, nunca editar el mismo .md |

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
