"""Render de critica: 3 vistas low-res con Cycles CPU.
Uso: python render_preview.py <blend> <outdir> [samples]
"""
import bpy, sys, math, os

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
blend, outdir = argv[0], argv[1]
samples = int(argv[2]) if len(argv) > 2 else 48

bpy.ops.wm.open_mainfile(filepath=blend)
os.makedirs(outdir, exist_ok=True)

scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = samples
scene.cycles.device = 'CPU'
scene.render.resolution_x = 512
scene.render.resolution_y = 512
scene.render.film_transparent = True
scene.view_settings.view_transform = 'Standard'

# fondo neutro
world = bpy.data.worlds.new('fondo')
world.use_nodes = True
world.node_tree.nodes['Background'].inputs[0].default_value = (0.9, 0.9, 0.92, 1)
world.node_tree.nodes['Background'].inputs[1].default_value = 1.0
scene.world = world

# luz suave
key = bpy.data.lights.new('key', 'AREA')
key.energy = 500
key.size = 2
ko = bpy.data.objects.new('key', key)
bpy.context.collection.objects.link(ko)
ko.rotation_euler = (math.radians(50), 0, math.radians(-30))
fill = bpy.data.lights.new('fill', 'AREA')
fill.energy = 220
fill.size = 3
fo = bpy.data.objects.new('fill', fill)
bpy.context.collection.objects.link(fo)
fo.rotation_euler = (math.radians(70), 0, math.radians(60))

# encuadre: centro del contenido
import mathutils
mins = mathutils.Vector((1e9,) * 3)
maxs = mathutils.Vector((-1e9,) * 3)
deps = bpy.context.evaluated_depsgraph_get()
for o in scene.objects:
    if o.type == 'MESH':
        for c in o.bound_box:
            w = o.matrix_world @ mathutils.Vector(c)
            mins = mathutils.Vector(map(min, mins, w))
            maxs = mathutils.Vector(map(max, maxs, w))
center = (mins + maxs) / 2
radius = max((maxs - mins).length / 2, 0.01)

views = {
    'front': mathutils.Vector((0, radius * 0.15, -radius * 2.6)),
    'tres_cuartos': mathutils.Vector((-radius * 1.9, radius * 0.8, -radius * 2.0)),
    'perfil': mathutils.Vector((-radius * 2.6, radius * 0.15, 0)),
}
cam_data = bpy.data.cameras.new('cam')
cam = bpy.data.objects.new('cam', cam_data)
bpy.context.collection.objects.link(cam)
scene.camera = cam
for name, pos in views.items():
    cam.location = center + pos
    # apuntar al centro (camara mira -Z local; +Y es up en view)
    d = (center - cam.location).normalized()
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = f'{outdir}/{name}.png'
    bpy.ops.render.render(write_still=True)
    print('render', name)
print('PREVIEW OK')
