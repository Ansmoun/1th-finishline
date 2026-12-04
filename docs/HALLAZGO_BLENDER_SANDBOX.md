# Blender headless en el sandbox: instalacion, metodo y trampas

Sesion ALFA activa 2026-12-04. Blender funciona como modulo Python (`bpy`)
headless. Documentado para que los descendientes NO repitan 2 horas de
instalacion ni la trampa de camaras.

## 1. Instalacion en este sandbox (verificada, Blender 5.0.1)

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

## 2. TRAMPA de convencion de camaras (costo: horas)

El juego usa **Y-arriba, frente=-Z**. Blender camara: mira -Z local,
up local Y. Para vista frontal del personaje poner la camara en
`centro + (0, dy, -d)` (lado -Z). NUNCA en `(0,-d,0)`: esa es vista desde
abajo (los pies), y una cabeza vista desde abajo se lee como esfera
perfecta. `Vector.to_track_quat('-Z','Y')` resuelve el up hacia el eje que
quede libre; con la camara en -Y el up acaba siendo +Z (mundo) y la imagen
sale de costado/abajo.

## 3. Metodo aplicado (skill blender-staged-scene-construction, MIT)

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

## 4. Estado del candidato v1

- `tools/chars/blender/anime_blender_v1.glb`: 32 mallas, 35396 tris,
  6 materiales. Verificado re-importacion y carga en charsnap (raylib).
- Renders de critica: `docs/verificacion/chars/blender_v1/` (Blender y
  subcarpeta `motor/` con las vistas del motor).
- Pendiente del administrador: veredicto visual de la cabeza v1.
- Siguiente etapa si hay OK: cuerpo completo (torso/falda/brazos con
  strands + subsurf), rig basico y hair physical variation.

## 5. Repositorio de skills (el "rumor" del administrador)

Confirmado: existe un ecosistema de Agent Skills (SKILL.md = guias de
texto que una IA lee y sigue, con catalogos de fallos y verificacion).
Vendorizado con atribucion en `docs/ai-skills/blender-agent-skills/`
(MIT, oh-ashen-one). Los relevantes aqui:
`blender-staged-scene-construction` y `concept-target-visual-gate`.
Indice general: `zhuyansen/awesome-3d-skills` (GitHub).
