"""Etapa 2 (v2): pelo, ojos, cejas, boca — posiciones CORREGIDAS.
Referencias de mundo (m): coronilla 0.134, menton -0.101, centro ~0.017.
Linea de ojos ~0.012, boca ~-0.045. Frente de la cara ~-0.092.
"""
import bpy, math, mathutils, random

bpy.ops.wm.open_mainfile(filepath='/tmp/blchar/01_cabeza.blend')

HAIR = (0.23, 0.52, 0.66, 1)
HAIR_D = (0.13, 0.32, 0.44, 1)
EYE_IRIS = (0.15, 0.45, 0.62, 1)
DARK = (0.02, 0.02, 0.03, 1)
SKIN = (1.0, 0.88, 0.80, 1)

def mat(name, color):
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = color
    m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 0.55
    return m

M_HAIR, M_HAIR_D, M_IRIS, M_DARK, M_SKIN, M_WHITE = (mat('pelo', HAIR), mat('pelo_osc', HAIR_D),
    mat('iris', EYE_IRIS), mat('oscuro', DARK), mat('piel', SKIN), mat('blanco', (0.95, 0.95, 0.97, 1)))

def link(obj, material):
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(material)
    for p in obj.data.polygons:
        p.use_smooth = True
    mod = obj.modifiers.new('Subsurf', 'SUBSURF')
    mod.levels = 1
    mod.render_levels = 2
    return obj

def strand(path, radii, seg=7):
    verts, faces = [], []
    up = mathutils.Vector((0, 1, 0))
    pts = [mathutils.Vector(p) for p in path]
    for k, (p, r) in enumerate(zip(pts, radii)):
        d = (pts[min(k+1, len(pts)-1)] - pts[max(k-1, 0)])
        if d.length < 1e-6: d = mathutils.Vector((0, 0, 1))
        d.normalize()
        ref = up if abs(d.dot(up)) < 0.9 else mathutils.Vector((1, 0, 0))
        s = d.cross(ref).normalized()
        u = d.cross(s).normalized()
        for i in range(seg):
            a = 2 * math.pi * i / seg
            verts.append(p + s * (r * math.cos(a)) + u * (r * math.sin(a)))
    n = len(pts)
    for k in range(n - 1):
        for i in range(seg):
            a = k * seg + i
            b = k * seg + (i + 1) % seg
            faces.append((a, b, a + seg, b + seg))
    faces.append(tuple(range(seg - 1, -1, -1)))
    base = seg * (n - 1)
    faces.append(tuple(range(base, base + seg)))
    mesh = bpy.data.meshes.new('strand')
    mesh.from_pydata(verts, [], faces)
    mesh.validate()
    mesh.update()
    return mesh

def new_obj(name, mesh, material):
    o = bpy.data.objects.new(name, mesh)
    return link(o, material)

def sphere_obj(name, scale, loc, material, seg=14, rings=8):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=rings, radius=1)
    o = bpy.context.object
    o.name = name
    o.scale = scale
    o.location = loc
    o.data.materials.append(material)
    for p in o.data.polygons: p.use_smooth = True
    sm = o.modifiers.new('S', 'SUBSURF'); sm.levels = 1; sm.render_levels = 1
    return o

# ---------- pelo: casquete con linea de nacimiento (frente expuesta bajo ny=0.55) ----------
SC = 0.105
cap_verts, cap_faces = [], []
SEG_U, SEG_V = 28, 12
HL_J = 5          # fila de hairline al frente
for j in range(SEG_V + 1):
    ny = 1.0 - 1.28 * j / SEG_V
    theta = math.acos(max(-1, min(1, ny / 1.2 if ny > 0 else ny / 0.9)))
    wy = 0.55 if ny > 0.85 else (0.95 if ny > 0.3 else 1.03)
    dz = 0.56 if ny > 0.85 else (0.9 if ny > 0.2 else 1.10)
    ys = ny * 1.2 if ny > 0 else ny * 0.9
    for i in range(SEG_U + 1):
        phi = 2 * math.pi * i / SEG_U
        x = math.sin(theta) * math.cos(phi) * wy * SC * 1.07
        z = math.sin(theta) * math.sin(phi) * dz * SC * 1.07
        cap_verts.append((x, (ys + 0.035) * 0.112, z))
for j in range(SEG_V):
    ny_mid = 1.0 - 1.28 * (j + 0.5) / SEG_V
    for i in range(SEG_U):
        # frente (z<0): exponer desde la fila hairline hacia abajo
        phi_mid = 2 * math.pi * (i + 0.5) / SEG_U
        front = math.sin(phi_mid) < 0
        if front and ny_mid < 0.55:
            continue
        a = j * (SEG_U + 1) + i; b = a + 1
        c = a + SEG_U + 1; d = c + 1
        cap_faces.append((a, b, d, c))
mesh = bpy.data.meshes.new('pelo_cap')
mesh.from_pydata(cap_verts, [], cap_faces)
mesh.validate(); mesh.update()
new_obj('pelo_cap', mesh, M_HAIR_D)

# ---------- mechones ----------
def lock(p0, p1, p2, r0, r1, r2, name):
    return new_obj(name, strand([p0, p1, p2], [r0, r1, r2], seg=7), M_HAIR)

random.seed(7)
# flequillo: del borde del casquete (~y 0.10) colgando hasta ~y 0.04 sobre la frente
for k in range(7):
    fx = -0.064 + 0.128 * k / 6
    hang = 0.042 + 0.016 * math.sin(math.pi * k / 6) + random.uniform(-0.007, 0.007)
    top = (fx, 0.105, -0.070 - 0.014 * math.cos(math.pi * k / 6))
    mid = (fx * 1.05, 0.072, -0.0895)
    end = (fx * 1.03, 0.105 - hang, -0.0885)
    lock(top, mid, end, 0.0125, 0.0090, 0.002, f'flequillo_{k}')

# laterales: caen junto a las mejillas hasta ~menton
for side in (-1, 1):
    for k, drop in enumerate((0.13, 0.10)):
        top = (side * 0.084, 0.10, -0.008 + 0.02 * k)
        mid = (side * 0.094, 0.045, -0.050)
        end = (side * 0.090, 0.10 - drop, -0.030)
        lock(top, mid, end, 0.012, 0.0085, 0.003, f'lateral_{side}_{k}')

# nuca
for k in range(5):
    bx = -0.066 + 0.132 * k / 4
    top = (bx, 0.105, 0.080)
    end = (bx * 1.1, 0.005 - 0.015 * (k % 2), 0.070)
    lock(top, (bx * 1.08, 0.05, 0.092), end, 0.011, 0.0085, 0.004, f'nuca_{k}')

# ahoge
lock((0.0, 0.130, 0.0), (0.010, 0.168, 0.008), (0.028, 0.148, 0.018), 0.008, 0.005, 0.001, 'ahoge')

# ---------- ojos ----------
EY = 0.014
for side in (-1, 1):
    ex = side * 0.045
    sphere_obj(f'ojo_{side}', (0.0185, 0.0195, 0.0095), (ex, EY, -0.0800), M_WHITE, 16, 10)
    sphere_obj(f'iris_{side}', (0.0110, 0.0130, 0.0055), (ex, EY - 0.001, -0.0865), M_IRIS, 14, 8)
    sphere_obj(f'pupila_{side}', (0.0050, 0.0066, 0.0060), (ex, EY - 0.002, -0.0895), M_DARK, 12, 6)
    sphere_obj(f'brillo_{side}', (0.0030, 0.0038, 0.0030), (ex - side * 0.0038, EY + 0.0045, -0.0910), M_WHITE, 10, 6)
    new_obj(f'pestana_{side}',
            strand([(ex - 0.0165, EY + 0.016, -0.0820),
                    (ex, EY + 0.020, -0.0880),
                    (ex + 0.0165, EY + 0.016, -0.0820)],
                   [0.0021, 0.0026, 0.0021], seg=6), M_DARK)
    new_obj(f'ceja_{side}',
            strand([(ex - 0.0155, EY + 0.030, -0.0760),
                    (ex, EY + 0.034, -0.0820),
                    (ex + 0.0155, EY + 0.028, -0.0760)],
                   [0.0015, 0.0019, 0.0015], seg=6), M_HAIR)

# ---------- boca ----------
new_obj('boca',
        strand([(-0.014, -0.046, -0.0800), (0.0, -0.050, -0.0845), (0.014, -0.046, -0.0800)],
               [0.0012, 0.0016, 0.0012], seg=6), M_DARK)

bpy.ops.wm.save_as_mainfile(filepath='/tmp/blchar/02_personaje.blend')
print('etapa 2 v2 OK:', len(bpy.context.scene.objects), 'objetos')
