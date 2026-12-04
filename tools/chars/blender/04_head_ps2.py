"""Etapa 4: cabeza PS2-style (Naruto Ultimate Ninja / Budokai Tenkaichi 3).
Receta de la epoca (verificada en investigacion):
- bajo poligonaje (cabeza ~350 tris), sin subsurf
- rasgos faciales PINTADOS en textura 512x512 (expresiones = swap de textura)
- luz/sombra horneadas en la textura (mejilla, parpado, bajo flequillo)
- pelo: mechones angulares gruesos (piramides de 6 lados), flat shading
- contorno: inverted hull (cascaron con winding invertido; RLSW y la mayoria
  de renderers con culling muestran solo el borde negro)
Toon shading para el preview en Cycles; el GLB exporta baseColor plano.
"""
import bpy, bmesh, math, mathutils, random
from PIL import Image, ImageDraw

OUT_BLEND = '/tmp/blchar/04_ps2.blend'
TEX = '/tmp/blchar/face_ps2.png'

# ---------------- 1. textura de cara pintada ----------------
S = 512
im = Image.new('RGB', (S, S), (252, 224, 202))
d = ImageDraw.Draw(im)

def ux(u): return u * S
def vy(v): return (1.0 - v) * S          # v=0 corona abajo en PIL, v=1 menton arriba

def E(v0, v1):
    """y-box PIL ordenada desde dos valores v (corona->menton)."""
    a, b = vy(v0), vy(v1)
    return (min(a, b), max(a, b))

U_FACE = 0.75                             # frente (-Z) en la parametrizacion esferica
# sombras horneadas: bajo flequillo, sien, bajo labio, cuello
a, b = E(0.42, 0.50); d.ellipse([ux(0.63), a, ux(0.87), b], fill=(240, 205, 184))
a, b = E(0.60, 0.72); d.ellipse([ux(0.60), a, ux(0.90), b], fill=(244, 212, 192))
# rubor
for side in (-1, 1):
    cx = U_FACE + side * 0.075
    a, b = E(0.575, 0.615); d.ellipse([ux(cx - 0.045), a, ux(cx + 0.045), b], fill=(250, 195, 180))

# ojos anime pintados (grandes, chunky)
EYE_V = 0.485
for side in (-1, 1):
    ex = U_FACE + side * 0.058
    x0, x1 = ux(ex - 0.043), ux(ex + 0.043)
    yt, yb = vy(EYE_V + 0.045), vy(EYE_V - 0.030)
    # blanco almendra angular
    d.polygon([(x0, (yt + yb) / 2), (x0 + 12, yt + 6), ((x0 + x1) / 2, yt),
               (x1 - 12, yt + 6), (x1, (yt + yb) / 2),
               (x1 - 14, yb - 2), ((x0 + x1) / 2, yb), (x0 + 14, yb - 2)],
              fill=(255, 255, 255))
    # iris grande con pupila y brillo
    icx, icy = ex, (EYE_V + 0.012)
    r = 0.030
    a, b = E(icy - r * 1.15, icy + r * 1.15)
    d.ellipse([ux(icx - r), a, ux(icx + r), b], fill=(58, 132, 180))
    a, b = E(icy - r * 0.5, icy + r * 0.5)
    d.ellipse([ux(icx - r * 0.45), a, ux(icx + r * 0.45), b], fill=(20, 26, 38))
    a, b = E(icy + r * 0.45, icy + r * 0.9)
    d.ellipse([ux(icx - r * 0.55), a, ux(icx - r * 0.15), b], fill=(235, 250, 255))
    # pestana superior gruesa (linea negra marcada)
    d.line([(x0, (yt + yb) / 2), (x0 + 10, yt + 4), ((x0 + x1) / 2, yt - 2),
            (x1 - 10, yt + 4), (x1, (yt + yb) / 2)], fill=(15, 15, 22), width=7)
    # ceja gruesa
    byt = vy(EYE_V + 0.085)
    d.line([(ux(ex - 0.040), byt + 4), ((ux(ex)), byt - 3), (ux(ex + 0.040), byt + 2)],
           fill=(30, 60, 78), width=8)

# boca pequena marcada
MY = 0.635
d.line([(ux(U_FACE - 0.030), vy(MY + 0.006)), (ux(U_FACE), vy(MY + 0.016)),
        (ux(U_FACE + 0.030), vy(MY + 0.006))], fill=(88, 42, 40), width=7)
# nariz: punto/sombra sutil
a, b = E(0.565, 0.565); d.ellipse([ux(U_FACE - 3), a - 2, ux(U_FACE + 3), b + 2], fill=(235, 190, 170))

im.save(TEX)

# ---------------- 2. materiales toon ----------------
bpy.ops.wm.read_factory_settings(use_empty=True)

def toon_mat(name, base, size=0.35, smooth=0.1):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    toon = nt.nodes.new('ShaderNodeBsdfToon')
    toon.inputs['Color'].default_value = (*base, 1)
    toon.inputs['Size'].default_value = size
    toon.inputs['Smooth'].default_value = smooth
    nt.links.new(toon.outputs[0], out.inputs[0])
    return m

def skin_mat():
    m = bpy.data.materials.new('piel_ps2')
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    toon = nt.nodes.new('ShaderNodeBsdfToon')
    toon.inputs['Size'].default_value = 0.5
    toon.inputs['Smooth'].default_value = 0.15
    tex = nt.nodes.new('ShaderNodeTexImage')
    tex.image = bpy.data.images.load(TEX)
    tex.interpolation = 'Closest'          # PS2: filtrado closest
    nt.links.new(tex.outputs['Color'], toon.inputs['Color'])
    nt.links.new(toon.outputs[0], out.inputs[0])
    return m

M_SKIN = skin_mat()
M_HAIR = toon_mat('pelo_ps2', (0.22, 0.50, 0.64))
M_HAIR_D = toon_mat('pelo_osc_ps2', (0.13, 0.31, 0.42))
M_LINE = bpy.data.materials.new('contorno')
M_LINE.use_nodes = True
nt = M_LINE.node_tree
for n in list(nt.nodes):
    nt.nodes.remove(n)
out = nt.nodes.new('ShaderNodeOutputMaterial')
geo = nt.nodes.new('ShaderNodeNewGeometry')
mix = nt.nodes.new('ShaderNodeMixShader')
em = nt.nodes.new('ShaderNodeEmission')
em.inputs['Color'].default_value = (0.0015, 0.0015, 0.002, 1)
tr = nt.nodes.new('ShaderNodeBsdfTransparent')
nt.links.new(geo.outputs['Backfacing'], mix.inputs['Fac'])
nt.links.new(tr.outputs[0], mix.inputs[1])
nt.links.new(em.outputs[0], mix.inputs[2])
nt.links.new(mix.outputs[0], out.inputs[0])
# GLB: contorno exportado como negro plano
M_LINE.diffuse_color = (0.0015, 0.0015, 0.002, 1)

# ---------------- 3. cabeza low-poly con UV + perfil ----------------
SEG_U, SEG_V = 16, 11
W_KEY = [(1.0, 0.55), (0.85, 0.80), (0.60, 0.95), (0.30, 1.00), (0.05, 0.99),
         (-0.15, 0.94), (-0.40, 0.76), (-0.65, 0.52), (-0.85, 0.30), (-1.0, 0.13)]
D_KEY = [(1.0, 0.56), (0.60, 0.88), (0.20, 1.00), (-0.20, 0.94), (-0.55, 0.76),
         (-0.85, 0.50), (-1.0, 0.28)]
Y_TOP, Y_BOT = 1.20, 0.90
SC = 0.105

def profile(keys, ny):
    if ny >= keys[0][0]: return keys[0][1]
    for (y0, v0), (y1, v1) in zip(keys, keys[1:]):
        if y1 <= ny <= y0:
            t = (y0 - ny) / (y0 - y1)
            return v0 + (v1 - v0) * t
    return keys[-1][1]

verts, faces, uvs = [], [], []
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
        if ny < -0.7:
            z -= 0.14 * (-ny - 0.7) / 0.3
        if z < 0 and -0.6 < ny < 0.4:
            z *= 0.90
        verts.append((x * SC, ys * 0.112, z * SC))
        uvs.append((i / SEG_U, j / SEG_V))
for j in range(SEG_V):
    for i in range(SEG_U):
        a = j * (SEG_U + 1) + i
        faces.append((a, a + 1, a + SEG_U + 2, a + SEG_U + 1))

mesh = bpy.data.meshes.new('cabeza')
mesh.from_pydata(verts, [], faces)
uv_layer = mesh.uv_layers.new()
for poly in mesh.polygons:
    for li in poly.loop_indices:
        vi = mesh.loops[li].vertex_index
        uv_layer.data[li].uv = uvs[vi]
mesh.validate(); mesh.update()
for p in mesh.polygons:
    p.use_smooth = True
head = bpy.data.objects.new('cabeza', mesh)
bpy.context.collection.objects.link(head)
head.data.materials.append(M_SKIN)

# ---------------- 4. pelo: casquete bajo + mechones angulares ----------------
def tube(p0, p1, r0, r1, seg=6):
    """Piramide tronco-conica angular entre dos puntos (flat shaded)."""
    ax, ay, az = p0; bx, by, bz = p1
    dvec = mathutils.Vector((bx - ax, by - ay, bz - az))
    ln = max(dvec.length, 1e-9)
    dvec.normalize()
    ref = mathutils.Vector((0, 1, 0)) if abs(dvec.dot(mathutils.Vector((0, 1, 0)))) < 0.9 \
        else mathutils.Vector((1, 0, 0))
    s = dvec.cross(ref).normalized()
    u = dvec.cross(s).normalized()
    vv, ff = [], []
    p0v = mathutils.Vector(p0); p1v = mathutils.Vector(p1)
    for i in range(seg):
        a = 2 * math.pi * i / seg
        vv.append(p0v + s * (r0 * math.cos(a)) + u * (r0 * math.sin(a)))
    for i in range(seg):
        a = 2 * math.pi * i / seg
        vv.append(p1v + s * (r1 * math.cos(a)) + u * (r1 * math.sin(a)))
    for i in range(seg):
        j = (i + 1) % seg
        ff.append((i, j, seg + j, seg + i))
    ff.append(tuple(range(seg - 1, -1, -1)))
    ff.append(tuple(range(seg, 2 * seg)))
    me = bpy.data.meshes.new('lock')
    me.from_pydata(vv, [], ff)
    me.validate(); me.update()
    return me

def add_lock(p0, p1, r0, r1, mat, name):
    o = bpy.data.objects.new(name, tube(p0, p1, r0, r1))
    bpy.context.collection.objects.link(o)
    o.data.materials.append(mat)
    for p in o.data.polygons:
        p.use_smooth = False
    return o

# casquete bajo (dome, 14x5, sin cara frontal baja)
cap_v, cap_f = [], []
CU, CV = 14, 5
for j in range(CV + 1):
    ny = 1.0 - 1.30 * j / CV
    theta = math.acos(max(-1, min(1, ny / 1.2 if ny > 0 else ny / 0.9)))
    wy = 0.55 if ny > 0.85 else (0.95 if ny > 0.3 else 1.06)
    dz = 0.56 if ny > 0.85 else (0.9 if ny > 0.2 else 1.12)
    ys = ny * 1.2 if ny > 0 else ny * 0.9
    for i in range(CU + 1):
        phi = 2 * math.pi * i / CU
        cap_v.append((math.sin(theta) * math.cos(phi) * wy * SC * 1.09,
                      (ys + 0.035) * 0.112,
                      math.sin(theta) * math.sin(phi) * dz * SC * 1.09))
for j in range(CV):
    ny_mid = 1.0 - 1.30 * (j + 0.5) / CV
    for i in range(CU):
        phi_mid = 2 * math.pi * (i + 0.5) / CU
        if math.sin(phi_mid) < 0 and ny_mid < 0.55:
            continue
        a = j * (CU + 1) + i
        cap_f.append((a, a + 1, a + CU + 2, a + CU + 1))
cm = bpy.data.meshes.new('pelo_cap')
cm.from_pydata(cap_v, [], cap_f)
cm.validate(); cm.update()
cap = bpy.data.objects.new('pelo_cap', cm)
bpy.context.collection.objects.link(cap)
cap.data.materials.append(M_HAIR_D)
for p in cm.polygons:
    p.use_smooth = False

random.seed(11)
# flequillo: 7 puntas gruesas angulares
for k in range(7):
    fx = -0.066 + 0.132 * k / 6
    hang = 0.048 + 0.016 * math.sin(math.pi * k / 6) + random.uniform(-0.008, 0.008)
    tip = (fx * 1.05, 0.105 - hang, -0.0935)
    add_lock((fx, 0.105, -0.072 - 0.014 * math.cos(math.pi * k / 6)),
             tip, 0.016, 0.002, M_HAIR, f'flequillo_{k}')
# laterales: 2 por lado gruesas
for side in (-1, 1):
    add_lock((side * 0.086, 0.105, -0.010),
             (side * 0.097, 0.155 - 0.145, -0.038), 0.017, 0.003, M_HAIR, f'lateral_{side}_0')
    add_lock((side * 0.082, 0.105, 0.014),
             (side * 0.092, 0.155 - 0.105, -0.012), 0.015, 0.003, M_HAIR, f'lateral_{side}_1')
# nuca: 5 puntas
for k in range(5):
    bx = -0.068 + 0.136 * k / 4
    add_lock((bx, 0.10, 0.082),
             (bx * 1.12, 0.005 - 0.018 * (k % 2), 0.072), 0.015, 0.004, M_HAIR, f'nuca_{k}')
# 2 espinas superiores (silueta anime)
add_lock((0.02, 0.130, -0.01), (0.075, 0.195, -0.03), 0.016, 0.001, M_HAIR, 'spike_top_0')
add_lock((-0.03, 0.130, 0.01), (-0.085, 0.185, 0.03), 0.016, 0.001, M_HAIR, 'spike_top_1')

# ---------------- 5. inverted hull (contorno) ----------------
def add_hull(obj, thick=0.006):
    deps = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(obj.evaluated_get(deps))
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.normal_update()
    for v in bm.verts:
        v.co += v.normal * thick
    frontera = [e for e in bm.edges if not e.is_manifold]
    if frontera:
        bmesh.ops.holes_fill(bm, edges=frontera, sides=64)
    hull = bpy.data.meshes.new(obj.name + '_contorno')
    bm.to_mesh(hull)
    bm.free()
    o = bpy.data.objects.new(obj.name + '_contorno', hull)
    bpy.context.collection.objects.link(o)
    hull.materials.append(M_LINE)
    o.visible_shadow = False
    return o

add_hull(head)
add_hull(cap)

bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
tris = sum(len(p.vertices) - 2 for o in bpy.context.scene.objects
           if o.type == 'MESH' for p in o.data.polygons)
print(f'etapa 4 OK: {len(bpy.context.scene.objects)} objetos, ~{tris} tris')
