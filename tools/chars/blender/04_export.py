"""Etapa 3: export GLB + verificacion por re-importacion (skill: glb hygiene).
"""
import bpy, os, json

SRC = '/tmp/blchar/04_ps2.blend'
OUT = '/tmp/blchar/anime_ps2_v2.glb'

bpy.ops.wm.open_mainfile(filepath=SRC)

# glTF solo exporta Principled: rewirar Toon -> Principled (solo en memoria, no se guarda)
def to_principled(m, color=None, tex=None):
    nt = m.node_tree
    out = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
    pr = nt.nodes.new('ShaderNodeBsdfPrincipled')
    if tex is not None:
        t = nt.nodes.new('ShaderNodeTexImage')
        t.image = bpy.data.images.load(tex)
        t.interpolation = 'Closest'
        nt.links.new(t.outputs['Color'], pr.inputs['Base Color'])
    elif color is not None:
        pr.inputs['Base Color'].default_value = (*color, 1)
    nt.links.new(pr.outputs[0], out.inputs[0])

to_principled(bpy.data.materials['piel_ps2'], tex='/tmp/blchar/face_ps2.png')
to_principled(bpy.data.materials['pelo_ps2'], color=(0.22, 0.50, 0.64))
to_principled(bpy.data.materials['pelo_osc_ps2'], color=(0.13, 0.31, 0.42))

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
json.dump(report, open('/tmp/blchar/export_verification_ps2.json', 'w'), indent=2)
print('EXPORT OK')
