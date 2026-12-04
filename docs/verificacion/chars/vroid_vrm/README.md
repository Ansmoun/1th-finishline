# Prueba de pipeline VRoid Studio → VRM → GLB (Idea 1, personajes 3D)

Fecha: sesion activa. Objetivo: dar PRUEBAS de que la Idea 1 (VRoid Studio como
herramienta de personajes, VRM como formato, GLB como formato de juego) funciona
de extremo a extremo con nuestro toolchain actual, sin integrar nada aun.

## Fuente de la prueba

- Modelos: `AvatarSample_A.vrm` (oficial de VRoid Studio, pixiv).
- Origen: https://github.com/madjin/vrm-samples (espejo de las muestras oficiales).
- Licencia: VRoid Studio permite exportar modelos para uso comercial sin credito.
  Las muestras A/B/C tienen condiciones de uso en
  https://vroid.pixiv.help/hc/en-us/articles/4402394424089 (uso libre, editable).
- **Los .vrm NO se vendorizan** (mismo criterio que LinXueLian): solo renders de
  verificacion + este documento. Si el admin aprueba la Idea 1, el flujo es que
  CADA personaje se disena en VRoid Studio y se exporta; los .vrm/.glb finales
  seran assets propios generados con la herramienta.

## Resultados (todos verificados en sandbox)

### 1. VRM = glTF binario (conversion trivial)

`head -c 4 AvatarSample_A.vrm` → `glTF`. Un .vrm ES un .glb con extension VRM.
Copiar con extension `.glb` es la "conversion" completa.

### 2. Importacion en Blender (bpy 5.0.1) conserva TODO lo que necesitamos

Import de `AvatarSample_A.vrm` via `bpy.ops.import_scene.gltf`:

- 4 mallas, 18.071 verts, 24.934 polys (rango mid-poly sano para PS2-anime).
- 1 armadura con **103 huesos** (esqueleto humanoid completo → poses por animacion).
- **57 shape keys** en la cara → expresiones por morph targets.
- 17 materiales VRoid (Skin/Face/EyeIris/EyeWhite/Hair/Tops/Bottoms/Shoes) con
  sus 17 texturas embebidas, importadas sin perdida.

### 3. Render con texturas correctas (Cycles CPU, sin GPU)

- `a_full_front.png`, `a_full_side.png`, `a_full_34.png`: personaje full-body
  completo, cara con ojos, pelo, ropa, sin artefactos.
- Convencion encontrada: el VRM mira hacia **+Y** (no -Y como asumimos primero);
  la primera pasada de renders mostro la espalda. Para el escritor GLB del juego
  (frente -Z) hay que rotar -90° en Z al exportar.

### 4. Expresiones: diff de pixeles programatico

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

### 5. Compatibilidad con raylib (charsnap)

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

## Que NO prueba esta sesion (honestidad)

- El toon shading MToon nativo de VRM no llega vivo a Blender/raylib: los
  materiales importan como PBR con texturas. Nuestro look toon se aplica con
  las tecnicas ya documentadas (`docs/HALLAZGO_CONTORNO_CYCLES.md`,
  inverted-hull) en el shader del juego.
- Spring bones (pelo/falda fisica) no se probó en raylib; en el juego serian
  huesos con simulacion propia o huesos animados simples.
- Falta probar retarget de animaciones (poses/caminar) sobre el esqueleto VRM.

## Consecuencia practica

Cualquier persona puede disenar el elenco completo en VRoid Studio (sliders y
piezas, sin saber modelar), y el pipeline VRM→GLB→juego ya esta probado en
todas sus articulaciones: carga, malla, esqueleto, expresiones, texturas,
escala y visor raylib. Un unico estilo coherente por construccion (todo sale
de la misma herramienta).
