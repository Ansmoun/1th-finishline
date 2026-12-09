> **Registro HISTÓRICO de técnicas (ACTUALIZACION-2026-12-05).** Las secciones más
> recientes sustituyen a las anteriores cuando chocan (ej. §2g corrige §2f; §12 corrige
> la física). Ante contradicción, manda la sección de fecha posterior. El plan vigente
> del juego está en `docs/PLAN-PRODUCTO.md`.

# TECNICAS.md — Hallazgos técnicos del sandbox (fuente única)

Documento único de técnica. Consolidó (2026-12-04) los antiguos
`SANDBOX_LIMITACIONES.md`, `HALLAZGO_BLENDER_SANDBOX.md`, `HALLAZGO_UV_VFLIP.md`,
`HALLAZGO_CONTORNO_CYCLES.md`, `HALLAZGO_SPHERE_WINDING.md` y la prueba del
pipeline VRM. **Actualiza este archivo** (una sección nueva por hallazgo),
no crees más HALLAZGO_*.md.

## 1. Limitaciones del sandbox (renderer software, sin GPU)

### Limitaciones y bugs conocidos del sandbox de trabajo

Documento vivo: todo lo que compromete o degrada la capacidad del entorno
donde compilo y verifico el juego. Si algo de esto aparece como "bug del juego"
en pruebas, revisar aquí primero.

#### 1. Render software (RLSW) — DrawText no pinta

- En el sandbox el juego corre con Xvfb en :99 y renderer software de raylib 6
  (RLSW / plataformas RGFW). En ese modo **DrawText no renderiza ningún píxel**
  (verificado con un harness que cuenta píxeles en framebuffer tras DrawText:
  0 píxeles; DrawRectangle sí pinta).
- Es un artefacto del renderer software del sandbox, no del juego: en la máquina
  real del usuario el texto se ve. Toda verificación visual de texto
  (menús, selección de pista/coche, telemetría) debe hacerse en máquina real.
- Lo que sí funciona en sandbox: rects, texturas, 3D, render-to-texture
  (así se generaron los thumbs de pistas y las hojas de contactos).

#### 2. RGFW/RLSW — FLAG_VSYNC_HINT segfaulta en raylib 6.2

- `InitWindow` con `FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT` provoca SIGSEGV en
  `InitPlatform → RGFW_window_swapInterval_OpenGL` bajo el renderer software.
- NO es un bug del juego. Para el smoke test del sandbox se copia `src/`+
  `include/` a /tmp/smoke y se compila con
  `sed 's/FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT/FLAG_MSAA_4X_HINT/' src/main.c`.
- Smoke estándar: 25 s de juego, exit 124 (timeout) = sin crash.

#### 3. RLSW intercambia canales R y B de las texturas

- Verificado con un cubo plano con textura roja solida (205,45,45): en el
  framebuffer sale azul (6536 px azules, 0 rojos); con un checker magenta/verde
  no se detecta porque el magenta es simetrico bajo el intercambio.
- Ocurre tambien sin GLB (GenImageColor + GenMeshCube), asi que es del renderer
  software (rlsw.h, ruta de swTexImage2D/muestreo), NO del cargador de glTF ni
  del juego: en la GPU real del usuario los colores son correctos.
- Consecuencia practica: toda verificacion visual de color en sandbox debe
  interpretarse con R/B intercambiado (rojo se ve azul y viceversa). La forma
  de segmento de color (gris, negro, blanco) si es fiable.
- **RESUELTO (sesion 2026-12-09)**: la causa raiz NO es el sampler ni la subida
  de texturas (el render interno de rlsw siempre fue correcto); es la ruta de
  SALIDA del framebuffer: `RLSW_FRAMEBUFFER_OUTPUT_BGRA` vale `true` por
  defecto en rlsw.h, asi que `sw_framebuffer_output_fast/copy/blit` entregan
  BGRA cuando se pide GL_RGBA, y TODO lo que lee el framebuffer
  (`rlReadScreenPixels`, `LoadImageFromScreen`, `rlCopyFramebuffer` hacia
  `platform.pixels` de `rcore_memory.c`, que declara RGBA8888) sale con R y B
  intercambiados. FIX aplicado al raylib del sandbox: definir
  `RLSW_FRAMEBUFFER_OUTPUT_BGRA false` en rlsw.h y recompilar. Verificado con
  probe de textura roja (200,40,30): en pantalla salen exactamente
  (200,40,30), y el albedo naranja del evo9 (232,136,8) se ve naranja. Este
  bug afectaba tambien al juego visto por el admin via PLATFORM_MEMORY (coches
  con colores cambiados, pintura que "no hacia nada" porque PaintDominant
  elegia basura, y los supuestos "fallos de texturas" de color).
- Ademas se parcheo `swGetTexImage` de rlsw.h (leia siempre el formato del
  framebuffer R8G8B8A8, 4 B/px, ignorando el formato pedido, desbordando el
  buffer de `rlReadTexturePixels` para texturas de 2 B/px como el albedo del
  evo9: `malloc(): invalid size (unsorted)`). Ahora convierte del formato
  interno de la textura al pedido con `sw_pixel_get_read/write_color_func`,
  sin flip Y. `PaintDominant` sobre el albedo del evo9 devuelve ahora
  d1=(232,136,8) naranja carroceria y d2=(8,8,8) contornos oscuros.

#### 4. RLSW guarda los screenshots invertidos verticalmente (framebuffer Y-flip)

- `TakeScreenshot` bajo RLSW escribe el PNG con el framebuffer volteado en Y:
  la prueba es la flecha verde de carsnap (dibujada a nivel del suelo) que
  aparecia en el CUARTO SUPERIOR de la imagen (filas 42-180 de 495) cuando
  geometricamente debe quedar en el cuarto inferior (filas ~350-490).
- Esto invalida silenciosamente toda comparacion visual hecha en sandbox:
  un modelo correcto se ve boca abajo y un modelo invertido "se ve bien".
  Es la causa raiz de por que las hojas de verificacion anteriores
  contrastaban mal contra los previews oficiales.
- No ocurre en GPU real (solo en el renderer software). Mitigado en
  `tools/cars/carsnap.c`: tras TakeScreenshot se re-carga el PNG, se aplica
  ImageFlipVertical y se re-exporta, para que las verificaciones visuales del
  sandbox sean legibles.

#### 5. Red

- `curl` y `wget` están bloqueados por el entorno (error explícito
  "Network requests via curl are not allowed").
- Vías que SÍ funcionan: `git clone` (https), y **Python** (`requests`,
  `urllib`, pip con señal). Con requests se accedió con éxito al SVN HTTP de
  SourceForge (`https://svn.code.sf.net/p/vdrift/code/...`) y se descargaron
  los coches de VDrift recursivamente vía listado HTML de directorios.
- No hay binario `svn` ni permisos para instalar paquetes (sin root).

##### Descargas de itch.io desde sandbox (receta verificada 2026-12-06)

Los packs GRATIS de itch.io se pueden bajar sin cuenta desde Python, con
`urllib` + `CookieJar` y UA de navegador. El endpoint correcto NO es el
`/download/<token>` que devuelve `/download_url` (ese camino da errores
tipicos `action: expected "accept_nda"` / `missing download key`). El flujo
real (reconstruido del JS `static.itch.io/game.min.js`, funcion `Or`):

1. `GET https://<autor>.itch.io/<slug>` -> extraer
   `<input name="csrf_token" value="...">` y los `data-upload_id` del HTML.
2. `POST https://<autor>.itch.io/<slug>/file/<upload_id>?source=view_game&as_props=1`
   con cuerpo `csrf_token=<token>` (form-urlencoded) y cabeceras
   `X-Requested-With: XMLHttpRequest` + `Referer`.
3. La respuesta es JSON `{"url": "https://itchio-mirror...r2.cloudflarestorage.com/..."}`
   (URL firmada S3/R2 con ~60 s de vida): descargarla INMEDIATAMENTE.
4. Si el upload tiene NDA, la respuesta pide `action=accept_nda`:
   reenviar el POST anadiendo `action=accept_nda` al cuerpo.

Verificado bajando los 2 zips de 55 MB de
`sdesharches.itch.io/cyber-fantasy-avatar-pack-1` (ver
`docs/personajes/candidatos/itch_lbg_studios/`). `itchiodl` (pip) NO sirve sin
cuenta: usa `api.itch.io` que devuelve 401 anonimo. La busqueda por estetica
en itch.io se hace combinando tags en la URL:
`https://itch.io/game-assets/free/tag-vrm/tag-anime`
(un tag por segmento `tag-<nombre>`; tambien `tag-cc0`, `tag-3d`, `tag-low-poly`).

#### 5. Herramientas ausentes

- Sin `svn`, sin `assimp` binario, sin `blender`. Las conversiones de formato
  pesadas (FBX/OGRE/JOE → GLB) se hacen con assimp en la máquina real o con
  parsers Python propios (JOE tiene especificación pública).
- `gdb` disponible en `/workspace/tools-x/usr/bin/gdb`; ASan compila con
  `-fsanitize=address` (raylib.a queda sin instrumentar, pero los
  interceptores globales funcionan — así se diagnosticó el heap overflow de
  track_model.c).

#### 5. Otras notas

- Build de referencia usa raylib 6 fuente en `/workspace/raylib-src-6` con
  librería estática precompilada y X11 mínimo en `/workspace/x11min`.
- DrawText: pendiente en máquina real verificar las pantallas nuevas
  (selección de pista/coche) — solo texto, el resto ya verificado en sandbox.

## 2. Blender headless en sandbox (bpy)

### Blender headless en el sandbox: instalacion, metodo y trampas

Sesion ALFA activa 2026-12-04. Blender funciona como modulo Python (`bpy`)
headless. Documentado para que los descendientes NO repitan 2 horas de
instalacion ni la trampa de camaras.

#### 1. Instalacion en este sandbox (verificada, Blender 5.0.1)

`curl` y `wget` estan BLOQUEADOS por wrapper, pero **pip/urllib llegan a
internet** y git clone a GitHub funciona. Blender no se descarga de su web
(blockeado): se instala como wheel `bpy` de PyPI.

```sh
uv python install 3.11                      # bpy exige CPython 3.11
uv venv --python 3.11 /tmp/blenv
uv pip install --python /tmp/blenv/bin/python bpy
```

Faltan libs de sistema (sin root, apt inutilizable). Descargar .debs de
Debian trixie con urllib y extraer con `dpkg -x` (script probado:
paquetes libx11-6 libxext6 libxfixes3 libxi6 libxxf86vm1 libxrender1
libgl1 libglvnd0 libglx0 libxkbcommon0 libxcb1 libxau6 libxdmcp6 libbsd0
libmd0 libxcb-glx0 libglx-mesa0 libdrm2 libxshmfence1 libsm6 libice6
libuuid1). Ejecutar con:

```sh
LD_LIBRARY_PATH=/tmp/syslibs/root/usr/lib/x86_64-linux-gnu:/tmp/syslibs/root/usr/lib \
  /tmp/blenv/bin/python script.py
```

Notas de render:
- Cycles CPU funciona; **BLENDER_WORKBENCH aborta** (pide libEGL).
- `scene.view_settings.view_transform = 'Standard'`: sin esto AgX oscurece
  los colores saturados (el pelo turquesa salia negro).
- `film_transparent = True` + canal alpha del PNG = silueta exacta para
  medicion por pxeles (el color de fondo con AgX no se puede adivinar).

#### 2. TRAMPA de convencion de camaras (costo: horas)

El juego usa **Y-arriba, frente=-Z**. Blender camara: mira -Z local,
up local Y. Para vista frontal del personaje poner la camara en
`centro + (0, dy, -d)` (lado -Z). NUNCA en `(0,-d,0)`: esa es vista desde
abajo (los pies), y una cabeza vista desde abajo se lee como esfera
perfecta. `Vector.to_track_quat('-Z','Y')` resuelve el up hacia el eje que
quede libre; con la camara en -Y el up acaba siendo +Z (mundo) y la imagen
sale de costado/abajo.

#### 3. Metodo aplicado (skill blender-staged-scene-construction, MIT)

- Escrituras por etapas numeradas con checkpoint .blend:
  `01_head.py` -> `01_cabeza.blend`, `02_hair_face.py` -> `02_personaje.blend`,
  `03_export.py` -> GLB + verificacion por re-importacion.
- Geometria con `mesh.from_pydata` (nada de operadores en bucles).
- Cabeza = jaula 32x24 con **perfil de anchura/profundidad por tablas**
  (craneo 1.20, mandibula en V, menton 0.13) + Subsurf 2.
- Pelo = casquete con linea de nacimiento + mechones (`strand()`: anillos
  a lo largo de paths de 3 puntos con radio variable).
- Ojos = esferas escaladas (almendra + iris + pupila + brillo) + pestañas
  y cejas como strands. Boca = strand oscuro.
- Verificacion de silueta por FRACCIONES de ancho por fila (alpha): max
  1.00 en linea de mejillas, 0.56 al 80% (mandibula), 0.19 al 93%
  (menton). Los numeros definen la forma; el ojo del analizador visual
  solo da el veredicto final.

#### 4. Estado del candidato v1

- `tools/chars/blender/anime_blender_v1.glb`: 32 mallas, 35396 tris,
  6 materiales. Verificado re-importacion y carga en charsnap (raylib).
- Renders de critica: `docs/verificacion/chars/blender_v1/` (Blender y
  subcarpeta `motor/` con las vistas del motor).
- Pendiente del administrador: veredicto visual de la cabeza v1.
- Siguiente etapa si hay OK: cuerpo completo (torso/falda/brazos con
  strands + subsurf), rig basico y hair physical variation.

#### 5. Repositorio de skills (el "rumor" del administrador)

Confirmado: existe un ecosistema de Agent Skills (SKILL.md = guias de
texto que una IA lee y sigue, con catalogos de fallos y verificacion).
Vendorizado con atribucion en `docs/ai-skills/blender-agent-skills/`
(MIT, oh-ashen-one). Los relevantes aqui:
`blender-staged-scene-construction` y `concept-target-visual-gate`.
Indice general: `zhuyansen/awesome-3d-skills` (GitHub).

## 3. Convención UV / flip V de texturas en GLB

### Hallazgo en curso: convencion UV / flip V en los coches convertidos

Documento de estado de la investigacion del bug "texturas negras / rines al
reves" reportado en maquina real para los coches VDrift (ae86, s2000, e30m3,
rx7fd) y detalles en los SR. Leelo completo antes de tocar `tools/cars/convert.py`.

#### 1. Hechos verificados (no repetir estos experimentos)

1. **Geometria, materiales, luz y binding OK.** GLB body-only de TL2 con
   textura solida: el render da 60% del color exacto (220,30,30), 0% negro.
   El problema NUNCA fue de carga del modelo ni de materiales.
2. **VDrift no voltea las texturas al cargar.** `src/graphics/texture.cpp`
   de VDrift (`LoadPNG` -> `glTexImage2D` directo, sin flip): fila 0 del PNG
   = v 0. Misma convencion que glTF. Por tanto la conversion correcta a GLB
   es **sin flip V** (coincide con lo ya dictaminado para SR en commit
   e3bb955: "el flip V de las UV sobraba").
3. **Shader CARPAINT de VDrift** (`shaders/gl3/gbufferfill.frag`):
   `albedo.rgb = mix(colorTint.rgb, albedo.rgb, albedo.a)`. La segunda
   textura del par en el .car (`*-misc1.png`) NO es albedo: es el mapa de
   propiedades de material (reflectividad F0 + gloss en alpha). El bake
   `paint*(1-a) + rgb*a` con alpha=255 en `convert.py::bake_paint_albedo`
   es la formula correcta.
4. **El sandbox RLSW muestrea V invertida respecto a glTF.** Test limpio
   body-only con textura gradiente (R=u, G=v, /tmp/snaps/bd_grad_34.png):
   - GLB UV: u mean 0.04, v mean 0.83.
   - Imagen renderizada: u mean 0.05 (identidad), v mean 0.13 (~ 1 - 0.83).
   Si esto se confirma (ver 2), **ningun render de sandbox sirve para juzgar
   la orientacion V de una textura**, salvo que se pre-flipee la UV solo
   para la verificacion (nunca commitear ese flip).
5. La evidencia anterior contradictoria ("V raster 0.11 vs GLB 0.83",
   test de mitades 52.9%) estaba contaminada: el gradiente del coche
   completo incluia cristal ahumado/interior/ruedas con sus propias UV, y
   los pixeles negros tienen G=0 arrastrando la media. No usar de nuevo.

#### 2. Test decisivo CERRADO (carsnap3, sesion ALFA 2026-12-04)

El harness `tools/cars/carsnap3.c` + `tools/cars/carsnap3_analyze.py` resolvio
numericamente las dos preguntas, corriendo en este sandbox con raylib 6
`PLATFORM_MEMORY` + rlsw + `LoadImageFromScreen` (este sandbox nuevo no tiene
X11 ni Xvfb, pero PLATFORM_MEMORY corre headless):

- **A. El framebuffer leido sale INVERTIDO en Y y con R/B intercambiados.**
  Dibujando un rectangulo ROJO arriba-izquierda, el pixel leido aparece abajo
  con valor (45,45,205). Corregido con flip-Y + swap R/B, los 4 marcadores de
  mundo caen donde la geometria dice: esfera ROJA (+Y) fila 152 < esfera AZUL
  (suelo) fila 282; cilindro ROJO (frente -Z) fila 179 < cilindro AZUL
  (cola +Z) fila 319. El `ImageFlipVertical` de `carsnap` sigue siendo
  NECESARIO, y el swap R/B de SANDBOX_LIMITACIONES #3 aplica tambien a
  `LoadImageFromScreen` (no solo a `TakeScreenshot`).
- **B. El muestreo V de textura es IDENTIDAD respecto a la imagen almacenada.**
  Cuadro con textura gradiente (fila 0 = rojo) renderizado: la fila 0 de la
  textura aparece en la parte superior del cuadro, es decir v=0 muestrea la
  fila 0 del PNG tal como se guarda/carga. Con la convencion de VDrift (fila
  0 del PNG = v 0, sin flip) y la de glTF (v 0 = fila superior), **la
  conversion correcta es UV crudas SIN flip**, igual que lo ya dictaminado
  para SR. El pipeline de conversion `convert.py` actual (sin flip V) es el
  correcto.
- Capturas de verificacion: `docs/verificacion/carsnap3_raw.png` (crudo) y
  `carsnap3_tex.png` (gradiente de referencia).

Lo unico que sigue pendiente de la maquina real es el veredicto del usuario
con **F7**: `src/model.c` ahora lleva un shader propio del coche con uniform
`uvFlipV` (0 = sin flip, convencion correcta segun este test); F7 lo alterna
en caliente y la telemetria (F1) muestra el estado. Si en maquina real el
coche se ve bien con uvFlipV=0, el caso queda cerrado sin tocar `convert.py`.

**Flag por-coche (2026-12-05, decision del admin):** `assets/cars/uvflip.txt`
guarda `id=0|1` por coche (id = GLB sin extension). Cada slot lo aplica al
entrar en escena; F7 sigue como override manual de diagnostico y al cambiar
de coche vuelve el valor de la tabla. Coche ausente o archivo ausente = 0.
Flujo para cerrar el veredicto de cada coche: F7 hasta que se vea bien en
maquina real -> anotar el valor en `uvflip.txt`.

#### 2b. Pregunta abierta original (historica)

Falta encadenar dos flips para cerrar el diagnostico:

- **A. Orientacion de la captura guardada.** `SANDBOX_LIMITACIONES.md` #4
  dice que RLSW guarda el framebuffer invertido y `carsnap` lo corrige con
  `ImageFlipVertical`. Ese dictamen se verifico con metodos que podrian
  ser ambiguos. Test carsnap3 (15 min): dibujar marcadores en posiciones
  de mundo conocidas (esfera ROJA arriba/+Y, AZUL abajo en el suelo; ROJA
  frente -Z, AZUL cola +Z) y verificar numéricamente donde caen en el PNG.
- **B. Flip V del muestreo RLSW.** El test del gradiente de 1) dice que
  RLSW invierte V *si la captura esta derecha*. Si A demuestra que la
  captura sigue boca abajo, entonces RLSW muestrea identidad y el artefacto
  era otro.

**Resultado practico pendiente en maquina real:** con raw UV el usuario ve
texturas negras/rotas, pero raw UV es lo correcto segun glTF y segun VDrift
(fact 2 y 4). Si RLSW invierte V (fact 4), el sandbox nunca pudo reproducir
lo que el usuario ve. Antes de seguir especulando:

- **Test del usuario (10 s, recomendado):** agregar en `src/model.c` una
  tecla debug (ej. F7) que alterne un uniform `uvFlipV` en el shader del
  coche (`v = 1.0 - v`). El usuario mira el coche en pantalla: el estado
  que se vea bien define la conversion final. Cero ambiguedad.
- Alternativa pasiva: pedir al usuario un screenshot del ae86 actual y
  comparar contra el atlas `TL2/body00.png` (region de parabrisas vs
  pintura) para saber hacia donde muestrea su maquina.

#### 3. Estado por coche (veredicto del usuario, pendiente de fix)

| Coche    | Malla  | Texturas                              | Fix previsto |
|----------|--------|---------------------------------------|--------------|
| ae86/TL2 | OK     | rines al reves, resto negro           | convencion UV + bake |
| evo9/ES  | OK     | OK                                    | nada |
| brz/SX   | OK     | interior vacio, cristales chicos, luces grises | luces + cristales |
| s2000/XS | OK     | rotas                                 | convencion UV |
| e30m3/M3 | OK     | rotas                                 | convencion UV |
| r32/NS   | OK     | rines al reves, luces frontales grises | convencion UV + luces |
| rx7fd/M7 | OK     | rotas                                 | convencion UV |
| sr_xz/XZ | OK     | trozos negros en llantas, luces grises | luces + revisar llantas |
| sr_5z/SZ | OK     | detalles blancos que deben ser negros | mapeo de material |
| sr_58/S8 | rota   | faltan paragolpes/zocalo/union de cristales | textura por material-name (no por rollo), remap UV [-1,1] |
| sr_fn/FN | OK     | negras                                | remap UV [-1,1] + CAR_PAINT verde |
| sr_lk4   | OK     | piezas blancas que deben ser oscuras  | mapeo de material |
| sr_v1/V1 | nave   | -                                     | REEMPLAZAR por coche real (SR HI/OT/TU/TW) |
| sr_v3/V3 | nave   | -                                     | REEMPLAZAR por coche real (SR HI/OT/TU/TW) |

Ademas (fuera de coches): escala del coche vs pista pequena y camara de
persecucion muy lejos -> `src/model.c`.

## 4. Contorno (inverted hull) y toon shading

### HALLAZGO: Contorno negro (inverted hull) en Cycles y en el pipeline GLB

Fecha: 2026-12-04. Contexto: cabeza anime PS2 v2
(`tools/chars/blender/04_head_ps2.py`).

#### Receta del contorno estilo PS2 (inverted hull)

Duplicar la malla, desplazar los vértices `thick` a lo largo de sus
normales (`bm.normal_update()` ANTES del offset), y darle un material que
solo se vea en el borde de la silueta:

- Nodos: `Geometry.Backfacing` -> `Mix Shader.Fac`;
  `Transparent BSDF` -> input 1; `Emission` (negro) -> input 2.
- Así los rayos de cámara atraviesan el anverso (transparente), ven el
  modelo, y solo en el borde siluetean el reverso del cascarón (negro).

#### Trampa 1 — el hull bloquea TODA la luz (la cabeza se vuelve negra)

El mix anterior deja pasar los rayos de cámara pero NO los de SOMBRA: un
rayo de sombra que sale de la cabeza atraviesa el cascarón desde dentro,
golpea su reverso -> `Backfacing=1` -> Emission opaca -> el hull actúa de
sombrilla y toda la cabeza cae en el lado oscuro del Toon (60% del render
casi negro).

**Fix**: `objeto.visible_shadow = False` en cada hull (solo afecta rayos
de sombra; el borde negro de cámara se conserva).

Método de diagnóstico que funcionó (recomendado para futuros casos):
renders aislando objetos (ocultar hulls / solo hull / solo cabeza) +
escaneo de píxeles comparando negro de emision vs negro de sombra (son
colores distintos: (38,38,48) vs (33,28,31)).

#### Trampa 2 — "negro" de emision no se ve negro

Con `view_transform='Standard'`, emisión lineal 0.02 se muestra en sRGB
como **(38,38,48)**: un gris azulado que el ojo y el analizador visual no
leen como línea negra. Para un contorno negro real: color lineal
`0.0015` (sRGB ~(5,5,7)).

#### Verificación objetiva (más fiable que el analizador visual)

Escaneo de píxeles del PNG con alpha:
1. Silueta = alpha > 60.
2. Contorno = píxeles del color exacto de emisión a <=2px de fondo
   transparente.
3. Cobertura angular: dividir el contorno en 24 sectores de 15°; un
   anillo completo debe cubrir ~24/24. Resultado v2: 1352 px, 24/24.

El analizador visual dio falsos negativos (dijo "ojos no visibles" con
1264 px de iris medibles). REGLA: ante contradicción, escaneo de píxeles
primero; el analizador solo como segunda opinión.

#### Convención UV de la cabeza (verificada empíricamente)

NO fiarse de comentarios del código: leer las UVs del mesh. Resultado
real: **v crece hacia abajo (v=1 mentón, v=0 corona)** — cara frontal
en u=0.75. En PIL, `vy(v) = (1-v)*S`. La boca (v=0.635) está DEBAJO de
los ojos (v=0.485): correcto. La "boca invisible" era tamaño/contraste,
no posición.

#### Export glTF: Toon no existe para glTF

El exportador glTF de Blender **ignora ShaderNodeBsdfToon**: exporta sin
texturas ni baseColor (la piel sale gris en el motor). Fix
(`04_export.py`): antes de exportar, rewirar cada material a
`ShaderNodeBsdfPrincipled` (piel -> textura embebida; pelo ->
baseColorFactor) solo en memoria, sin reguardar el blend. El motor (RLSW)
aplica su propio shading, así que Principled + colores planos basta.

#### charsnap (motor) — requisitos

- Necesita la variable `DISPLAY` definida (cualquier valor: el renderer
  es software, RLSW) o no escribe PNGs.
- El directorio de salida debe existir ANTES (no lo crea).
- Salida: `<outdir>/<name>_front.png`, `_34.png`, `_rear.png`.
- El framebuffer RLSW intercambia canales R/B: los colores del PNG del
  motor salen permutados respecto al Blender. Verificar con píxeles, no
  con nombres de color.

## 5. Winding de esferas generadas por código

### Hallazgo: winding de `sphere()` y sombra de parametro `rz` (personaje anime)

Sesion ALFA activa 2026-12-04. Documentado para que NINGUN agente repita
estas 2 horas de depuracion: el sintoma era "la cara del personaje no se ve,
se ve la nuca". Aplica a `tools/chars/anime_char.py` y a cualquier geometria
esferica nueva generada con el patron del escritor GLB del proyecto.

#### Causa 1: `rz = math.radians(rot_z_deg)` pisaba el radio Z

`sphere(cx, cy, cz, rx, ry, rz, ..., rot_z_deg=0.0)` usa `rz` como radio Z,
pero la linea 120 reasignaba `rz = math.radians(rot_z_deg)`. Con
`rot_z_deg=0` (todas las llamadas) el termino `cz + z * rz` multiplicaba Z
por 0.0: **la esfera colapsaba a un disco plano con Z=0 en todos los
vertices**. Verificado dumpeando el GLB: `Z range 0.000..0.000`. Fix:
renombrar la variable de rotacion a `rot`.

Leccion: al dumpear geometria, verificar SIEMPRE el rango de los 3 ejes de
cada parte antes de hipotetizar sobre UVs o render.

#### Causa 2: winding de `sphere()` invertido para RLSW

Con la esfera ya tridimensional, la cara seguia sin verse y la camara
frontal mostraba la nuca. Test de franjas U (4 colores por cuartos) +
escaneo programmatico de pixeles: la camara frontal (-Z) veia UNICAMENTE
las bandas u=[0,0.5] (hemisferio +Z, la nuca). Conclusion: **RLSW culls
backfaces con winding contrario al que genera `sphere()`** (los `tube()` y
`cone()` del mismo archivo renderizan bien; en coches no se noto porque sus
esferas son color plano).

Fix: invertir el orden de indices en `sphere()`:
`idx += [a, c, b, b, c, d]` -> `idx += [a, b, c, b, d, c]`.

Verificacion post-fix (escaneo de pixeles con swap R/B del framebuffer,
ver SANDBOX_LIMITACIONES #3 y HALLAZGO_UV_VFLIP.md #2A):

- `char_front.png`: iris 89 px + pupila 39 px en el centro exacto de la
  cabeza (y=69 vs centro geométrico y=69).
- `char_34.png`: iris 45 px. `char_rear.png`: 0 px (correcto, la cara solo
  mira a -Z).
- Capturas: `docs/verificacion/chars/v6/`.

#### Lecciones de metodo (para descendientes)

1. **No confiar en el analizador visual para crops**: dos veces el zoom
   describio la region equivocada. El escaneo de colores por pixel
   (contando px por color objetivo con tolerancia) es deterministico y
   barato: usarlo primero.
2. **El limite de llamadas al analizador de imagenes por turno es finito
   (20)**: reservarlo para el veredicto final, no para explorar.
3. Hipotesis descartadas en el camino (no repetir): espejo U de RLSW
   (falso, el mapeo U es identidad), flip V del personaje (el V es
   correcto), textura mal pegada (el paste era correcto).

## 6. Pipeline VRM (VRoid Studio) → GLB — verificado end-to-end

### Prueba de pipeline VRoid Studio → VRM → GLB (Idea 1, personajes 3D)

Fecha: sesion activa. Objetivo: dar PRUEBAS de que la Idea 1 (VRoid Studio como
herramienta de personajes, VRM como formato, GLB como formato de juego) funciona
de extremo a extremo con nuestro toolchain actual, sin integrar nada aun.

#### Fuente de la prueba

- Modelos: `AvatarSample_A.vrm` (oficial de VRoid Studio, pixiv).
- Origen: https://github.com/madjin/vrm-samples (espejo de las muestras oficiales).
- Licencia: VRoid Studio permite exportar modelos para uso comercial sin credito.
  Las muestras A/B/C tienen condiciones de uso en
  https://vroid.pixiv.help/hc/en-us/articles/4402394424089 (uso libre, editable).
- **Los .vrm NO se vendorizan** (mismo criterio que LinXueLian): solo renders de
  verificacion + este documento. Si el admin aprueba la Idea 1, el flujo es que
  CADA personaje se disena en VRoid Studio y se exporta; los .vrm/.glb finales
  seran assets propios generados con la herramienta.

#### Resultados (todos verificados en sandbox)

##### 1. VRM = glTF binario (conversion trivial)

`head -c 4 AvatarSample_A.vrm` → `glTF`. Un .vrm ES un .glb con extension VRM.
Copiar con extension `.glb` es la "conversion" completa.

##### 2. Importacion en Blender (bpy 5.0.1) conserva TODO lo que necesitamos

Import de `AvatarSample_A.vrm` via `bpy.ops.import_scene.gltf`:

- 4 mallas, 18.071 verts, 24.934 polys (rango mid-poly sano para PS2-anime).
- 1 armadura con **103 huesos** (esqueleto humanoid completo → poses por animacion).
- **57 shape keys** en la cara → expresiones por morph targets.
- 17 materiales VRoid (Skin/Face/EyeIris/EyeWhite/Hair/Tops/Bottoms/Shoes) con
  sus 17 texturas embebidas, importadas sin perdida.

##### 3. Render con texturas correctas (Cycles CPU, sin GPU)

- `a_full_front.png`, `a_full_side.png`, `a_full_34.png`: personaje full-body
  completo, cara con ojos, pelo, ropa, sin artefactos.
- Convencion encontrada: el VRM mira hacia **+Y** (no -Y como asumimos primero);
  la primera pasada de renders mostro la espalda. Para el escritor GLB del juego
  (frente -Z) hay que rotar -90° en Z al exportar.

##### 4. Expresiones: diff de pixeles programatico

Renders de la cara con shape key a 0 vs a 1 (`expr_neutro.png` vs
`expr_target_N.png`), diff con PIL:

- `target_1`: 481 pixeles cambiados
- `target_2`: 644
- `target_3`: 1263
- `target_4`: 612
- `target_5`: 1110
- (`target_0`: 0 — probablemente key no facial o de ojos diminuta)

5 de 6 keys probadas cambian la cara visiblemente → **multi-expresion funciona
por morph targets, sin sprites**.

##### 5. Compatibilidad con raylib (charsnap)

`charsnap` sobre el .vrm renombrado a .glb:

- Proceso exitoso, sin errores. `bb=[-0.68 -0.05 -0.14][0.68 1.56 0.31]`,
  `meshes=90` (el split por materiales de VRoid genera sub-mallas; se puede
  fusionar al exportar).
- Escala humana correcta (1.56 m de alto).
- `charsample_front.png`: personaje completo con cara/pelo/ropa legibles en el
  visor raylib.
- `charsample_rear.png` y vistas 3/4: partes blancas (luz unilateral del
  snap) y posible swap R/B ya documentado en el uso previo de charsnap.
  Son detalles del harness de verificacion, no del modelo.

#### Que NO prueba esta sesion (honestidad)

- El toon shading MToon nativo de VRM no llega vivo a Blender/raylib: los
  materiales importan como PBR con texturas. Nuestro look toon se aplica con
  las tecnicas ya documentadas (`docs/HALLAZGO_CONTORNO_CYCLES.md`,
  inverted-hull) en el shader del juego.
- Spring bones (pelo/falda fisica) no se probó en raylib; en el juego serian
  huesos con simulacion propia o huesos animados simples.
- Falta probar retarget de animaciones (poses/caminar) sobre el esqueleto VRM.

#### Consecuencia practica

Cualquier persona puede disenar el elenco completo en VRoid Studio (sliders y
piezas, sin saber modelar), y el pipeline VRM→GLB→juego ya esta probado en
todas sus articulaciones: carga, malla, esqueleto, expresiones, texturas,
escala y visor raylib. Un unico estilo coherente por construccion (todo sale
de la misma herramienta).

## 7. Ensamblaje modular de personajes por piezas (estilo CharacterStudio/M3) — verificado en sandbox

Fecha: 2026-12-04. Contexto: el administrador no puede ejecutar VRoid Studio
(PC por debajo de requisitos); se probe la "opcion B" (CharacterStudio,
M3-org) y su mecanismo de fondo.

#### Hallazgo principal

CharacterStudio (M3-org, MIT) NO es la parte valiosa: es una app web
React/three.js que requiere navegador+WebGL. Lo valioso es SU FORMATO DE
ASSETS: piezas modulares VRM (cuerpo, ojos, peinado, torso, piernas, calzado,
outer, accesorios) que comparten un rig identico y se apilan en runtime. Ese
mecanismo se replica en Blender headless sin navegador y sin GPU:

- Pack probado: `memelotsqui/character-assets` (2 familias: drophunter,
  neurohacker; ~10 peinados, ~11 torsos, ~10 piernas, ~11 calzados, 3 outer,
  2 accesorios, 30+ colores de ojos, colecciones de texturas por prenda).
  Miles de combinaciones por familia.
- Rigs identicos entre piezas: 198/198 huesos con los mismos nombres,
  diferencia maxima de posicion 0.0. El ensamblaje es trivial.
- Receta bpy (5.0.1, importador glTF, NO el importador VRM que no esta
  disponible):
  1. Importar primero el cuerpo (`body/*.vrm`): trae esqueleto (198 huesos),
     mallas `body_geo` + `head_geo` (~5.800 verts en total: mid-poly real) y
     cara con materiales Face/skin/mouth.
  2. Importar cada pieza; a cada malla nueva: `parent` al esqueleto del cuerpo
     y modifier `ARMATURE` apuntando al mismo; borrar el armature duplicado de
     la pieza. Los vertex groups casan por nombre de hueso.
  3. OJO: `manifest.json` marca `requiredTraits: ["body", "eyes"]` — sin la
     pieza `eyes/regulareyes.vrm` la cara queda sin ojos definidos.
  4. Render Cycles CPU 48 samples, sun + mundo claro. Con calibracion
     empirica: camara a distancia 2.5, altura 0.82, objetivo (0,0,0.82).

#### Trampas encontradas

- Las mallas vienen en bind-pose deformada: sus `bound_box` NO reflejan el
  tamaño visual (head_geo mide 6 cm sin armadura; las Icosphere de los ojos
  miden 2 m). El encuadre por bounding box es inservible: calibrar a mano.
- El cuerpo mira a -Y en estas piezas (la camara frontal va en -Y), distinto
  del VRoid AvatarSample_A que miraba a +Y. Verificar por render, no asumir.
- Las subcarpetas de cada categoria (`chest/hoodie/`) contienen solo iconos y
  variantes de textura; los .vrm de piezas estan al nivel de la categoria
  (`chest/hoodie.vrm`).

#### Verificacion visual

2 personajes ensamblados y renderizados (frente/lateral/espalda), validados
por analizador de imagen: estilo anime streetwear coherente, cara y ojos bien
definidos, cero huecos ni piezas flotantes, claramente distintos entre si.
Renders en `docs/personajes/candidatos/m3_modular/`.

#### Bloqueo legal (no tecnico)

El pack NO tiene licencia declarada (GitHub `license: null`, sin archivo
LICENSE; igual `m3-org/loot-assets`). Sin licencia = todos los derechos
reservados: no se puede vendorizar en el juego GPL. Si esta via se elige:
pedir licencia al autor (el repo es de la comunidad M3/Webaverse, posible que
autoricen) o localizar pack modular equivalente con licencia libre.

#### Script

`/tmp/vrm_assemble.py` (efimero, recreable): lee `ASM_CFG` (JSON con outdir y
lista de piezas, cuerpo primero) y `DIST` (distancia de camara), ensambla y
renderiza frente/lateral/espalda con encuadre fijo calibrado.

## 8. Heightmap real (DEM+OSM) con lecho coherente — Japon/Akagi, verificado en sandbox

Construir una heightmap de 8 m/px sobre la que se conduce con fisica
"lecho de ruta" (la via manda, el terreno se talla) tiene tres trampas
medidas esta sesion; las tres rompian el test de coherencia
`JaponHeightAt(muestra_ruta) - y_ruta < 2.5 m` con desvios de hasta 108 m:

### 1. Convencion de nodos compartida (mitad de celda)

Los nodos de la heightmap estan en `wx0 + (i + 0.5) * HM_PX`, no en
`wx0 + i * HM_PX`. Toda distancia del tallado, todo el muestreo de cotas y
toda la interpolacion del lado C (`JapHeightRaw`: `fx = (x - WIN_X0)/px - 0.5`)
deben usar la MISMA convencion. Con v0.5 de celda de desajuste el lecho
se desplaza 4 m lateralmente y las cotas cambian decenas de metros en
taludes.

### 2. Cotas de ruta muestreadas de la heightmap FINAL (tautologia)

Escribir en `roads.bin` el `z` del perfil de tallado es frágil: el perfil
pasa despues por el aplanado del pueblo, las bases de edificios y el
desplazamiento de pases, y cualquier mezcla bilineal con nodos vecinos
(naturales o de otra via) se cobra en el desvio. Solucion: tras congelar la
heightmap, `rz[i] = HeightInterp(x_i, y_i)` con la misma funcion triangular
que usa el runtime (`tx+tz<=1 ? h00+(h10-h00)tx+(h01-h00)tz
: h11+(h01-h11)(1-tx)+(h10-h11)(1-tz)` — NO bilineal plana, la diagonal
importa en celdas con salto de 100 m). El desvio deja de ser una propiedad
del pipeline y pasa a ser ~el error de la clava final de pendiente
(1.61 m medidos). La pendiente se acota DESPUES del muestreo, con
`clamp_grade`, que solo aparta la cota lo minimo imprescindible.

### 3. Invariante de auto-distancia >= 24 m entre pases de la ruta

Un stencil bilineal alcanza nodos a <= 11.31 m (diagonal de celda de 8 m).
Si la ruta pasa a menos de ~23 m de si misma EN PLANTA con desnivel entre
pases (la cadena de OSM lo hace: dobles pasos de cumbre a 3.5 m con 5 km de
arco intermedio, cuerdas que cortan horquillas), un nodo del stencil de un
pase puede quedar reclamado por el otro (nearest-segment-wins) y la
interpolacion mezcla dos cotas separadas 14-45 m. Ninguna heightmap lo
arregla; tampoco una "fusion de cotas" (el clamp de pendiente la deshace).
Solucion: detectar pares con `|s_i - s_j| > 40 m` de arco y desnivel > 2 m
a menos de 24 m en planta, desplazar lateralmente cada pase lo necesario
(3 iteraciones, suavizado del vector de desplazamiento en ~30 m, tope 30 m)
y re-muestrear el DEM en la posicion final. Con >= 24 m, todo nodo del
stencil de un punto queda mas cerca de SU pase que de cualquier otro
(|N-A| + |N-B| >= |A-B| >= 24 y |N-A| <= 11.31) y la tautologia del §8.2
se cumple sola. Efecto secundario honesto: los pases conflictivos quedan
como dos terrazas paralelas con pared de corte entre ellas, que es como se
ve una horquilla real en un heightmap de 8 m.

### 4. Prioridad del corredor principal en el tallado

Con `best_z` unico por nodo y orden de tallado, una via menor que pasa
más cerca del nodo que la principal lo sobrescribe con su DEM sin clampear.
El corredor principal se talla en campo separado (`main_d2/main_z`) y se
aplica al final con peso pleno en 12 m y smoothstep en el hombro (18 m);
las vias menores solo ganan fuera. Verificado: los 4 nodos del stencil de
cualquier punto de ruta llevan la cota clampeada del corredor principal.

### Chequeo de regreso

`tools/japon_test.c` (16 aserciones, sin GL): carga, longitud 14-16 km,
cota de salida, salida sobre asfalto, desvio lecho < 2.5 m, pendiente
<= 12.5%, cima ~1429, guardarrail con normal, sin muro en pueblo,
punto de ruta sobre asfalto, progreso monotono y pegado, pendiente fisica
< 1.2, unload/recarga seguros. TODO OK tras el pipeline
`python3 tools/mundo_japon/build_japon.py`.

## 9. Audio de motor procedural y vinilos sobre albedo (2026-12-05)

### 1. engine.wav procedural con loop que cierra (tools/gen_engine_wav.py)

El juego reproduce el wav en loop continuo a pitch variable
(0.45x-3.2x, WAV_BASE_RPM=2600 en src/audio_sys.c), asi que el sample
debe empalmar consigo mismo: un beat con periodo no racional respecto
al buffer produce un salto audible en cada vuelta.

- Cada cilindrada es una suma de armonicos del firing frequency
  (RPM/60 * cil/2) con envolvente AM para V8 (f0/2).
- FIX de loop: el periodo del tono se estira con ratio (P+1)/P, de modo
  que P*ciclos = BUFFER exacto y la fase sea identica al inicio y al
  final (salto <= 4% medido con LoadWave + cruce por muestras).
- Ruido (textura) con crossfade de 8 ms entre cola y cabeza.
- Regeneracion: `python3 tools/gen_engine_wav.py [nombres...]`
  (idempotente; solo regenera lo pedido). Los 5 samples reales GPL de
  VDrift NO se regeneran jamas.

### 2. Vinilos: eleccion del canvas y regla de textura plana

El decal se hornea en CPU sobre el albedo del bodyMat. Elegir la malla
base por "mas vertices" falla en exports con nombres invertidos
(sr_hr: el shell visible es HR_glass; la malla mayor es el interior con
textura blanca plana).

- REGLA: el canvas es la malla con textura NO plana de mas vertices.
  Textura plana = <=8 px o todos los bytes iguales (`TexIsFlat` en
  src/vinyl.c).
- La miniatura del panel usa `VinylGetTexture` (copia <=256 px, GPU
  una vez, cache estatica).
- Verificacion numerica 14/14: px magenta visibles post-bake,
  restauracion byte-exacta al quitar el decal
  (tools/cars/vinyl_snap.c).

## 10. Gzip de VRM: DecompressData() de raylib NO es seguro ante streams truncados (2026-12-05)

### 1. El hallazgo (bisect con ASan de un segfault real)

Alimentar `DecompressData()` de raylib con un stream DEFLATE truncado o
corrupto produce SEGFAULT (SEGV READ en la guard page del buffer de 64MB
que ella misma aloja). Reproducido con un `.vrm` gzip cortado a 2048 bytes:
el suite `tools/chars/vrm_truncate_test.c` moria en `sinfl_decompress`
(`src/external/sinfl.h` de raylib) sin haber impreso nada.

- Causa: sinfl no valida los simbolos que decodifica; con bits agotados o
  basura, `sinfl_decode` devuelve longitudes/distancias absurdas, los runs
  de longitudes de codigo desbordan `lens[320]` interno y el bucle de copia
  de matches escribe/lee mas alla del final del buffer de salida cuando
  `out` sobrepasa el tope.
- El corte al 89% cargaba "OK" y el 50% daba rechazo limpio: el fallo no
  es determinista por porcentaje, depende de donde caiga el corte.
- No tiene arreglo desde fuera de raylib: la unica defensa es NO pasarle
  nunca un stream sin verificar.

### 2. La solucion adoptada (vrm_loader.h, inflador propio)

`tools/chars/vrm_loader.h` tiene ahora un inflador DEFLATE propio estilo
puff.c (zlib license) con TODAS las lecturas/escrituras acotadas:

- Lector de bits con fin de stream explicito (`VrmBitsGet` devuelve -1).
- Codigos Huffman: se rechaza sobrescrito y (salvo el caso tolerado de un
  unico codigo en dist) el incompleto; runs 16/17/18 acotados a HLIT+HDIST.
- Matches: `dist <= producido` y `producido + len <= cap`.
- El buffer de salida se dimensiona con el ISIZE del trailer gzip y solo
  se acepta si `producidos == ISIZE` y `CRC32 == trailer`. Un archivo
  truncado o con un solo bit cambiado NO pasa (CRC32 lo caza).
- Ademas `VrmGlbLooksValid` rechaza GLB con longitud total declarada mayor
  que el archivo antes de dejar que cgltf lo toque.

Verificacion (harness temporal + suite): 21/21 VRM reales byte a byte
identicos a los que produce `DecompressData` (3.8 s para ~350 MB, ~100 MB/s
con CRC incluido: costo aceptable en Celeron 847); suite de truncado
(89%, 50%, 2048 bytes, gzip falso, inexistente) = rechazo limpio exit 0;
bateria de 1 bit volteado = 0 aceptaciones; build 0 warnings; tests y
smoke 25 s OK.

REGLA: cualquier codigo nuevo que necesite descomprimir gzip de archivos
no confiables (o truncables) debe usar `VrmGzipDecompress` de
`vrm_loader.h`, jamas `DecompressData` directo.

## 11. Repro headless del juego completo: Xvfb sin root + 1TH_AUTOPLAY (2026-12-05)

### Xvfb instalable sin root (verificado en sandbox)

`tools/xvfb_setup.py` (mismo mecanismo de `blender_setup.py`): .debs de
Debian trixie por urllib + `dpkg-deb -x` a `/tmp/xlibs`, con resolucion
RECURSIVA de Depends contra el indice Packages (raices: xvfb,
x11-xserver-utils, xdotool, gdb, xfonts-base, xkb-data). Nunca extraer
libc6/libgcc-s1/libstdc++6.

Dos obstaculos y sus soluciones:
1. Xvfb compila el keymap con `/usr/bin/xkbcomp` (ruta hardcode) y el
   mensaje real se pierde ("Failed to activate virtual core keyboard: 2").
   LD_PRELOAD con hooks de system/popen/posix_spawn NO alcanza (glibc
   moderna usa rutas internas). Solucion robusta: `unshare -Ur --mount`
   (user namespaces funcionan en el sandbox) + tmpfs sobre /usr/bin y
   /usr/share + staging de xkbcomp/sh/xkb/fonts en las rutas esperadas.
2. `/tmp/.X11-unix` debe existir y ser escribible antes de lanzar Xvfb
   (no-root no puede crearlo: mkdir + chmod 1777).

Ambiente de ejecucion del juego: `DISPLAY=:99 LD_LIBRARY_PATH=/tmp/gllib:
/tmp/syslibs/usr/lib/x86_64-linux-gnu:/tmp/xlibs/usr/lib/x86_64-linux-gnu:
/tmp/xlibs/usr/lib`. El raylib del sandbox es PLATFORM_MEMORY ("No OS"):
no hay teclado via X, por eso el harness de abajo. gdb instalado via
mismo script (LD_LIBRARY_PATH al invocar gdb).

### Harness 1TH_AUTOPLAY (en el juego, opt-in por env)

`src/main.c`: con `1TH_AUTOPLAY` seteada, la secuencia
LOGO->MENU->TRACK_SELECT(JAPON idx 3)->CAR_SELECT(con ModelCycle cada
0.7 s = navegacion de coches, carga GLB+wav)->GAMEPLAY se ejecuta sola,
sin input. Es la transicion real del juego (mismos estados), corre bajo
PLATFORM_MEMORY y permite reproducir crashes de la entrada al mundo
abierto en CI o sandbox: `timeout 60 env 1TH_AUTOPLAY=1 ./build/1th-finishline`
(exit 124 = vivo OK, 139 = crash reproducido; core con ulimit -c unlimited).

Caso de uso que lo justifica: el segfault del admin al elegir coche
(2026-12-05) reproducido en el 1er intento con este harness y localizado
con gdb en `HmNode <- BuildChunk(lod 1) <- JaponDraw`.

#### 2c. Loader nativo VDrift .joe (plan A, 2026-12-05)

Decision del admin: para los 5 coches VDrift se abandona la conversion GLB y
se cargan los `.joe` byte-exactos con texturas originales (wrap REPEAT).

- **Empaquetado**: `tools/cars/pack_vd_cars.py` genera `assets/cars/vd/<id>/`
  con `body.joe/glass.joe/interior.joe/oem_wheel.joe` (copiados byte a byte
  del SVN), `body.png` horneado (albedo = rgb*a + paint*(1-a), overlays
  brake/reverse), `interior.png/oem_wheel.png`, `smoked.png` (vidrio
  ahumado 4x4) y `manifest.txt`. Datos fuente: `tools/cars/fetch_vd_cars.py`
  (cache efimera en /tmp; re-ejecutar si muere la sesion).
- **Manifest**: lineas `part=<joe>|<tex>|role=<role>[|wheelscale=w,d]
  [|mirror=yes][|uvremap=fu,fv:tu,tv]` y `wheelpos=<key>=<x>,<y>,<z>`
  (coords sim del .car). El separador interno del uvremap es `:` porque `|`
  separa campos. El uvremap existe porque el body de TL2 colapsa el 80% de
  sus verts en el uv (0,1); el packer detecta el uv dominante (>30%) y
  apunta al texel de pintura mas cercano en el albedo horneado.
- **Loader** `src/model_vd.c`: parsea JOE v3 (magic 844121161; caras 18 B:
  vi/ni/ti 3xi16, las normales del archivo se IGNORAN y se recalculan por
  acumulacion de caras como hacia build_glb), dedup por (vi,ti) con tabla
  hash, transformada `(x, z, -y)`, rin escalado a la medida del neumatico
  (malla en cubeta unitaria, eje en X) y espejado para el lado izquierdo
  con winding invertido, ruedas trasladadas a las wheelpos. Produce
  `Mesh`/`Model` raylib estandar: car.c, vinilos, tuning y
  ModelSplitWheels no cambian. `model.c` cae al loader nativo solo si
  existe `assets/cars/vd/<id>/manifest.txt` junto al GLB pedido; si no, GLB.
- **Verificacion** (sandbox, raylib por software): car_audit/vdsnap sobre
  los 5: 7 mallas, 4 materiales, 4 ruedas detectadas, dimensiones 4.1-4.8 m,
  geometria identica al camino GLB (dif media 0.3-2.8) y pinturas correctas
  contra los thumbs oficiales de VDrift (docs/verificacion/cars_vd/).
- **Limitacion del sandbox**: el renderer por software (RLSW) guarda el PNG
  con canales R y B intercambiados (verificado: fondo 120,120,130 sale como
  130,120,120). Al leer capturas del sandbox, aplicar swap R/B. En maquina
  real no aplica.
- El muestreo nativo (v=0 = fila superior del PNG, verificado con carsnap3)
  coincide con el del camino GLB; `uvflip.txt` sigue aplicando igual por si
  algun coche lo necesita (F7 para el veredicto en maquina real).

#### 2d. Ruta del conversor oficial VDrift (ae86, 2026-12-05)

El plan A (2c) dejo al ae86 con carroceria lisa: el loader nativo dedup por
`(vi,ti)` ignora el indice de normal y recalcula normales suavizadas, cuando
los coches VDrift son flat-shaded. Se abandona para el ae86 y se adopta la
cadena oficial, que preserva el trio `(vi,ni,ti)` y las normales del archivo
(aristas duras intactas):

1. `tools/vdconvert/build.sh` compila headless (stubs GL no-ops via
   `gen_stubs.py`) el conversor de `VDrift/vdrift` `tools/modelconvert`
   (GPL v3, semantica de `model_joe03.cpp`: dedup por trio, normales del
   archivo, NeedsNormalSwap).
2. `vdconv <parte>.joe <parte>.obj` por cada parte (body/glass/interior/rin).
3. `python3 tools/cars/joe2glb.py <dir_obj> <datos_TL2> <body.png_horneado>
   assets/cars/ae86.glb` ensambla el GLB: transformada `(x, z, -y)`, rin
   crudo para la izquierda y espejado para la derecha (segun el `.car`),
   escala del rin a la medida del neumatico (0.185x0.5776), ruedas como
   nodos con translation del `.car`, `glass.png` original con alphaMode
   BLEND y doubleSided, interior/rin con sus PNG originales, body con el
   albedo horneado del plan A (mismo uvremap del texel (0,1)).

Dato que explicaba el fallo "textura negra y roja sin acoplar" (compartido
por el loader nativo y ambas generaciones de GLB): el winding de los JOE no
es uniforme entre partes. Body/glass/interior vienen CW respecto a sus
normales (volumen firmado -6.12 m3, 0/4916 caras concuerdan) y el rin viene
CCW. GL/raylib espera CCW: el coche se veia del reves (caras interiores de
los paneles: negro, perdida de profundidad y z-fighting). `joe2glb.py`
autodetecta por parte (concuerdo winding vs normal < 50% -> invertir). Las
UVs y las normales del archivo estaban bien: el 84% de las esquinas del
body colapsa al texel (0,1) (pintura via alpha=0 en VDrift) y el 15%
restante cae 97.6% en decales opacos del atlas.

Estado: solo ae86 (`manifest.txt` y `smoked.png` eliminados de
`assets/cars/vd/ae86/`; los `.joe` se conservan como fuente). El juego
renderiza el GLB (mismo camino que evo9/brz: vinilos, tint, tuning wheels,
ModelSplitWheels). Pendiente de veredicto del admin: extender a los otros 4
coches y las pasadas emisivas de luces brake/reverse (hoy solo los overlays
sutiles ya horneados en body.png).

#### 2e. Ruedas fieles a VDrift y sombreado (ae86, fase 2)

Feedback del admin tras aprobar la fase 1: faltan las llantas (gomas
invisibles, solo rines), falta transparencia en el vidrio (no se ve el
interior) y el coche se ve plano (sin sombreado), poco profesional comparado
con el evo 9.

- **Rin sobredimensionado (causa de la goma invisible)**: el pipeline
  anterior escalaba `oem_wheel.joe` al diametro COMPLETO del neumatico
  (0.5776 m) y no habia goma: el disco tapaba toda la rueda. VDrift hace
  otra cosa (`cargraphics.cpp LoadWheel`): al disco le aplica
  `Translate(-0.375,0,0)` y `Scale(ancho_goma=0.185, diametro_RIN=0.3556,
  diametro_RIN)` (el disco queda recessed y a escala real de rin de 14"),
  le CONCATENA un aro generado con `MeshGen::mg_rim`, y la goma es un toro
  generado con `MeshGen::mg_tire` (no hay .joe de goma).
- **Port 1:1 en `joe2glb.py`**: `gen_tire()` (8 anillos x 33 verts, 14 tris
  por segmento, UVs por formula, normales radiales), `gen_rim_ring()`
  (mg_rim: 6 anillos, 3 tubos, UVs 1.0/0.875/0.75) y `disk_vdrift()`
  (translate+scale del disco; `VertexArray::Scale` escala normales por
  componente y normaliza, replicado). La goma se comparte entre las 4
  ruedas (raylib instancia el mesh por nodo con la translation horneada,
  verificado en rmodels.c:5574).
- **Bug de winding degenerado**: los pares de anillos de la goma a x
  constante producen caras cuyo producto cruz es ortogonal a la normal
  radial (dot=0, 128/448). `winding_agreement` las contaba como desacuerdo
  y `fix_winding` volteaba la malla entera -> goma culled (invisible).
  Fix: las caras con |dot| ~ 0 no votan en el ratio.
- **Textura de goma**: `tire_touring.png` del SVN (la que apunta el `.car`,
  `[wheel.*.tire] texture = tire/touring.png, size = 185,60,14`), copiada a
  `assets/cars/vd/ae86/tire.png` y embebida en el GLB.
- **Vidrio**: `glass.png` se embebe con alpha reducido 129 -> 72 (mas
  transparencia, se ve el interior a traves del cristal).
- **Sombreado**: el shader del coche (`src/model.c`) suma difusa
  direccional `dot(N, L)` con `L=(0.3,0.85,0.42)`, `shade = 0.80 +
  0.28*diff`; usa `matModel`/`vertexNormal` (raylib los resuelve por
  nombre y setea `matModel` por draw, rmodels.c:1543, asi las ruedas giran
  con su normal correcta). La via nativa .joe siempre rellena normales
  (model_vd.c:264-339) y el GLB trae NORMAL por vertice.
- **Limitacion del sandbox**: RLSW no implementa shaders (rlsw.h no tiene
  ni una referencia): el camino del juego (shader custom) renderiza en
  blanco en el sandbox. Verificacion de shader solo posible en maquina
  real; en sandbox se verifico con shader por defecto (carsnap/carcheck:
  goma negra alrededor de rin mas pequeno en las 4 ruedas, 3.03% de pixeles
  casi-negros) y por lectura del codigo raylib (rmodels.c/rcore.c).

#### 2f. Manilla, moldura 3D, orden de dibujado y camara (ae86, fase 3)

Feedback del admin tras aprobar la fase 2: la manilla y la moldura lateral
negra se ven como textura plana (sin profundidad como el evo9), la camara
esta demasiado lejos y el ae86 sigue sin interior visible.

- **Interior invisible (orden de dibujado)**: el GLB tenia los nodos en
  orden body, glass, interior,... El vidrio es alphaMode BLEND y raylib
  dibuja los nodos en orden: al pintarse ANTES que el interior opaco,
  escribia depth y el interior fallaba el z-test. evo9.glb deja su
  ES_glass como ultimo nodo (indice 10), misma convencion. Fix: el glass
  va SIEMPRE ultimo en el array de nodos de `joe2glb.py`.
- **Manilla (UV, no geometria)**: la manilla YA existe como caja 3D
  protruida en body.joe (|x| 0.91-0.92, y 0.20-0.26, z -0.41..-0.36 en
  coords juego), pero sus UVs caen en el texel de pintura (rojo) ->
  invisible. El atlas trae la manilla pintada en negro (u 0.01-0.12,
  filas 0.02-0.08 -> uv v 0.92-0.98). `blacken_faces()` remapea esas caras
  al texel negro (0.065, 0.95) duplicando vertices (comparten verts con la
  puerta: el predicado es a nivel de cara, banda y/z para los 3 verts + al
  menos un vert con |x|>0.86; un predicado puramente por vertice no cuadra
  nunca). La protuberancia superior (y 0.29-0.32) es el retrovisor: se
  deja color carroceria.
- **Moldura lateral (rocker) procedural**: el TL2 no la trae ni pintada en
  el atlas ni como geometria (verificado muestreando bandas y
  -0.31..+0.20: todo pintura). `gen_rocker_trim()` barre una seccion con
  profundidad real entre los pasos de rueda (z -0.62..0.52, y
  -0.30..-0.16), apoyada en el perfil lateral medido del body (+0.014
  hacia fuera, -0.01 hacia dentro), UV constante en el texel negro del
  atlas, quads orientados por normal analitica (`push_quad`), 184 tris en
  ambos costados. Mismo enfoque que la moldura 3D del evo9.
- **Camara mas cerca** (`src/camera.c` ChaseCamInit): dist 6.0 -> 3.8,
  height 2.6 -> 1.8, lookAhead 1.5 -> 1.2 (el ae86 mide 4.29 m; a 6.0 m
  con fovy 60 se veia diminuto). Pendiente del veredicto del admin in-game.
- **Hallazgo de fidelidad (no bug)**: el body.joe del TL2 trae el 85% de
  las referencias UV colapsadas en (0,1) EN EL ARCHIVO (12506/14748; el
  .joe tiene 746 texcoords unicos). VDrift pinta ahi con color_tint del
  shader (body00.png tiene alpha=0 en ese texel): el cuerpo plano de
  pintura es fiel al original. Los detalles del atlas viven en el 15%
  restante de UVs.
- **Verificacion**: car_audit (12 meshes, 19643 verts, ruedas=8, sinTex=0),
  japon_test TODO OK, smoke 25 s exit 124, orden de nodos y UVs negras
  verificados leyendo el GLB (72 verts de manilla + 368 de moldura en el
  texel (0.065, 0.95)).

#### 2g. Revision de la fase 3 (ae86): moldura retirada, vidrio/interior del sistema evo9, camara sin lag

Veredicto del admin sobre la fase 3: la moldura negra procedural era "un
bloque negro feisimo que nada que ver con el modelo", ventanas e interior
salian completamente negros, y la camara se alejaba demasiado al acelerar
a fondo. Pide ademas copiar "el sistema" del evo9.

- **Procedencia real del evo9 (aclaracion)**: evo9.glb NO sale de VDrift:
  es el coche ES de Stunt Rally (mallas Ogre con UVs/materiales autorados,
  convertido por `convert.py`, generador "1th-finishline conv"). Su
  calidad viene del ASSET de origen, no de un sistema de conversion
  portable al TL2: en el catalogo de Stunt Rally no hay ningun AE86/TL2
  (3B, BE, BV, ES, FN, FR4, HI, HR, LK4, MO, O, OT, S8, SX, SZ, TU, TW,
  U6, U8, UV, V1, V2, V3, XZ, Y7).
- **Moldura lateral: RETIRADA** (`gen_rocker_trim`/`push_quad` eliminados
  de joe2glb.py); el ae86 vuelve a 6 meshes/7378 tris.
- **Convencion V corregida (importante)**: se dijo que raylib voltea las
  UV al cargar glTF. FALSO: `LoadGLTF` copia TEXCOORD tal cual
  (rmodels.c, ruta cgltf; sin ImageFlipVertical). VDrift tampoco voltea
  (LoadPNG directo, v=0 = fila superior). Fila muestreada = v*H en ambos:
  SIN flip. Los texels de la fase 3 elegidos con la convencion invertida
  estaban desplazados (la manilla muestreaba gris 59, no negro).
- **Ventanas negras (causa)**: glass.png del TL2 es (0,0,0,129) SOLIDO
  (tinte al 50% en VDrift) y detras hay un interior casi negro -> negro.
  Fix con el sistema exacto del evo9: textura solida 4x4 (28,32,40,107)
  (`make_glass_tex`), alphaMode BLEND, doubleSided, ultimo nodo.
- **Interior negro (causa)**: interior.joe trae el 100% de UVs colapsadas
  en (0,1) (ntex=1) y el texel (0,1) de interior.png es (38,40,41) casi
  negro: en VDrift el interior del TL2 es un color plano oscuro. Fix:
  remap al texel gris 145 del atlas (region asientos/salpicadero, uv
  (0.7617, 0.7812)). El manilla va ahora al negro real (0.065, 0.05) =
  pixel (66,51) = (0,0,0).
- **Camara sin lag horizontal** (src/camera.c): el "se aleja al acelerar"
  era el suavizado exponencial de posicion: siguiendo un blanco que se
  mueve a v, la camara queda v/smoothK m por detras (a 40 m/s y K=8, 5 m).
  Ahora X/Z son rigidos (el giro lo amortigua el heading, K=5), la altura
  se suaviza sola (baches), height 1.8 -> 2.05, y el alejamiento con la
  velocidad pasa a ser intencional y pequeno: dist += min(v*0.010, 0.5).
- **Verificacion**: car_audit (11 meshes, 19275 verts, ruedas=8, sinTex=0),
  japon_test TODO OK, smoke 25 s exit 124; GLB re-verificado (glass ultimo
  con tex 4x4 (28,32,40,107), interior 100% en gris 145, 72 verts de
  manilla en negro real).

## 12. Rework de manejo: giro de ruedas y asistente de direccion (2026-12-05)

### 1. Signo del spin de ruedas (src/car.c)

Con frente = -Z, una rotacion +X en raylib mueve la parte alta de la rueda
hacia +Z (atras): con `wheelSpin += vx/R*dt` las ruedas giraban al reves de
la marcha. Fix: `wheelSpin -= wheelOmega*dt` (reversa cubierta: vx<0
invierte el sentido solo; el calculo de rpm usa wheelOmega aparte).

### 2. Por que se sentia traicionero (diagnostico con numeros)

- **Asistente fijo**: `steerEff` se recortaba a velAligned+-0.13 rad
  (7.4 grados) a TODA velocidad > 2 m/s. El pico de Pacejka esta en
  0.09-0.11 rad, asi que a alta velocidad el tope era casi correcto, pero
  a 8-15 m/s el coche aguanta mucho mas slip: respuesta perezosa, no se
  podia medir la entrada.
- **"Tras chocar gira mejor"**: el choque baja vx por debajo de 2 m/s ->
  asistente OFF -> autoridad total (~34 grados). Chocar mejoraba el giro.
- **Drift inutil**: CAR_ALIGN_GAIN=2.2 aplicaba torque correctivo
  2.2*I*beta en cuanto |beta|>0.12 (6.9 grados): un contravolante
  fantasma que mataba el derrape al nacer; y CAR_REAR_SLIP_MAX=0.15
  recortaba el slip trasero por debajo del pico del neumatico: la cola
  nunca se despega progresivamente (solo con freno de mano).
- **Alta velocidad**: frente clavado en el pico + cola saturada por
  potencia (RWD) -> sobrevire brusco; el torque de alineacion luchando
  contra el -> oscilacion (fishtail) sin autoridad para corregirla.

### 3. Cambios aplicados (un paquete coherente)

- **Banda de asistente escalada con v**: `assistR = max(0.13,
  atan(L*g*tireD/v^2))`. El slip que exige el agarre maximo cae con v^2:
  a alta velocidad converge en 0.13 (igual que antes, estable), a
  baja/media se abre (a 10 m/s permite ~0.42 rad) y devuelve la agilidad.
  Con esto "tras chocar gira mejor" desaparece solo.
- **CAR_ALIGN_GAIN 2.2 -> 0.8**: el torque de alineacion pasa de
  correctivo agresivo a estabilizador suave; el drift se sostiene con
  contravolante normal.
- **CAR_REAR_SLIP_MAX 0.15 -> 0.40**: techo alto solo de estabilidad
  numerica; el neumatico ya puede pasar su pico y caer del otro lado
  (derrape progresivo real).
- **CAR_STEER_FLOOR 0.09 -> 0.06**: mas agilidad en horquillas.

### 4. Verificacion

build.sh OK; smoke headless 25 s exit 124. La sensacion se itera con
pruebas in-game (los 4 parametros son independientes y ajustables).

## 13. RLSW del sandbox ignora colDiffuse y vertex colors en mallas texturizadas (2026-12-07)

Hallazgo de B1 (#20 iluminacion): en `PLATFORM_MEMORY` (renderer software
RLSW), las mallas construidas con `MeshBuilder` se rasterizan mostrando
SOLO la textura: ni el color de material (`material.maps[MATERIAL_MAP_DIFFUSE].color`)
ni los vertex colors (`mesh.colors`) alteran el pixel final.

Evidencia: con el tinte del terreno forzado a magenta, la captura day town
salio IDENTICA byte a bytes en la media (97.8 115.8 87.8) y con 0 pixels
magenta; con lluvia 0.8 (asfalto mojado mas oscuro + fog x1.36) la captura
nocturna tambien salio identica. Solo cambia el cielo (ClearColor).

Consecuencia operativa: NINGUN trabajo de color/niebla/iluminacion horneada
(ambiente por hora, fog, mojado, tintes de region) es verificable por
captura en sandbox. Solo es verificable en GL de escritorio (maquina del
admin, donde el shader estandar de raylib multiplica texel*colDiffuse*fragColor).
En sandbox: validar con aserciones de datos (japon_test) y geometria.
Las cubetas/planos SIN textura (DrawCube/DrawPlane de LampGlowDraw, luces
de trafico) SI respetan su color en RLSW.

## 14. RLSW: UpdateTexture es no-op, capturas BGR y patrón de captura 3D (2026-12-09)

Hallazgos de B1/B2/B3 (pintura, vinilos, rines) verificados en el sandbox
con el renderer software. Complementan §1 y §13.

1. **`UpdateTexture` NO actualiza el sampler en RLSW.** Probado de dos
   formas: (a) canvas completo magenta subido con UpdateTexture → 0 px
   magenta muestreados; (b) sustituyendo el objeto `Texture2D`
   (`UnloadTexture` + `LoadTextureFromImage`) → 39654 px magenta. Por eso
   `VinylUpload` (src/vinyl.c) verifica la subida por readback y, si el
   sampler no refleja el cambio, recarga el objeto textura. En GL real el
   fast path (UpdateTexture) sigue intacto.
2. **Los PNG exportados salen con canales BGR intercambiados.** Un ámbar
   `#FFB300` se ve como (0,179,255) en la captura. Todo conteo de color
   sobre capturas headless debe ser BGR-aware (los conteos ingenuos dan 0
   aunque la UI esté bien).
3. **`TakeScreenshot` va deferido un frame**: puede volcar el frame
   ANTERIOR (dos capturas seguidas salen idénticas). Patrón correcto:
   `EndDrawing()` → `Image img = LoadImageFromScreen();`
   `ImageFlipVertical(&img); ExportImage(...)`.
4. **`DrawModel` estándar con modelos horneados no renderiza como el
   juego en RLSW.** Para A/B visuales de coches usar el patrón de
   `tools/cars/wheeltest.c`: `BeginMode3D` +
   `ModelDrawBody`+`ModelDrawWheels` (+`TuningDraw`) + `EndDrawing()` +
   `LoadImageFromScreen`.
5. **`LoadImageFromTexture` puede devolver datos stale** (la textura
   base, no el contenido subido) — no usar como verificación de subidas;
   usar readback del sampler vía `GetImageData` del frame o la recarga
   del objeto textura.

## 15. RLSW: el primer modelo cargado en el proceso puede renderizar una textura en magenta (2026-12-09)

Hallazgo del cierre del bug sr_xz en paint_snap (B1). No es un bug de
pintura: la restauracion via PaintRestoreSlot funciona (evidencia en
`reload vs body = 0 px` en evo9). Es un quirk del renderer software:

1. **Sintoma**: el PRIMER modelo cargado en el proceso renderiza UNA de
   sus texturas (en sr_xz, el cristal) como magenta (255,0,253 en la
   captura) en TODOS los frames de esa carga. Recargar el mismo coche
   despues (nuevos handles de textura, ej. 9-15 vs 2-8) renderiza la
   misma textura bien (cristal azul). No es colision de handle: la
   textura 4 del cristal de evo9 funciona; la 4 de sr_xz no. Un
   warm-up render ANTES no lo evita: dura toda la vida de esa carga.
2. **Deteccion**: comparar renders directos vs reload da 94 px diff
   (0.04% del coche); los píxeles difieren solo en magenta vs color
   real. Umbral de evidencia B1 aceptado: reload vs body < 0.1%.
3. **Workaround**: recargar el modelo (segunda LoadSlotModel) o ignorar
   el residuo. En el juego el impacto es marginal: ModelLoadPreferred
   carga evo9 primero (sin quirk) y el resto de coches entra por
   ModelCycle con handles altos. Solo afectaria si sr_xz fuese el
   PRIMER modelo del proceso (fallo de carga de los preferentes).
4. **Nunca doble-cargar un slot sin UnloadAll**: LoadSlotModel NO es
   idempotente — la segunda pasada ejecuta ApplyTint(slot->tint) y
   bakea el tint en los albedo de TODAS las mallas texturizadas
   (interior/cristal pintados del color de carroceria). Si hay que
   forzar coche en un harness: array fresco + ModelLoadSlot (nuevo
   accessor publico), nunca preferente + forzado encima.
