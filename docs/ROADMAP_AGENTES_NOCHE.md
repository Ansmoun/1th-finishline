# Hoja de ruta: 3 agentes x 8 horas (ALFA, BRAVO, OMEGA)

> **⚠️ OBSOLETO COMO PLAN ACTIVO (2026-12-04).** Este documento es
> histórico: describe la PRIMERA noche de agentes y su reparto en 3 roles.
> La realidad fue otra: OMEGA nunca corrió como agente y BRAVO absorbió su
> alcance (save, economía, records). Los roles vigentes son **ALFA y OMEGA**
> (`ia-read/DIRECCION.md` §3), con tipos de sesión pasiva/activa (§4) y la
> política de main de §6. Lee esto solo para contexto de decisiones
> anteriores (tabla de propiedad, reconstrucción del entorno). NO lo uses
> como plan de trabajo.

Plan de trabajo nocturno: cada agente es un programador experto con una
sesion de 8 horas. 24 horas totales de ingenieria. Este documento es el
contrato: que hace cada uno, en que orden, con que prioridad, y como no
chocan entre si.

Antes de empezar, LOS TRES deben leer:

1. `README.md` (objetivo: C puro + raylib, corre en Celeron 847 / OpenGL 3.3,
   geometria generada por codigo, cero PBR, cero postproceso).
2. `docs/SANDBOX_LIMITACIONES.md` (DrawText no pinta en sandbox, R/B
   intercambiados, screenshots Y-flip, VS_HINT segfault).
3. `docs/HALLAZGO_UV_VFLIP.md` (diagnostico de texturas: hay UN test
   decisivo pendiente que bloquea a ALFA).
4. `docs/INFORME_CARS_MIDPOLY.md` y `assets/cars/LICENSES.md`.

## Prioridad global del tropo (por que este orden)

1. **ALFA primero cierra el diagnostico UV** porque todo su trabajo de
   texturas (y la verificacion visual de BRAVO y OMEGA sobre coches)
   depende de saber si el sandbox invierte V. Sin esto, cualquiera puede
   "arreglar" texturas que en maquina real quedan rotas.
2. **OMEGA empieza por save.c** porque economia/garaje/tienda/vinilos sin
   persistencia son juguetes; con save.c solo, el juego ya gana.
3. **BRAVO empieza por un prototipo de 1 tile** (no el mundo entero) porque
   un sistema que aun no carga altura/colision no puede escalarse.
4. La escala del coche y la camara (ALFA, hora 1) se hacen temprano: BRAVO
   disenia el ancho de via y el mundo contra esa escala, y es de las
   quejas del usuario mas baratas de arreglar.
5. El garaje de OMEGA lee el catalogo de `assets/cars/` dinamicamente (no
   IDs fijos) para no romperse cuando ALFA regenere o reemplace coches.

## Agentes y ramas

| Agente | Rama                         | PR          | Mision |
|--------|------------------------------|-------------|--------|
| ALFA   | `vibe/alfa-assets-<slug>`    | nuevo draft | coches, texturas, luces, sonidos, escala/camara |
| BRAVO  | `vibe/bravo-world-<slug>`    | nuevo draft | mundo abierto: terreno, touge, ciudad |
| OMEGA  | `vibe/omega-systems-<slug>`  | nuevo draft | save, economia, garaje, piezas, tienda, vinilos |

Base: la cabeza de `vibe/touge-assets`. Rebase al empezar. Prohibido
force-push y tocar la rama del otro.

## Reconstruccion del entorno (el sandbox es efimero)

Los datos fuente usados hasta ahora vivian en `/tmp` de una sesion anterior
y puede que ya no existan. Si faltan, re-descargar SOLO con git/pip:

- Datos SR (coches Ogre, 27 coches):
  `git clone --depth 1 https://github.com/StuntRally/stunt-rally /tmp/sr`
  (coches en `data/cars/`; previews en `data/cars/_previews/`).
- Datos VDrift (5 coches JOE): el SVN oficial no es git; buscar espejo
  "vdrift-data github mirror". Si no hay espejo usable, continuar con los
  GLB ya commiteados en `assets/cars/` y documentarlo.
- raylib para compilar: `RAYLIB_BASE` (ver README); en sandbox se usaba un
  clon en `/workspace/raylib-src-6`.
- Xvfb/renderer software para smoke: ver `docs/SANDBOX_LIMITACIONES.md`.
- NOTA: sin wget/curl; todo via git/pip. Los assets convertidos ya estan
  commiteados en `assets/cars/`.

## Tabla de propiedad de archivos (no cruzar la linea)

| Archivo/directorio | Dueño | Nota |
|---|---|---|
| `tools/cars/**` | ALFA | conversores |
| `assets/cars/**` | ALFA | GLB + LICENSES.md |
| `src/model.c`, `src/car.c` | ALFA | escala/camara incluidos |
| `src/audio_sys.c` | ALFA | soporte WAV de motor |
| `src/track_model.c`, `src/track.c`, `src/route.c`, `src/decor.c` | BRAVO | terreno/mundo |
| `assets/tracks/**` | BRAVO | |
| `src/save.c`, `src/economy.c`, `src/garage.c`, `src/vinyl.c` (+.h) | OMEGA | sistemas nuevos |
| `src/parts.c` | OMEGA | extender con builds multiples |
| `src/common.h`, `src/main.c` | OMEGA | GameState y hooks (ALFA/BRAVO solo leen) |
| `src/options.c` | OMEGA | persistir opciones y remapeo |
| `src/hud.c` | OMEGA | solo mostrar dinero/ganancias |
| `src/select.c` | BRAVO + OMEGA | BRAVO: pista; OMEGA: coche/garaje; secciones separadas |
| `src/menu.c` | BRAVO + OMEGA | BRAVO: submenu pistas; OMEGA: garaje/tienda |
| `docs/` | LOS TRES | archivos distintos, nunca editar el mismo .md |

Puntos de acoplamiento y resolucion:

- `common.h`/`main.c` son de OMEGA. Si ALFA/BRAVO necesitan un estado o
  hook, lo piden en su PR y OMEGA lo integra en su rebase final.
- OMEGA rebasea ULTIMO (los estados nuevos de main pueden romper la
  compilacion de los otros si rebasean primero sin OMEGA).
- `src/model.c` es de ALFA pero OMEGA lo consume (lista de coches): ALFA
  solo edita entradas de `g_modelPaths`/`g_modelNames`, nunca reordena ni
  borra indices; OMEGA nunca hardcodea indices de coche.
- Si un cambio exige tocar archivo ajeno: NO tocarlo; anotarlo en el PR
  como "necesita coord".

---

# ALFA — Assets (coches, texturas, luces, sonidos, escala)

Mision: que los 14 coches se vean correctos en maquina real, con luces,
tamanio coherente con la pista y camara bien; sonido de motor real
opcional. La ultima palabra visual es del USUARIO.

Prioridades: P0 = diagnostico UV + regeneracion + escala/camara.
P1 = luces, S8, reemplazo de naves. P2 = sonidos, pulido, docs.

## Plan horario (8 h)

**H0-H1. Cerrar el diagnostico UV (P0, bloquea todo lo demas).**
- Implementar toggle debug F7 en el shader del coche: uniform `uvFlipV`
  (`v = 1.0 - v`) en `src/model.c`. Compilar, captura carsnap con y sin
  flip, dejar preparado para que el USUARIO decida en su maquina (10 s).
- Test carsnap3: marcadores de mundo (esfera roja arriba/+Y, azul en
  suelo; roja frente -Z, azul cola +Z) para verificar numericamente la
  orientacion de la captura guardada y cerrar el misterio RLSW.
- Escribir el veredicto en `docs/HALLAZGO_UV_VFLIP.md` y marcar la tabla
  de pendientes. NO regenerar nada antes de esto.
- H1.0-H1.5: **escala del coche y camara** (`src/model.c`, P0): largo
  objetivo ~4.4 m en unidades del juego (comparar con ancho de via de las
  pistas actuales), camara de persecucion 25-35% mas cerca. Capturas
  antes/despues en `docs/verificacion/`. AVISAR a BRAVO del factor final
  (comentar en su PR la escala elegida).

**H1.5-H3.5. Regenerar coches VDrift (P0).** ae86, s2000, e30m3, rx7fd,
r32: convencion UV resultante, rines espejados por lado, bake de
`brake.png` como piloto/freno, luces frontales/pilotos compuestas en el
bake (los .car declaran secciones de luces). Veredicto por coche en la
tabla del hallazgo. Cristales: brz necesita cristales del tamano correcto
y sin transparencia total (ya existe smoked_texbuf; revisar escala de la
malla glass).

**H3.5-H5. SR fixes (P1).** En este orden de impacto:
- FN: remap UV [-1,1] + CAR_PAINT verde (leer `cars.txt` de SR).
- S8 (sr_58): textura por nombre de material (`tex_for(role, matname)`)
  y remap UV [-1,1]; verificar que vuelvan paragolpes/zocalo/union de
  cristales que hoy desaparecen.
- XZ: trozos negros en llantas + luces grises.
- SZ/LK4: detalles blancos que deben ser negros/oscuros (mapeo de
  material).

**H5-H6. Reemplazar naves V1/V3 (P1).** Elegir 2 coches reales de
`/tmp/sr/data/cars` (candidatos: HI hatch, OT sedan, TU, TW, HR, MO, O,
U6, U8, UV, Y7, BV, BE, FR4) segun preview y licencia. Actualizar
`g_modelPaths`/`g_modelNames` SIN reordenar indices, LICENSES.md y parts.c
avisa a OMEGA si cambia el catalogo de piezas. Borrar `sr_v1.glb`/`sr_v3.glb`
solo cuando los sustitutos esten verificados.

**H6-H7. Sonido de motor real (P2, deseado).** VDrift trae `engine.wav`
por coche. Modo "WAV con pitch por RPM" en `src/audio_sys.c` como
alternativa al sintetizador (procedural queda como fallback). Documentar
licencia GPL del dato en LICENSES o docs. Si el WAV no carga, NO romper
audio actual.

**H7-H8. Verificacion final y entregables (P0 de cierre).**
- `python3 tools/cars/check_glb.py assets/cars/` limpio.
- Smoke test 25 s (SANDBOX_LIMITACIONES #2).
- Galeria carsnap de los 14 coches en `docs/verificacion/`.
- Tabla de veredictos actualizada + informe en el PR.

## Criterios de aceptacion ALFA
- Ninguna decision de textura basada en renders de sandbox sin el
  veredicto UV de H0-H1.
- Todo GLB nuevo pasa check_glb y carga en el juego (smoke).
- LICENSES.md actualizado por cada coche nuevo/reemplazado.
- El usuario verifica visualmente; lo que el usuario marque roto, vuelve
  a la cola con su nota.

---

# BRAVO — Mundo abierto (terreno, touge, ciudad)

Mision: el primer mundo abierto jugable del proyecto: 1 tile prototipo
funcionando end-to-end, luego region touge y sector ciudad, integrados al
selector de pistas. Presupuesto duro: Celeron 847.

Prioridades: P0 = prototipo 1 tile + altura/colision/spawn. P1 = region
touge jugable. P2 = ciudad, conectores, decor, minimapa.

## Plan horario (8 h)

**H0-H1. Leer y disenar (P0).**
- Leer `src/track_model.c` (altura por raycast, pendiente por diferencias
  finitas, mascaras .road/.rail por indice de malla, salida sobre
  asfalto), `src/track.c`, `src/route.c`, `src/decor.c` y los conversores
  de TORCS en `tools/`.
- Escribir `docs/MUNDO_ABIERTO.md` ANTES de codificar: mundo por regiones
  en un heightmap grande generado por codigo; carreteras como splines
  TALLADAS sobre el terreno (no el terreno sobre las carreteras); chunking
  en tiles ~256 m con culling; niebla para acortar draw distance;
  presupuesto < 250k tris visibles, 1 atlas horneado por chunk, cero PBR.
  Incluir el plano de regiones: touge (2-3 passes, desnivel 300-600 m),
  ciudad (reticula), conector rural.
- Pedir a ALFA (comentario en PR) la escala final del coche para fijar
  ancho de via.

**H1-H3. Prototipo 1 tile (P0, end-to-end).**
- Generador en `tools/world/` (mismo patron que los conversores de
  coches): heightmap por codigo (ruido/splines), carretera spline tallada
  (corte y terraplen), asfalto con textura horneada, chunk GLB con
  textura embebida.
- Integracion minima: cargar como pista "Mundo (prototype)" con altura,
  colision de vallas/muros si aplica y spawn orientado sobre el asfalto.
- Verificar con smoke + capturas: coche recorre 400 m sin atravesar el
  suelo ni flotar.
- NO escalar a nada mas hasta que esto funcione completo.

**H3-H5. Region touge jugable (P1).**
- Montana con 2-3 passes: splines con horquillas, desnivel 300-600 m,
  taludes y muros de contencion en los bordes, decor ligero (postes,
  vallas, arboles low-poly por codigo o assets/decor existente).
- Salida/metas por pass, sentido unico montana abajo estilo touge.
- Presupuesto de tris medido (telemetria F1 o logs de raylib): documentar
  el numero por chunk.

**H5-H7. Sector ciudad (P2 si el tiempo aprieta, P1 deseado).**
- Retícula de calles (manzanas 60-80 m), cruces, edificios low-poly con
  ventanas en la textura horneada, aceras y farolas como decor.
- Colision de edificios via mascara de mallas (patron .rail existente).
- Conector rural ciudad<->montana (carretera con collados).

**H7-H8. Integracion y entregables.**
- Entradas en el selector con captura y datos (patron de las 9 pistas
  actuales), minimapa/captura por region.
- Smoke 25 s, capturas de cada region en `docs/verificacion/mundo/`,
  medicion de tris visibles por region en MUNDO_ABIERTO.md.

## Criterios de aceptacion BRAVO
- El prototipo de 1 tile es INDESPENSABLE; sin el, nada de lo demas cuenta.
- Todo chunk carga con el sistema actual de pistas (raycast de altura OK).
- Presupuesto de rendimiento cumplido y medido, no estimado.
- Documento MUNDO_ABIERTO.md con decisiones y numeros.

---

# OMEGA — Sistemas (save, economia, garaje, piezas, tienda, vinilos)

Mision: la capa de progresion del juego, construida sobre el catalogo de
piezas que YA existe en `src/parts.c`.

Prioridades: P0 = save.c + economia + garaje minimo. P1 = piezas jugables
+ tienda. P2 = vinilos (prototipo de compositor), records.

## Plan horario (8 h)

**H0-H1.5. `src/save.c` — el cimiento (P0).**
- Archivo unico, texto plano tipo INI versionado (`ver=1`), espiritu
  `build/cars_verdicts.txt`: secciones `[money]`, `[options]`, `[input]`,
  `[car:<id>]`, `[record:<track>]`. C99 puro, sin dependencias.
- Ruta: decidir entre `build/` (convencion del visor ya existente) o XDG
  (`$XDG_DATA_HOME/1th-finishline/`); documentar la decision.
- API `Save_Load/Save_Save/Save_Autosave` + getters/setters tipados.
- Migrar de inmediato: opciones, remapeo de input, dictamenes del visor
  (compatibilidad con lo ya guardado).
- Autosave al cambiar cualquier cosa. Escritura atomica (tmp + rename).
- Nuevo GameState de garaje/tienda en `common.h` + hooks en `main.c`
  (archivos propios de OMEGA: hacerlos aqui de una vez para no romper a
  los otros despues).

**H1.5-H2.5. `src/economy.c` (P0).**
- Precios estaticos en C (sin data files). Ganancias: carrera por
  posicion, vuelta limpia, puntos de drift (el drift YA se mide en
  car.c como metrica FX: convertirlo en dinero es barato).
- Unica via de entrada `Economy_Add(reason, amount)` que escribe en save.
- Mostrar dinero en HUD (`hud.c`, solo lectura).

**H2.5-H4. Garaje minimo (`src/garage.c`) (P0).**
- Lista de coches del jugador (inicio: 1 coche gratis) leyendo el
  catalogo de `assets/cars/` dinamicamente (LoadDirectoryFiles sobre el
  directorio; NUNCA indices fijos de `g_modelPaths`).
- Por coche: color persistido (la tecla C ya existe, ahora se guarda),
  build por categoria usando el catalogo de parts.c, stats
  antes/despues (`PartsPowerHp/PartsMassKg/PartsLayout` ya existen),
  vender al 50%.
- UI con widgets de `ui_core` (fondos/paneles ya hechos).

**H4-H5.5. Piezas jugables (P1).**
- Extender parts.c: 2-3 builds por categoria (calle/deportiva/carrera)
  como variantes del dato ya existente (multiplicadores de par, masa,
  agarre). Cambiar build = PartsCompose = fisica distinta gratis.
- Builds bloqueados hasta comprarlos. Estado por coche en save.
- Coordinar con ALFA si cambia el catalogo de piezas al reemplazar naves
  (V1/V3 son "Prototipo SR" con motor electrico: si los sustitutos son
  coches reales, sus piezas deben existir).

**H5.5-H6.5. Tienda (P1).**
- Pestanas: coches (catalogo = GLB en assets/cars, precio por entrada) y
  piezas. Coche no comprado no aparece en el garaje. Compra = debito +
  alta en save.

**H6.5-H7.5. Vinilos — prototipo del compositor (`src/vinyl.c`) (P2).**
- Carpeta escaneada con LoadDirectoryFiles (`vinyls/` del juego y en
  datos de usuario); el usuario suelta PNGs ahi.
- Composicion en CPU sobre la textura ALBEDO del GLB (ReadTexturePixels
  -> blend RGBA de capas -> UpdateTexture). Coste cero en runtime: solo
  se recompone al editar. Tope 1024x1024.
- Editor minimo por teclado (posicion flechas, escala PGUP/PGDN, rotacion
  Q/E), lista de capas, persistido por coche en save.
- Validar el compositor con captura carsnap ANTES de hacer UI fina. Si
  ALFA cambia texturas base, los vinilos siguen funcionando (componen
  sobre la albedo nueva).
- La UI fina queda EXPLICITAMENTE para la sesion siguiente.

**H7.5-H8. Records + entregables (P2).**
- Mejor vuelta por pista+coche en save, mostrada en selector (seccion de
  OMEGA) y HUD fin de vuelta.
- Smoke 25 s, comment en PR con: hecho/pendiente, comandos ejecutados,
  formato del save documentado en `docs/SISTEMAS.md`.

## Criterios de aceptacion OMEGA
- Nada de UI sin estado persistido detras: save.c primero.
- El juego arranca sin save y crea uno nuevo sin crash (primera ejecucion).
- Un save corrupto o de version vieja no tira el juego (fallback seguro).
- Sin save, el juego se comporta como hoy (regresion cero).

---

## Cadencia y entregables de la noche (LOS TRES)

- Commits pequenos y frecuentes (1 unidad = 1 commit), push continuo a la
  rama propia. Nunca dejar trabajo no-pusheado (el sandbox es efimero).
- Al terminar las 8 h: comentario en el PR con que quedo hecho, que
  quedo pendiente, comandos de verificacion ejecutados y resultado.
- El USUARIO verifica visualmente en maquina real y su palabra define la
  cola de la sesion siguiente (especialmente texturas/orientacion).
- Regla de oro compartida: primero lo que bloquea (ALFA: UV; BRAVO: 1
  tile; OMEGA: save), luego contenido, nunca al reves.
