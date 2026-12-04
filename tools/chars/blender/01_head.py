"""Etapa 1 (v3): cabeza anime con perfil de anchura disenado.
Frente = -Z. La silueta vertical se controla con tablas de perfil
(cage densa 32x24 + subsurf 2 = superficie lisa que sigue el perfil).
"""
import bpy, math

bpy.ops.wm.read_factory_settings(use_empty=True)

SEG_U, SEG_V = 32, 24

# perfil de anchura (x) y profundidad (z) por latitud ny (-1..1)
W_KEY = [(1.0, 0.55), (0.85, 0.80), (0.60, 0.95), (0.30, 1.00), (0.05, 0.99),
         (-0.15, 0.94), (-0.40, 0.76), (-0.65, 0.52), (-0.85, 0.30), (-1.0, 0.13)]
D_KEY = [(1.0, 0.56), (0.60, 0.88), (0.20, 1.00), (-0.20, 0.94), (-0.55, 0.76),
         (-0.85, 0.50), (-1.0, 0.28)]
Y_TOP, Y_BOT = 1.20, 0.90   # craneo alargado, menton recogido

def profile(keys, ny):
    if ny >= keys[0][0]: return keys[0][1]
    for (y0, v0), (y1, v1) in zip(keys, keys[1:]):
        if y1 <= ny <= y0:
            t = (y0 - ny) / (y0 - y1)
            return v0 + (v1 - v0) * t
    return keys[-1][1]

verts, faces = [], []
for j in range(SEG_V + 1):
    theta = math.pi * j / SEG_V
    ny = math.cos(theta)
    wy = profile(W_KEY, ny)
    dz = profile(D_KEY, ny)
    ys = ny * (Y_TOP if ny > 0 else Y_BOT)
    for i in range(SEG_U + 1):
        phi = 2 * math.pi * i / SEG_U
        x = math.sin(theta) * math.cos(phi) * wy
        z = math.sin(theta) * math.sin(phi) * dz
        # menton proyectado al frente
        if ny < -0.7:
            z -= 0.14 * (-ny - 0.7) / 0.3
        # cara ligeramente plana al frente
        if z < 0 and -0.6 < ny < 0.4:
            z *= 0.90
        verts.append((x, ys, z))

for j in range(SEG_V):
    for i in range(SEG_U):
        a = j * (SEG_U + 1) + i
        b = a + 1
        c = a + SEG_U + 1
        d = c + 1
        faces.append((a, b, d, c))

mesh = bpy.data.meshes.new('cabeza')
mesh.from_pydata(verts, [], faces)
mesh.validate()
mesh.update()
obj = bpy.data.objects.new('cabeza', mesh)
bpy.context.collection.objects.link(obj)
obj.scale = (0.105, 0.112, 0.105)
mod = obj.modifiers.new('Subsurf', 'SUBSURF')
mod.levels = 2
mod.render_levels = 2
for p in mesh.polygons:
    p.use_smooth = True

mat = bpy.data.materials.new('piel')
mat.use_nodes = True
mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (1.0, 0.88, 0.80, 1.0)
obj.data.materials.append(mat)

bpy.ops.wm.save_as_mainfile(filepath='/tmp/blchar/01_cabeza.blend')
print('etapa 1 v3 OK')
