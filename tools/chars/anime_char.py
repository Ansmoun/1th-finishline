"""Genera un personaje anime 3D procedural (v0) a GLB para 1th-finishline.

Conveniente para evaluar el look objetivo (DIRECCION §1bis ronda 3):
personaje anime 3D de formas simples, mid-poly, personalizable por partes.
Sin Blender: geometria parametrica (esferas/conos/cilindros) + texturas
dibujadas con PIL, exportadas con el mismo escritor GLB del proyecto.

Convencion: mira hacia -Z, arriba +Y (igual que los coches). Altura ~1.62 m.
Parametros de color por env var: HAIR, TOP, SKIRT, EYE, SKIN (hex RRGGBB).
"""
import struct, os, io, json, math, sys
from PIL import Image, ImageDraw

OUT = os.environ.get('CARS_OUT', '/tmp/conv/out')
os.makedirs(OUT, exist_ok=True)

def hx(name, default):
    return tuple(int(name[i:i+2], 16) for i in (0, 2, 4)) if name else default

HAIR  = hx(os.environ.get('HAIR'),  (61, 178, 190))   # aqua
TOP   = hx(os.environ.get('TOP'),   (246, 248, 250))  # blanco
SKIRT = hx(os.environ.get('SKIRT'), (36, 48, 82))     # azul marino
EYE   = hx(os.environ.get('EYE'),   (43, 108, 176))   # azul
SKIN  = hx(os.environ.get('SKIN'),  (255, 224, 204))  # piel calida

# ---------------- escritor GLB (mismo patron que tools/cars/convert.py) ----

class GLB:
    def __init__(self):
        self.bin = bytearray(); self.views = []; self.accessors = []
        self.images = []; self.textures = []; self.materials = []
        self.meshes = []; self.nodes = []
    def add_view(self, data):
        while len(self.bin) % 4: self.bin.append(0)
        off = len(self.bin); self.bin += data
        self.views.append({'buffer': 0, 'byteOffset': off, 'byteLength': len(data)})
        return len(self.views) - 1

def f32(arr):
    flat = []
    for t in arr: flat.extend(t)
    return struct.pack(f'<{len(flat)}f', *flat)

def u16(arr): return struct.pack(f'<{len(arr)}H', *arr)

def texbuf(img):
    b = io.BytesIO(); img.save(b, 'PNG', optimize=True); return b

def build_glb(parts, node_defs, name):
    g = GLB(); meshes = []
    for part in parts:
        pos = [v[0] for v in part['verts']]; uv = [v[1] for v in part['verts']]
        idx = part['idx']
        pv = g.add_view(f32(pos))
        mn = [min(p[i] for p in pos) for i in range(3)]
        mx = [max(p[i] for p in pos) for i in range(3)]
        g.accessors.append({'bufferView': pv, 'componentType': 5126, 'count': len(pos),
                            'type': 'VEC3', 'min': mn, 'max': mx}); ai_pos = len(g.accessors)-1
        uvv = g.add_view(f32(uv))
        g.accessors.append({'bufferView': uvv, 'componentType': 5126, 'count': len(uv), 'type': 'VEC2'})
        ai_uv = len(g.accessors)-1
        iv = g.add_view(u16(idx))
        g.accessors.append({'bufferView': iv, 'componentType': 5123, 'count': len(idx), 'type': 'SCALAR'})
        ai_idx = len(g.accessors)-1
        nrm = [[0.0, 0.0, 0.0] for _ in pos]
        for t in range(0, len(idx), 3):
            a, b, c = idx[t], idx[t+1], idx[t+2]
            ux = pos[b][0]-pos[a][0]; uy = pos[b][1]-pos[a][1]; uz = pos[b][2]-pos[a][2]
            vx = pos[c][0]-pos[a][0]; vy = pos[c][1]-pos[a][1]; vz = pos[c][2]-pos[a][2]
            nx = uy*vz-uz*vy; ny = uz*vx-ux*vz; nz = ux*vy-uy*vx
            for w in (a, b, c):
                nrm[w][0] += nx; nrm[w][1] += ny; nrm[w][2] += nz
        for nn in nrm:
            l = (nn[0]**2 + nn[1]**2 + nn[2]**2) ** 0.5
            if l > 1e-12: nn[0] /= l; nn[1] /= l; nn[2] /= l
        nv = g.add_view(f32(nrm))
        g.accessors.append({'bufferView': nv, 'componentType': 5126, 'count': len(nrm), 'type': 'VEC3'})
        ai_nrm = len(g.accessors)-1
        data = part['texbuf'].getvalue()
        ivw = g.add_view(data)
        g.images.append({'bufferView': ivw, 'mimeType': 'image/png'})
        g.textures.append({'source': len(g.images)-1, 'sampler': 0})
        g.materials.append({'name': part['name'],
            'pbrMetallicRoughness': {'baseColorTexture': {'index': len(g.textures)-1},
                                     'metallicFactor': 0.0, 'roughnessFactor': 0.7},
            'doubleSided': True})
        meshes.append({'primitives': [{'attributes': {'POSITION': ai_pos, 'NORMAL': ai_nrm,
                       'TEXCOORD_0': ai_uv}, 'indices': ai_idx, 'material': len(g.materials)-1}]})
    for nd in node_defs:
        node = {'mesh': nd['mesh'], 'name': nd.get('name', '')}
        if 't' in nd: node['translation'] = list(nd['t'])
        g.nodes.append(node)
    gltf = {'asset': {'version': '2.0', 'generator': '1th-finishline anime_char'},
            'scene': 0, 'scenes': [{'nodes': list(range(len(g.nodes)))}],
            'nodes': g.nodes, 'meshes': meshes, 'materials': g.materials,
            'textures': g.textures, 'images': g.images,
            'samplers': [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497}],
            'bufferViews': g.views, 'accessors': g.accessors,
            'buffers': [{'byteLength': len(g.bin)}]}
    bj = json.dumps(gltf, separators=(',', ':')).encode()
    while len(bj) % 4: bj += b' '
    while len(g.bin) % 4: g.bin.append(0)
    total = 12 + 8 + len(bj) + 8 + len(g.bin)
    out = b'glTF' + struct.pack('<II', 2, total)
    out += struct.pack('<I', len(bj)) + b'JSON' + bj
    out += struct.pack('<I', len(g.bin)) + b'BIN\x00' + bytes(g.bin)
    path = os.path.join(OUT, name + '.glb')
    open(path, 'wb').write(out)
    tris = sum(len(p['idx'])//3 for p in parts)
    print(f'{name}.glb: {len(parts)} parts, {tris} tris, {os.path.getsize(path)//1024} KB')
    return path

# ---------------- geometria parametrica -----------------------------------

def sphere(cx, cy, cz, rx, ry, rz, seg_u=20, seg_v=14, umin=0.0, umax=1.0,
           vmin=0.0, vmax=1.0, rot_z_deg=0.0):
    """Esfera escalada con UV recortado a [umin,umax]x[vmin,vmax] (subventana
    de una textura). rot_z gira alrededor del eje Z (para orejas etc)."""
    verts, idx = [], []
    rot = math.radians(rot_z_deg)
    for j in range(seg_v + 1):
        theta = (vmin + (vmax - vmin) * j / seg_v) * math.pi
        for i in range(seg_u + 1):
            phi = (umin + (umax - umin) * i / seg_u) * 2 * math.pi
            x = math.sin(theta) * math.cos(phi)
            y = math.cos(theta)
            z = math.sin(theta) * math.sin(phi)
            xr = x * math.cos(rot) - y * math.sin(rot)
            yr = x * math.sin(rot) + y * math.cos(rot)
            verts.append(((cx + xr * rx, cy + yr * ry, cz + z * rz),
                          (umin + (umax - umin) * i / seg_u,
                           vmin + (vmax - vmin) * j / seg_v)))
    for j in range(seg_v):
        for i in range(seg_u):
            a = j * (seg_u + 1) + i; b = a + 1
            c = a + seg_u + 1; d = c + 1
            idx += [a, b, c, b, d, c]
    return verts, idx

def tube(p0, p1, r0, r1, seg=12, uv_v0=0.0, uv_v1=1.0):
    """Cilindro/cono entre p0 y p1 (puntas en ejes), r0 arriba r1 abajo si
    p1 es el extremo inferior. UV: u alrededor, v a lo largo (uv_v0..uv_v1)."""
    ax, ay, az = p0; bx, by, bz = p1
    dx, dy, dz = bx-ax, by-ay, bz-az
    ln = math.sqrt(dx*dx+dy*dy+dz*dz) or 1e-9
    # base ortonormal: eje = d; ref = perpendicular estable
    if abs(dy) < 0.9:
        ux, uy, uz = 0.0, 0.0, 1.0
    else:
        ux, uy, uz = 1.0, 0.0, 0.0
    # r = d x u normalizado
    rx = dy*uz - dz*uy; ry = dz*ux - dx*uz; rz2 = dx*uy - dy*ux
    rl = math.sqrt(rx*rx+ry*ry+rz2*rz2) or 1e-9
    rx, ry, rz2 = rx/rl, ry/rl, rz2/rl
    # s = d x r
    sx = dy*rz2 - dz*ry; sy = dz*rx - dx*rz2; sz = dx*ry - dy*rx
    verts, idx = [], []
    for i in range(seg + 1):
        ang = 2 * math.pi * i / seg
        ca, sa = math.cos(ang), math.sin(ang)
        nx = rx*ca + sx*sa; ny = ry*ca + sy*sa; nz = rz2*ca + sz*sa
        v = uv_v0 + (uv_v1 - uv_v0) * i / seg
        verts.append(((ax + nx*r0, ay + ny*r0, az + nz*r0), (i/seg, v)))
        verts.append(((bx + nx*r1, by + ny*r1, bz + nz*r1), (i/seg, v)))
    for i in range(seg):
        a = 2*i; b = a+1; c = a+2; d = a+3
        idx += [a, c, b, b, c, d]
    return verts, idx

def cone(cx, cy, cz, rx, rz, y_base, y_tip, seg=8, uv_v0=0.0, uv_v1=1.0):
    """Cono/rectangulo curvo: punta arriba (taper). Base circular en y_base."""
    verts, idx = [], []
    for i in range(seg + 1):
        ang = 2 * math.pi * i / seg
        nx, nz = math.cos(ang), math.sin(ang)
        verts.append(((cx + nx*rx, y_base, cz + nz*rz), (i/seg, uv_v0)))
        verts.append(((cx + nx*0.02, y_tip, cz + nz*0.02), (i/seg, uv_v1)))
    for i in range(seg):
        a = 2*i; b = a+1; c = a+2; d = a+3
        idx += [a, c, b, b, c, d]
    return verts, idx

def merge(*geos):
    verts, idx = [], []
    for v, i in geos:
        off = len(verts)
        verts.extend(v)
        idx.extend(x + off for x in i)
    return verts, idx

# ---------------- texturas -------------------------------------------------

def tex_face():
    """Cara anime: ojos grandes, cejas, boca. El frente del personaje es -Z,
    que en el mapeo esferico cae en u=0.75 (v=0.5). La subventana de cara en
    la textura es u=[0.55,0.95] -> x=[282,486] en S=512: TODA la cara debe
    caber dentro de esa franja de ~205 px."""
    S = 512
    im = Image.new('RGB', (S, S), SKIN)
    d = ImageDraw.Draw(im)
    cx = S * 0.75
    # sombra de pelo en la frente (parte alta de la franja de cara)
    d.ellipse([cx-90, S*0.16, cx+90, S*0.34], fill=tuple(int(c*0.82) for c in HAIR))
    for ex in (cx-45, cx+45):
        ey = S * 0.50
        # ojo blanco (almendra)
        d.polygon([(ex-34, ey-9), (ex-26, ey-27), (ex+26, ey-27), (ex+34, ey-9),
                   (ex+20, ey+21), (ex-20, ey+21)], fill=(255, 255, 255))
        # iris vertical grande
        d.ellipse([ex-17, ey-24, ex+17, ey+23], fill=EYE)
        d.ellipse([ex-11, ey-5, ex+11, ey+23], fill=tuple(int(c*0.55) for c in EYE))
        d.ellipse([ex-4, ey-2, ex+4, ey+19], fill=(20, 24, 34))
        d.ellipse([ex-12, ey-20, ex-3, ey-12], fill=(255, 255, 255))
        d.ellipse([ex+2, ey+4, ex+7, ey+9], fill=(200, 228, 255))
        # parpado superior (linea)
        d.line([(ex-34, ey-11), (ex-26, ey-28), (ex+26, ey-28), (ex+34, ey-11)],
               fill=(40, 36, 44), width=4)
        # ceja
        d.arc([ex-30, ey-50, ex+30, ey-32], 200, 340, fill=(52, 44, 48), width=4)
    # nariz y boca pequenas
    d.ellipse([cx-2, S*0.60, cx+2, S*0.608], fill=tuple(int(c*0.86) for c in SKIN))
    d.arc([cx-14, S*0.62, cx+14, S*0.638], 20, 160, fill=(150, 84, 84), width=3)
    # rubor suave
    for bx in (cx-62, cx+62):
        d.ellipse([bx-22, S*0.575, bx+22, S*0.595], fill=(255, 196, 190))
    return texbuf(im)

def tex_flat(color, shade=0.88, streaks=False, base=None):
    S = 128
    im = Image.new('RGB', (S, S), color)
    d = ImageDraw.Draw(im)
    if base is not None:
        d.rectangle([0, 0, S, S], fill=base)
    if streaks:
        for k in range(5):
            x0 = S * k / 5
            d.polygon([(x0, 0), (x0 + S/5, 0), (x0 + S/9, S)], fill=tuple(int(c*shade) for c in color))
    return texbuf(im)

# ---------------- ensamblaje -----------------------------------------------

def main():
    parts = []; node_defs = []
    def add(name, verts_idx, img, alpha=False):
        parts.append({'name': name, 'verts': verts_idx[0], 'idx': verts_idx[1],
                      'texbuf': img, 'alpha': alpha})
        return len(parts) - 1

    # cabeza: esfera con la cara en la subventana u=[0.55,0.95] (frente -Z),
    # resto de la textura piel plana
    face_img = Image.new('RGB', (512, 512), SKIN)
    ft = tex_face().getvalue()
    import io as _io
    face_full = Image.open(_io.BytesIO(ft))
    face_img.paste(face_full, (0, 0))
    # ESFERA COMPLETA (umin/umax recortan geometria, no textura); la cara
    # vive en la banda u=[0.55,0.95] de la textura
    head = add('cabeza', sphere(0, 1.478, 0, 0.100, 0.114, 0.100, 28, 18,
                                umin=0.0, umax=1.0), texbuf(face_img))

    # pelo: casquete + flequillo + mechones
    cap = sphere(0, 1.482, 0.012, 0.118, 0.128, 0.116, 20, 10, vmin=0.0, vmax=0.40)
    bangs = []
    for k in range(5):
        bx = -0.068 + 0.034 * k
        bangs.append(cone(bx, 0, -0.108 - 0.010 * (1 - abs(bx)/0.075),
                          0.012, 0.010, 1.560, 1.498 + 0.012 * math.sin(k * 2.1), 6))
    side = merge(
        cone(-0.105, 0, -0.02, 0.022, 0.018, 1.50, 1.24, 6),
        cone(0.105, 0, -0.02, 0.022, 0.018, 1.50, 1.24, 6))
    back = merge(
        cone(0.0, 0.07, 0.10, 0.030, 0.026, 1.50, 1.18, 8),
        cone(-0.05, 0.05, 0.10, 0.028, 0.024, 1.50, 1.26, 8),
        cone(0.05, 0.05, 0.10, 0.028, 0.024, 1.50, 1.26, 8))
    hair = add('pelo', merge(cap, *bangs, side, back), tex_flat(HAIR, streaks=True))

    # cuello
    neck = add('cuello', tube((0, 1.30, 0), (0, 1.40, 0), 0.034, 0.036, 10),
               tex_flat(SKIN))
    # torso: blusa con cuello de marinero pintado en textura
    torso = add('torso', tube((0, 1.05, 0), (0, 1.32, 0), 0.115, 0.145, 14),
                tex_flat(TOP))
    # falda: cono invertido
    skirt = add('falda', tube((0, 0.78, 0), (0, 1.02, 0), 0.185, 0.122, 16),
                tex_flat(SKIRT))
    # brazos (A-pose ~20 grados): hombro -> codo -> muneca, hacia abajo
    arm = add('brazo', merge(
        tube((-0.16, 1.30, 0), (-0.225, 1.07, 0), 0.040, 0.050, 10),
        tube((-0.225, 1.07, 0), (-0.265, 0.86, 0), 0.033, 0.040, 10),
    ), tex_flat(SKIN))
    # piernas con calcetines
    leg = add('pierna', merge(
        tube((0, 0.47, 0), (0, 0.86, 0), 0.042, 0.055, 10),
        tube((0, 0.10, 0), (0, 0.47, 0), 0.038, 0.045, 10),
    ), tex_flat(SKIN))
    # zapatos
    shoe = add('zapato', sphere(0, 0.045, -0.015, 0.045, 0.042, 0.085, 14, 10),
               tex_flat((30, 32, 38)))
    # manos: esferitas al final de los brazos
    hand = add('mano', sphere(0, 0, 0, 0.040, 0.046, 0.040, 12, 9), tex_flat(SKIN))

    node_defs = [
        {'mesh': head, 'name': 'cabeza'},
        {'mesh': hair, 'name': 'pelo'},
        {'mesh': neck, 'name': 'cuello'},
        {'mesh': torso, 'name': 'torso'},
        {'mesh': skirt, 'name': 'falda'},
        {'mesh': arm, 'name': 'brazo_izq', 't': [0, 0, 0]},
        {'mesh': arm, 'name': 'brazo_der', 't': [0.325, 0, 0]},
        {'mesh': leg, 'name': 'pierna_izq', 't': [-0.065, 0, 0]},
        {'mesh': leg, 'name': 'pierna_der', 't': [0.065, 0, 0]},
        {'mesh': shoe, 'name': 'zapato_izq', 't': [-0.065, 0, 0]},
        {'mesh': shoe, 'name': 'zapato_der', 't': [0.065, 0, 0]},
        {'mesh': hand, 'name': 'mano_izq', 't': [-0.275, 0.815, 0]},
        {'mesh': hand, 'name': 'mano_der', 't': [0.275, 0.815, 0]},
    ]
    build_glb(parts, node_defs, 'anime_char')

if __name__ == '__main__':
    main()
