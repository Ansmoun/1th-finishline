"""Render de silueta: ortografico, material rojo flat, alpha.
Uso: python render_ortho.py <blend> <outpng>
"""
import bpy, sys, math, os, mathutils

argv = sys.argv[1:]
blend, outpng = argv[0], argv[1]

bpy.ops.wm.open_mainfile(filepath=blend)

deps = bpy.context.evaluated_depsgraph_get()
mins = mathutils.Vector((1e9,) * 3)
maxs = mathutils.Vector((-1e9,) * 3)
for o in bpy.context.scene.objects:
    if o.type == 'MESH':
        oe = o.evaluated_get(deps)
        for c in oe.bound_box:
            w = oe.matrix_world @ mathutils.Vector(c)
            mins = mathutils.Vector(map(min, mins, w))
            maxs = mathutils.Vector(map(max, maxs, w))
print('BBOX min', tuple(round(v, 4) for v in mins))
print('BBOX max', tuple(round(v, 4) for v in maxs))
center = (mins + maxs) / 2
size = max(maxs - mins)

scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 16
scene.cycles.device = 'CPU'
scene.render.film_transparent = True
scene.render.resolution_x = 512
scene.render.resolution_y = 512

# material rojo para silueta inequivoca
for m in list(bpy.data.materials):
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs[0].default_value = (1, 0, 0, 1)
    em.inputs[1].default_value = 1.0
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(em.outputs[0], out.inputs[0])

cam_data = bpy.data.cameras.new('cam')
cam_data.type = 'ORTHO'
cam_data.ortho_scale = size * 1.3
cam = bpy.data.objects.new('cam', cam_data)
bpy.context.collection.objects.link(cam)
scene.camera = cam
cam.location = center + mathutils.Vector((0, size * 0.1, -3))
d = (center - cam.location).normalized()
cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()

light = bpy.data.lights.new('sun', 'SUN')
lo = bpy.data.objects.new('sun', light)
bpy.context.collection.objects.link(lo)
lo.rotation_euler = (math.radians(35), 0, math.radians(-20))

scene.render.filepath = outpng
bpy.ops.render.render(write_still=True)
print('ORTHO OK')
