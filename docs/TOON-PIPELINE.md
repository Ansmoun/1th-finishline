# Pipeline Toon para modelos 3D (evo9) — documentación completa

Estado: v3 del pipeline (`tools/blender_toon/modular_render.py`). Este doc
explica COMO se hace todo, paso a paso, incluidos los errores encontrados.
Audiencia: el admin y cualquier futura sesion de agente (que no tiene vision
fiable: TODO se verifica por datos y el veredicto estetico es SOLO del
admin).

---

## 0. Principio de trabajo

1. **Todo por datos, nada a ojo.** El agente no puede ver renders. Cada
   decision geometrica (donde esta el aleron, que tapa el cristal, que
   pixeles son luces) sale de SONDAS: scripts Blender que imprimen
   bounding boxes, histogramas de vertices, histogramas de color de la
   textura. La metrica de verificacion final tambien es numerica
   (luminancia de la ZONA DEL COCHE, diffs A/B entre renders).
2. **El veredicto estetico es del admin.** El pipeline produce variantes;
   el admin elige.
3. **Reproducibilidad.** Cada artefacto se regenera con un comando. Nada se
   edita a mano.

## 1. Entorno (sandbox sin GPU ni sudo)

- Blender 4.2.14 LTS headless en `/tmp/blender-4.2.14-linux-x64/blender`
  (instalado por tarball oficial; `/tmp` es EFIMERO: reinstalar si falta).
- Requiere `LD_LIBRARY_PATH=/tmp/xlibs/root/usr/lib/x86_64-linux-gnu`
  (libs X11/GL extraidas de debs de Ubuntu con `dpkg-deb -x`; curl
  bloqueado en el sandbox: usar urllib con User-Agent de navegador).
- Renders Cycles CPU 64 muestras denoised 800x500 ~20 s por imagen.
- numpy viene embebido en Blender; PIL viene en el python del SISTEMA, no
  en el de Blender (los scripts de Blender usan numpy puro).

Comandos:

    export LD_LIBRARY_PATH=/tmp/xlibs/root/usr/lib/x86_64-linux-gnu
    export EVO9_GLB=/workspace/github__Ansmoun__1th-finishline/assets/cars/evo9.glb
    export MOD_OUT=/workspace/github__Ansmoun__1th-finishline/assets/cars/evo9_modular
    export MOD_RENDER_OUT=/tmp/bl3d/mod
    blender -b --factory-startup -P tools/blender_toon/modular_render.py -- build
    blender -b --factory-startup -P tools/blender_toon/modular_render.py -- wing|wheel|car|closeup

Flags de variante: `GLASS_MODE=lights|clear` (cristal), `MOD_NOGLOW=1`
(A/B de las luces), `MOD_GLOW=<k>` (intensidad de emision).

## 2. Anatomia del GLB original (inventario primero, siempre)

Importar y LISTAR: nodos (nombre, mesh, material, traslacion) y materiales
(base color, metallic, roughness, emissive, texturas). Para evo9.glb:

    body_realtime (mesh0), ES_interior, ES_glass,
    wheel_FR/FL/RR/RL + brake_FR/FL/RR/RL (pinzas de freno, no luces)

Hallazgos clave que solo la sonda revela:
- **No hay nodo de aleron**: esta fusionado dentro de body_realtime.
- **No hay geometria de luces**: las luces son PINTURA en la textura del
  body (Image_0), y concretamente lentes pintadas OSCURAS (V~0.00-0.45).
- Orientacion: los nodos wheel_FR/FL (y=-1.43 en glTF) marcan el frente;
  el GLB importado a Blender deja el morro en +Y.
- Los materiales glTF pueden no tener campo `name`: usar `mat_i` por indice.

## 3. La receta toon (que le pasa al modelo)

Por material del modelo, se construye un material nuevo (el original no se
toca):

1. **ShaderNodeBsdfToon** con Size 0.55 / Smooth 0.10. Color = textura
   original (interpolacion Closest para look nitido) o color plano si no
   tiene textura.
2. **Emision base 0.18** del mismo color (ShaderNodeEmission + AddShader):
   evita que las zonas en sombra se aplatanen a negro puro. Esto es la
   "posterizacion de luz" F2 de P2-TOON.
3. **Contornos Freestyle** (F3): silhouette + contour + crease (angulo 140),
   lineas negras 3 px. Verificacion: % de pixeles oscuros respecto a un
   render sin freestyle.
4. **Escena**: sol clave calido (energy 4.5) + rim frio (1.6), piso
   shadow-catcher, cielo degradado tarde japonesa (Window->SeparateXYZ Y ->
   ColorRamp horizonte calido/cenit azul), camara con Track-To.

En el MOTOR esto se replicaria con: luz key + rampa de toon en el shader
(raylib: fragment shader custom con `smoothstep` sobre NdotL) y contornos
o bien invirtiendo normales (pass backface negro) o post-proceso sobel.

## 4. Separacion de mallas (aleron) — receta

Objetivo: piezas intercambiables (aleron, ruedas) en GLBs separados, todos
en COORDENADAS DE COCHE (montar = importar los 4 en el origen, sin offsets).

1. **Sonda**: histograma de vertices del body en la zona trasera-alta.
   Resultado medido: blade del aleron en z~0.4-0.75, y -2.1..-1.5, x+-0.65;
   la tapa del maletero vive en z<=0.33 (NO tocarla).
2. **Criterio de corte**: cara pertenece al aleron si TODOS sus vertices
   cumplen `y < -1.40` y `z > 0.35`.
3. **Reconstruccion con `from_pydata`** (no con bmesh ni operadores):
   - `from_pydata` NO copia UVs ni slots de material: hay que copiarlos a
     mano (loop a loop para UVs, `mesh.materials.append` para slots).
     Sin eso el mesh queda sin textura (muestrea un texel) o sin material.
   - La via bmesh deja VERTICES FANTASMA (6202 verts sin caras en v1) que
     hinchan la bbox a la del coche entero.
4. **Export por seleccion**: `bpy.ops.export_scene.gltf(use_selection=True,
   export_yup=True)`; verificar el GLB resultante leyendo su JSON
   (nodos, materiales, TEXCOORD_0 presente).

Resultado: `evo9_wing.glb` (172 caras / 144 verts, bbox 1.30) y body con el
hueco correspondiente (tapado por el modulo al montar).

## 5. Recolor selectivo (naranja -> blanco)

Objetivo del admin: coche base BLANCO para que el motor tinte con un solo
color (multiplicar #FFFFFF por el color de usuario) sin problemas de
tintado. La tecnica respeta el detalle de la textura:

1. Extraer los pixels de la textura del body (Image_0, 48.3% naranja).
2. Mascara naranja en HSV: hue 15-50, sat > 0.35, val > 0.35.
3. Recolor: R=G=B = **V conservado** (asi sobreviven sombras y AO), y el
   resto de la textura (grises, negros, detalles) NO se toca.
4. Escribir textura nueva (`body_white.png`) y asignarla al material del
   body ANTES de exportar el GLB (el exporter la empaqueta).

### Bugs que mordieron aqui (documentados para no repetirlos)

- **RGB tratado como HSV**: escribir `out[...,2]` creyendo que era V cuando
  2 es el canal AZUL recoloreo el naranja a casi negro (el "coche negro").
  Conversion correcta: las 3 componentes = V.
- **`colorspace_settings` DESPUES de asignar pixels RESETEA el buffer a
  negro** (verificado: 4096 -> 0 px no-cero). Fijar colorspace ANTES de
  escribir pixels.
- **Verificar en disco con luminancia**, no solo con "no-cero" (un PNG
  negro con ruido pasa un check de >0.01).

## 6. Luces (lentes pintadas) — receta y estado

Las luces no existen como geometria: son lentes OSCURAS pintadas en la
textura del body, y el mesh de cristal (ES_glass) corre POR ENCIMA de ellas
(sonda: 26 verts del cristal en la caja de faros, 16 en la de pilotos).
Por eso: (a) en el render toon original quedaban negras, y (b) al toonizar
el cristal opaco, lo tapaban.

Receta actual (sin geometria nueva, prohibida por el admin):

1. **Zonas por posicion 3D** de las caras del body (no por UV a ojo):
   faros `y>2.05, -0.20<z<0.12, |x|>0.15`; pilotos `y<-1.95, 0<z<0.22`.
2. **Mascara de lente** = pixel DENTRO de esas islas UV (rasterizadas a
   `luces_mask.png`, 1024x1024) AND pixel oscuro (V<0.45). El naranja
   brillante de la zona es carroceria y se recoloriza.
   - OJO orientacion: la rasterizacion UV usa fila0=V0 (abajo) y la textura
     leida usa fila0=arriba: hace falta `np.flipud` para cruzar ambas.
3. **Emision por textura**: en el shader toon del body, la mascara modula
   una emision con el color de la PROPIA textura elevado (gamma 0.40,
   x3.5). Asi las lentes conservan su pintura toonizada y "encienden".
4. **Agujero en el cristal**: el shader toon del cristal usa
   Geometry->Position + comparaciones por rango -> se vuelve TRANSPARENTE
   solo donde cae dentro de las cajas de luces. Resto del cristal intacto.
   (Variante GLASS_MODE=clear: cristal 70% transparente en todo lado,
   interior toon visible.)

### Pendiente de pulir (observacion del admin, v3)

Las luces se ven "a medias": el interior de la lampara sale blanquecino (el
glow con color de una textura oscura elevada tiende a gris-blanco, pierde
la forma de la lente) y sobra una parte negra (los pixeles del alojamiento
que quedan fuera de la mascara V<0.45 rompen la silueta de la lampara).
Plan de pulido propuesto (pendiente de aprobacion):
- Tratamiento en DOS capas: alojamiento (levemente aclarado, sin glow) vs
  cara de lente (glow mas pequeno y de color ambar/rojo DERIVADO del tono
  pintado de cada lampara, no blanco generico).
- Suavizar el borde de la mascara (feather) para que no haya escalon negro.
- La sonda de color por cluster (V p10/50/90 por zona, ya escrita en las
  sondas) permite separar alojamiento de cara de lente por datos.

## 7. Cristales — como se distinguen

Por nombre de material (`ES_glass`) + verificacion por sonda (bbox del mesh,
cuales verts caen en zonas de interes). Su textura (Image_7) es 4x4 plana:
no aporta detalle, por eso el cristal toonizado se ve como vidrio oscuro
liso. En el GLB original no hay transparencia activa (alphaMode opaco), asi
que "cristal opaco" es fiel al asset; la transparencia es decision estetica
nuestra por shader.

## 8. Verificacion (checklist por entrega)

1. **Luminancia de la ZONA DEL COCHE** (recorte 20-80% x 30-95% y menos
   cielo), NO del frame entero (el cielo contamina y esconde un coche
   negro: ya paso). Referencias: toon naranja aprobado mediana 157; blanco
   esperado >180.
2. **A/B por diff**: render con feature vs sin feature (MOD_NOGLOW,
   GLASS_MODE) -> pixeles que cambian y brillo medio en la zona que cambia.
3. **Roundtrip de archivos**: releer PNGs/GLBs escritos y contar contenido.
4. **Inventario del GLB** final (materiales, imagenes, TEXCOORD_0).
5. **Probes CAM**: posicion de camara impresa (frente detectado por
   centroides de ruedas FR/FL vs RR/RL).

## 9. Hoja de ruta (decisiones del admin ya tomadas)

- Coche base blanco + tinte por codigo en el motor: el pipeline ya entrega
  `body_white.png` (blanco con AO en grises). En el motor: tint =
  baseColor * colorUsuario. Las piezas que NO deben teñirse (cristal,
  ruedas, pinzas) son materiales/meshes separados: la modularidad lo permite.
- Piezas intercambiables: aleron y ruedas ya son GLBs en coordenadas de
  coche con nombres de nodo por esquina (wheel_FR...), listos para que el
  motor los rote/direccione y sustituya.
- Futuros coches: ver docs/PLAN-COCHES-PADRE (propuesta de pipeline para
  modelos nuevos) — pendiente de redactar tras el veredicto del admin.

## 10. Hallazgos 2026-12-12 (lote RX-8/Elise/DC2/RSX, bpy 5.0.1 headless)

Bugs y recetas nuevos, todos verificados por sonda:

1. **alphaMode BLEND phantom de bpy 5.x**: el exportador glTF escribe
   `alphaMode: BLEND` en materiales opacos aunque se force `blend_method`
   y `surface_render_method`. Solucion: post-proceso `strip_blend()` en
   `export()` (reescritura del chunk JSON, BIN byte a byte).
2. **metallic heredado oscurece el coche**: modelos con textura
   metallicRoughness (rx8) salen como espejos oscuros en Cycles y con
   riesgo en el motor. `strip_pbr` (preset) desenchufa Metallic/Roughness/
   Normal/Specular y fija metallic=0, rough=0.85.
3. **white_lift_v**: pintura original oscura (V~0.5, el rojo del rx8)
   recolorada conservando V queda gris y apaga los tintes del motor.
   lift 1.75 (clamp 0.93) lleva el cuerpo a nivel blanco pintura; A/B
   contra evo9 aprobado: luminancia media lateral 108 vs 112.
4. **Material compartido entre mallas**: cuando N mallas del mat_map usan
   UN material (rx8, elise), apply_mat_map lo duplica por malla antes de
   renombrar (uniquify).
5. **rules por nombre de material**: modelos tipo SidewalkNZ (126 mallas,
   41 materiales) no se mapean a mano: preset key `rules` = lista de
   (substr, nuevo_nombre, modo), primera coincidencia gana, y
   `force_opaque_targets` fuerza OPAQUE por NOMBRE OBJETIVO.
6. **Ruedas como malla pura**: si la malla de ruedas queda vacia tras el
   corte (dc2), el resto vacio rompia el vstack — se filtran mallas sin
   vertices tras split_wheels.
7. **Alfa parcial en piezas MASK** (placas, decals): binarizar post-export
   con tools/glb_alpha_binarize.py (la sonda CI de alfa parcial falla con
   >1000 px en 1..254).
8. **Orientacion por sondas baratas**: luneta = 100% px oscuros (V<0.25,
   sat<0.05) muestreando la textura en los UVs de los vertices del extremo
   (rx8); bonnet/faros/pilotos como grupos geometricos separados (dc2, rsx).

### 10.1 FTO (coche 24) — rips con UN material compartido y material en el nombre
9. **Rips de juego con un solo material**: el FTO (niev) trae 593 mallas y
   UN material ("ID41_mirrorleft", gris 0.8, textura 32x32 blanca): el
   "material" real de cada pieza esta codificado en el NOMBRE de malla
   ("_carPaint_080808FF", "_chrome", "_gls_window", ...). Solucion en el
   pipeline: preset key `rules_on: "mesh"` (build_mat_map matchea contra
   ob.name) + modo tupla RGB (0-1) que crea material plano de ese color
   (`("carpaint","carpaint_body","white")` para la carroceria + `ao_bake`).
10. **Dedup de materiales compartidos por IDENTIDAD, no por nombre**: con
    un datablock compartido, renombrar in-place cambia el nombre que ven
    las mallas siguientes y la copia condicional por src.name cascadea
    renombres sobre un solo material. Ahora: `id(src)` en seen y preset
    key `uniquify` (copia por malla ANTES de apply_mat_map).
11. **Ruedas ya separadas**: algunos rips traen las 4 ruedas como mallas
    independientes colgadas de empties padre (mit_fto_98_wheellf{,01..03});
    con bake_world_transform basta — NO wheel_split, no inventar cortes.
12. **carsthumbs regenera TODOS los thumbs**: si se corre de nuevo, los
    thumbs existentes salen modificados (render no determinista al px);
    restaurar con git restore y quedarse solo con el thumb nuevo.
13. **Camara de laminas**: la rotacion es direccion = target - cam_loc
    pasado a to_track_quat('-Z','Y'); Vector(cam_loc).to_track_quat apunta
    hacia FUERA y renderiza solo fondo. EEVEE no arranca headless (sin
    libEGL): laminas en Cycles CPU, 32 samples.

### 10.2 S15 (coche 26) — 79 materiales semanticos, ruedas fusionadas en 3 mallas
14. **Object_N de Blender ≠ indices del glTF, parte 2**: en el S15 los
    Object_79/80 de Blender son piezas de CARROCERIA (el neumatico real es
    Object_81 y las llantas Object_82). Resolver mallas para wheel_split
    SIEMPRE por `mat_substr` (los materiales originales siguen vivos en la
    fase de splits, los renombres van despues); poner `"mesh": ""` para que
    la busqueda por nombre no capture una malla equivocada (el split con 0
    esquinas NO falla: es un no-op silencioso).
15. **decimate_mat_rules matchea NOMBRES POST-RENAME**: el plan se construye
    despues de apply_mat_map; las reglas deben casar con los targets
    (`carpaint_body`, `wheel_rim`, ...) porque `paint1` ya no existe en ese
    punto. Un plan vacio = decimado no-op silencioso (73k tris sin tocar).
16. **strip_textures / keep_tex**: un rip con 79 materiales semanticos
    arrastra 78 imagenes (15.2 MB). Nuevo paso `strip_textures` con preset
    key `keep_tex` (substrings): quita los nodos imagen de los materiales
    que no casan (el shader toon no los usa). S15: 15.24 MB -> 1.74 MB, 6
    imagenes (luces + cristal). PELIGRO: los materiales SIN baseColorFactor
    (default blanco) que viven de su textura quedan planos BLANCOS — dar
    modo tupla RGB en las rules a ruedas/frenos (S15: oscuros 0.4% -> 2.3%
    en lamina A/B).

### 10.3 Alto2/Beat (coches 27-28) — probe crudo del GLB miente
17. **Sonda de POSITIONS cruda invalida con cuantizacion**: el exportador
    glTF escribe KHR_mesh_quantization (posiciones int escaladas por
    transforms de nodo). Leer los accessors crudos sin de-cuantizar da
    extensiones absurdas (X=825 en s13/s15/alto2) y ejes permutados en las
    piezas de rueda. Sonda autoritativa: reimportar el GLB con bpy y medir
    matrix_world @ v.co. El "X=825 fantasma" NO existe en la geometria real.
18. **rules_per_slot**: mallas multi-material (Beat: rin "material" gris +
    "tire" negro como primitivas de la MISMA malla esquina) necesitan
    renombre por SLOT, no por malla (apply_mat_map machaca los slots con el
    primer match). Renombres in-place de datablocks compartidos: tras el
    primer rename el nombre original desaparece para las mallas siguientes
    — anadir reglas IDENTIDAD ("wheel_rim"->"wheel_rim") al final de rules.
19. **Ruedas ya separadas por esquina (Beat, Object_110..116)**: sin
    wheel_split; el C-side las detecta (wheeltest ruedas=12). El decimado
    va por material ("tire" 47k era un material SIN regla -> 0.10).

## 11. Pipeline de PRODUCCION de flota (batch_pipeline.py, 2026-12-13)

El pipeline de los 125 coches de flota NO es modular_render: es
`tools/blender_toon/batch_pipeline.py` (953 lineas), que encapsula en un
solo comando lo que las secciones 2-9 hacian a mano:

    LD_LIBRARY_PATH=/tmp/xlibs/root/usr/lib/x86_64-linux-gnu \
    /tmp/blender-4.2.14-linux-x64/blender -b --factory-startup \
    -P tools/blender_toon/batch_pipeline.py -- \
      <raw.glb> <out.glb> <id> --len <L> --tris 9000 --yaw 0|180 \
      --informe <inf.json>

Orden interno (importante para no romperlo):
1. `split_lr_wheels` (pares izq+der fusionados, deteccion geometrica) y
   `split_dual_axles` (del+tras de un lado fusionados, plano y=mitad,
   nombres wheel_dual_*).
2. `cluster_wheels` + `best_wheel_params`: corte de ruedas fusionadas en
   la carroceria ANTES del decimado; las piezas cortadas van a
   `cut_wheel_obs` y quedan PROTEGIDAS del decimado (umbral de cluster
   24 caras: stagea00 tenia ruedas reales de ~33 caras que el umbral 40
   rechazaba). Si no hay cluster util, las ruedas quedan en el body
   (caso soarerz30: el corte produce piezas que luego el filtro `cy` de
   ModelSplitWheels rechaza; allowlist en wheeltest).
3. `classify_materials` + `classify_provisional_by_color` + strip PBR:
   color original SIEMPRE (vetado pintar de blanco).
4. Decimado por presupuesto de tris solo en carroceria; texturas
   reescaladas a 1024 max.
5. Anclajes (cars/<id>/anclajes.json) con el esquema canonico aprobado.
6. POST-EXPORT obligatorio: `tools/glb_alpha_binarize.py out out`
   (integrado por subprocess desde batch_pipeline).

### 11.1 Guardarrailes GLB post-proceso (lecciones con evidencia 2026-12-13)

- **NUNCA paletizar PNG** (modo P + tRNS): stb lo decodifica pero rlsw
  (render por software) hace SEGFAULT al subir la textura.
- **byteOffset de bufferView siempre multiplo de 4**: rmodels.c
  `LOAD_ATTRIBUTE` hace `offset/sizeof(componente)` con division entera;
  un offset no alineado se trunca y raylib lee vertices desplazados
  (bounding boxes basura, wheel_dump count=0) AUNQUE cgltf lee bien.
- **buffers[0].byteLength == longitud del chunk BIN**: si queda mayor,
  overread y SEGFAULT en carga.
- Dedupe de imagenes identicas: compartir bufferView y vaciar la vista
  duplicada; la compactacion (alineada a 4) recupera los bytes.
- Reescalar texturas planas: NEAREST encoge el PNG; LANCZOS lo AGRANDA
  (gradientes). Interior 1024→512 NEAREST: alto2 3266→2666 KB.
- Validadores: `tools/glb_alfa_scan.py` (alfa parcial), `tools/
  check_glb_bounds.py` (estructura/bounds, 281/281 GLB del repo),
  `tools/cars/wheel_dump` (ruedas del motor por coche).
- Sondas de orientacion DESCARTADAS (fallan calibracion): color por
  extremos (2/16), auto_yaw por brillo (6 vs 2), invernadero/techo
  (signo contradice ground truth por tipo de coche). Sin verificacion
  visual fiable, NO rotar coches a ciegas: usar nombres de malla
  (Hood/Trunk/Headlights/Brakelights) o dejar el --yaw del batch.
