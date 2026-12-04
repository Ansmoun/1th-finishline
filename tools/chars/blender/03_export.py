"""Etapa 3: export GLB + verificacion por re-importacion (skill: glb hygiene).
"""
import bpy, os, json

SRC = '/tmp/blchar/02_personaje.blend'
OUT = '/tmp/blchar/anime_blender_v1.glb'

bpy.ops.wm.open_mainfile(filepath=SRC)

# aplicar modifiers en copias evaluadas automaticamente via export_apply
bpy.ops.object.select_all(action='DESELECT')
n_mesh = 0
for o in bpy.context.scene.objects:
    if o.type == 'MESH':
        o.select_set(True)
        n_mesh += 1
print('mallas a exportar:', n_mesh)

bpy.ops.export_scene.gltf(
    filepath=OUT, use_selection=True, export_format='GLB',
    export_apply=True, export_cameras=False, export_lights=False,
    export_yup=True)

# verificacion: reimportar en escena vacia
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=OUT)
tris = 0
mats = set()
for o in bpy.context.scene.objects:
    if o.type == 'MESH':
        me = o.data
        tris += sum(len(p.vertices) - 2 for p in me.polygons)
        for m in me.materials:
            if m: mats.add(m.name)
size = os.path.getsize(OUT)
report = {'archivo': OUT, 'bytes': size, 'mallas': n_mesh,
          'tris_reimportados': tris, 'materiales': sorted(mats)}
print('VERIFICACION:', json.dumps(report))
json.dump(report, open('/tmp/blchar/export_verification.json', 'w'), indent=2)
print('EXPORT OK')
