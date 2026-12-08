"""Convert Stunt Rally (OGRE .mesh) and VDrift (.joe) cars to GLB for raylib.

Output convention: forward = -Z, up = +Y, right = +X (raylib/car.c convention).
"""
import struct, os, sys, io, json, math
from PIL import Image

OUT = os.environ.get('CARS_OUT', '/tmp/conv/out')
os.makedirs(OUT, exist_ok=True)

IMG_MIME = 'image/png'

def img_bytes(path, max_side=1024, alpha=False):
    im = Image.open(path).convert('RGBA' if alpha else 'RGB')
    w, h = im.size
    s = min(max_side / max(w, h), 1.0)
    if s < 1.0:
        im = im.resize((int(w*s), int(h*s)), Image.LANCZOS)
    buf = io.BytesIO()
    im.save(buf, 'PNG', optimize=True)
    return buf.getvalue(), IMG_MIME

def has_alpha(path):
    im = Image.open(path)
    return im.mode in ('RGBA', 'LA', 'PA') or (im.mode == 'P' and 'transparency' in im.info)

def smoked_texbuf():
    # cristal translucido (alpha 107 = 0.42, igual que fix_glass.py): con
    # alpha 255 queda opaco y no se ve el interior a traves de las ventanas
    im = Image.new('RGBA', (4, 4), (28, 32, 40, 107))
    buf = io.BytesIO()
    im.save(buf, 'PNG', optimize=True)
    buf.seek(0)
    return buf

def mirror_part(part):
    # copia espejada en X (rin/freno del lado izquierdo) con winding invertido
    mp = dict(part)
    mp['verts'] = [((-x, y, z), uv) for ((x, y, z), uv) in part['verts']]
    mp['idx'] = []
    for t in range(0, len(part['idx']), 3):
        a, b, c = part['idx'][t:t + 3]
        mp['idx'].extend((a, c, b))
    mp['name'] = part['name'] + '_mir'
    return mp


def dedup_coplanar(parts):
    """Quita triangulos coplanares-solapados entre piezas distintas (fuente de
    Z-fighting en el render). Solo piezas fijas al chasis (body/glass/interior);
    las ruedas comparten geometria entre nodos y se excluyen. Prioridad de
    conservacion: body > glass > interior: el triangulo de la pieza de menor
    prioridad se elimina (queda tapado por la otra o duplica su plano)."""
    prio = {'body': 0, 'glass': 1, 'interior': 2}
    CELL = 0.06
    buckets = {}
    for pi, p in enumerate(parts):
        pr = prio.get(p.get('role'))
        if pr is None:
            continue
        verts = p['verts']
        idx = p['idx']
        for t in range(0, len(idx) - 2, 3):
            a = verts[idx[t]][0]
            b = verts[idx[t + 1]][0]
            c = verts[idx[t + 2]][0]
            ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
            vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
            nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
            ln = (nx * nx + ny * ny + nz * nz) ** 0.5
            if ln < 1e-9:
                continue
            nrm = (nx / ln, ny / ln, nz / ln)
            ctr = ((a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3,
                   (a[2] + b[2] + c[2]) / 3)
            k = (round(ctr[0] / CELL), round(ctr[1] / CELL), round(ctr[2] / CELL),
                 round(nrm[0] / 0.5), round(nrm[1] / 0.5), round(nrm[2] / 0.5))
            buckets.setdefault(k, []).append((pr, pi, t, nrm, a, b, c))

    drop = set()
    for lst in buckets.values():
        L = len(lst)
        for x in range(L):
            pr1, p1, t1, n1, a1, b1, c1 = lst[x]
            for y in range(x + 1, L):
                pr2, p2, t2, n2, a2, b2, c2 = lst[y]
                if p1 == p2 or pr1 == pr2:
                    continue
                dot = n1[0] * n2[0] + n1[1] * n2[1] + n1[2] * n2[2]
                if abs(dot) < 0.995:
                    continue
                if dot < 0.0:
                    n2 = (-n2[0], -n2[1], -n2[2])
                d1 = n1[0] * a1[0] + n1[1] * a1[1] + n1[2] * a1[2]
                d2 = n2[0] * a2[0] + n2[1] * a2[1] + n2[2] * a2[2]
                if abs(d1 - d2) > 0.004:
                    continue
                # victima = pieza de MAYOR numero de prioridad (interior gana el
                # premio a ser borrada); sus verts deben quedar a <4 mm del
                # plano de la conservada
                if pr1 >= pr2:
                    vic = (p1, t1, n2, (a1, b1, c1), d2)
                else:
                    vic = (p2, t2, n1, (a2, b2, c2), d1)
                p_v, t_v, n_o, vs, d_o = vic
                dmax = 0.0
                for v in vs:
                    dv = abs(n_o[0] * v[0] + n_o[1] * v[1] + n_o[2] * v[2] - d_o)
                    if dv > dmax:
                        dmax = dv
                if dmax > 0.004:
                    continue
                an = (abs(n_o[0]), abs(n_o[1]), abs(n_o[2]))
                dr = max(range(3), key=lambda q: an[q])
                kp = [q for q in range(3) if q != dr]
                b1x = (min(a1[kp[0]], b1[kp[0]], c1[kp[0]]),
                       max(a1[kp[0]], b1[kp[0]], c1[kp[0]]))
                b1y = (min(a1[kp[1]], b1[kp[1]], c1[kp[1]]),
                       max(a1[kp[1]], b1[kp[1]], c1[kp[1]]))
                b2x = (min(a2[kp[0]], b2[kp[0]], c2[kp[0]]),
                       max(a2[kp[0]], b2[kp[0]], c2[kp[0]]))
                b2y = (min(a2[kp[1]], b2[kp[1]], c2[kp[1]]),
                       max(a2[kp[1]], b2[kp[1]], c2[kp[1]]))
                if (min(b1x[1], b2x[1]) - max(b1x[0], b2x[0]) > 0.002
                        and min(b1y[1], b2y[1]) - max(b1y[0], b2y[0]) > 0.002):
                    drop.add((p_v, t_v))

    bypart = {}
    for p_v, t_v in drop:
        bypart.setdefault(p_v, set()).add(t_v)
    nrem = 0
    for p_v, ts in bypart.items():
        p = parts[p_v]
        ni = []
        for t in range(0, len(p['idx']) - 2, 3):
            if t in ts:
                nrem += 1
                continue
            ni.extend(p['idx'][t:t + 3])
        p['idx'] = ni
    return nrem

# ---------------- OGRE .mesh parser ----------------
def parse_ogre(path):
    data = open(path, 'rb').read()
    n = len(data)
    nl = data.index(b'\n', 2)
    p = nl + 1
    cid, ln = struct.unpack_from('<HI', data, p)
    assert cid == 0x3000, (hex(cid), p)
    q = p + 6 + 1  # skip skeletallyAnimated bool
    subs = []
    while q + 6 <= n:
        cid, ln = struct.unpack_from('<HI', data, q)
        if cid in (0x9000, 0xa000):
            break
        if ln < 6 or q + ln > n:
            break
        if cid == 0x5000:
            vc = struct.unpack_from('<I', data, q + 6)[0]
            r = q + 10
            cid2, ln2 = struct.unpack_from('<HI', data, r)
            assert cid2 == 0x5100
            decl_end = r + ln2
            er = r + 6
            offs = {}
            while er < decl_end:
                ec, el = struct.unpack_from('<HI', data, er)
                src, etype, sem, off, eidx = struct.unpack_from('<HHHHH', data, er + 6)
                offs[sem] = off
                er += el
            vr = decl_end
            cid3, ln3 = struct.unpack_from('<HI', data, vr)
            assert cid3 == 0x5200
            bind, vsize = struct.unpack_from('<HH', data, vr + 6)
            cid4, ln4 = struct.unpack_from('<HI', data, vr + 10)
            assert cid4 == 0x5210
            vdata = data[vr + 16: vr + 10 + ln4]
            subs.append({'vc': vc, 'offs': offs, 'vsize': vsize, 'vdata': vdata})
            q += ln
        elif cid == 0x4000:
            r = q + 6
            e = data.index(b'\n', r)
            mat = data[r:e].decode('latin1')
            r = e + 1
            r += 1
            idxcount = struct.unpack_from('<I', data, r)[0]
            r += 5
            idx = struct.unpack_from(f'<{idxcount}H', data, r)
            subs[-1].update({'mat': mat, 'idx': idx, 'idxcount': idxcount})
            q += ln
        else:
            q += ln
    out = []
    for s in subs:
        if 'mat' not in s:
            continue
        offs, vsize, vdata = s['offs'], s['vsize'], s['vdata']
        pos = []
        for i in range(s['vc']):
            b = i * vsize
            pos.append(struct.unpack_from('<3f', vdata, b + offs[1]))
        out.append({'name': s['mat'], 'pos': pos, 'idx': list(s['idx'])})
    return out

# ---------------- JOE parser ----------------
def parse_joe(path):
    data = open(path, 'rb').read()
    magic, ver, nfaces, nframes = struct.unpack_from('<4i', data, 0)
    assert magic == 844121161
    p = 16
    faces = []
    for _ in range(nfaces):
        vi = struct.unpack_from('<3h', data, p)
        ni = struct.unpack_from('<3h', data, p + 6)
        ti = struct.unpack_from('<3h', data, p + 12)
        faces.append((vi, ni, ti))
        p += 18
    nverts, ntex, nnorm = struct.unpack_from('<3i', data, p)
    p += 12
    verts = [struct.unpack_from('<3f', data, p + 12 * i) for i in range(nverts)]
    p += 12 * nverts
    norms = [struct.unpack_from('<3f', data, p + 12 * i) for i in range(nnorm)]
    p += 12 * nnorm
    uvs = [struct.unpack_from('<2f', data, p + 8 * i) for i in range(ntex)]
    # combined index, deduped
    vbuf = []
    ibuf = []
    cache = {}
    for (vi, ni, ti) in faces:
        for k in range(3):
            key = (vi[k], ti[k])
            if key in cache:
                ibuf.append(cache[key])
            else:
                vbuf.append((verts[vi[k]], (uvs[ti[k]][0], uvs[ti[k]][1])))
                cache[key] = len(vbuf) - 1
                ibuf.append(len(vbuf) - 1)
    return [{'name': os.path.basename(path).replace('.joe', ''), 'verts': vbuf, 'idx': ibuf}]

# ---------------- GLB writer ----------------
class GLB:
    def __init__(self):
        self.bin = bytearray()
        self.views = []
        self.accessors = []
        self.images = []
        self.textures = []
        self.materials = []
        self.meshes = []
        self.nodes = []

    def add_view(self, data, target=None):
        while len(self.bin) % 4:
            self.bin.append(0)
        off = len(self.bin)
        self.bin += data
        v = {'buffer': 0, 'byteOffset': off, 'byteLength': len(data)}
        if target:
            v['target'] = target
        self.views.append(v)
        return len(self.views) - 1

    def add_accessor(self, view, ctype, count, mins=None, maxs=None):
        a = {'bufferView': view, 'componentType': ctype, 'count': count, 'type': 'SCALAR' if ctype else 'VEC3'}
        self.accessors.append(a)
        return len(self.accessors) - 1

def f32(arr):
    flat = []
    for t in arr:
        flat.extend(t)
    return struct.pack(f'<{len(flat)}f', *flat)

def u16(arr):
    return struct.pack(f'<{len(arr)}H', *arr)

def u32(arr):
    return struct.pack(f'<{len(arr)}I', *arr)

def build_glb(parts, node_defs, name):
    """parts: list of {name, verts:[((x,y,z),(u,v))...], idx:[...], texpath, alpha, paint}
       node_defs: list of {mesh:i, translation:(x,y,z)}"""
    g = GLB()
    mesh_index = {}
    meshes = []
    prim_of_part = {}
    for pi, part in enumerate(parts):
        pos = [v[0] for v in part['verts']]
        uv = [v[1] for v in part['verts']]
        idx = part['idx']
        pv = g.add_view(f32(pos), 34962)
        mn = [min(p[i] for p in pos) for i in range(3)]
        mx = [max(p[i] for p in pos) for i in range(3)]
        g.accessors.append({'bufferView': pv, 'componentType': 5126, 'count': len(pos),
                            'type': 'VEC3', 'min': mn, 'max': mx})
        ai_pos = len(g.accessors) - 1
        uvv = g.add_view(f32(uv), 34962)
        g.accessors.append({'bufferView': uvv, 'componentType': 5126, 'count': len(uv), 'type': 'VEC2'})
        ai_uv = len(g.accessors) - 1
        if max(idx) < 65536:
            iv = g.add_view(u16(idx), 34963)
            ct = 5123
        else:
            iv = g.add_view(u32(idx), 34963)
            ct = 5125
        g.accessors.append({'bufferView': iv, 'componentType': ct, 'count': len(idx), 'type': 'SCALAR'})
        ai_idx = len(g.accessors) - 1
        # per-vertex normals accumulated from face normals
        nrm = [[0.0, 0.0, 0.0] for _ in pos]
        for t in range(0, len(idx), 3):
            a, b, c = idx[t], idx[t+1], idx[t+2]
            ux = pos[b][0]-pos[a][0]; uy = pos[b][1]-pos[a][1]; uz = pos[b][2]-pos[a][2]
            vx = pos[c][0]-pos[a][0]; vy = pos[c][1]-pos[a][1]; vz = pos[c][2]-pos[a][2]
            nx = uy*vz - uz*vy; ny = uz*vx - ux*vz; nz = ux*vy - uy*vx
            for w in (a, b, c):
                nrm[w][0] += nx; nrm[w][1] += ny; nrm[w][2] += nz
        for nn in nrm:
            l = (nn[0]*nn[0] + nn[1]*nn[1] + nn[2]*nn[2]) ** 0.5
            if l > 1e-12:
                nn[0] /= l; nn[1] /= l; nn[2] /= l
            else:
                nn[0] = 0.0; nn[1] = 1.0; nn[2] = 0.0
        nv = g.add_view(f32(nrm), 34962)
        g.accessors.append({'bufferView': nv, 'componentType': 5126, 'count': len(nrm), 'type': 'VEC3'})
        ai_nrm = len(g.accessors) - 1
        # texture + material
        if 'texbuf' in part:
            data, mime = part['texbuf'].getvalue(), 'image/png'
        else:
            data, mime = img_bytes(part['texpath'], 1024, part['alpha'])
        ivw = g.add_view(data)
        g.images.append({'bufferView': ivw, 'mimeType': mime})
        g.textures.append({'source': len(g.images) - 1, 'sampler': 0})
        g.materials.append({
            'name': part['name'],
            'pbrMetallicRoughness': {'baseColorTexture': {'index': len(g.textures) - 1},
                                     'metallicFactor': 0.0, 'roughnessFactor': 0.65},
            'doubleSided': bool(part['alpha']) or bool(part.get('ds')),
            **({'alphaMode': 'BLEND'} if part['alpha'] else {})
        })
        prim_of_part[pi] = len(meshes)
        meshes.append({'primitives': [{'attributes': {'POSITION': ai_pos, 'NORMAL': ai_nrm, 'TEXCOORD_0': ai_uv},
                                       'indices': ai_idx, 'material': len(g.materials) - 1}]})
    # nodes: wheels reuse wheel mesh
    for nd in node_defs:
        node = {'mesh': nd['mesh'], 'name': nd.get('name', '')}
        if 't' in nd:
            node['translation'] = list(nd['t'])
        g.nodes.append(node)
    gltf = {
        'asset': {'version': '2.0', 'generator': '1th-finishline conv'},
        'scene': 0,
        'scenes': [{'nodes': list(range(len(g.nodes)))}],
        'nodes': g.nodes,
        'meshes': meshes,
        'materials': g.materials,
        'textures': g.textures,
        'images': g.images,
        'samplers': [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497}],
        'bufferViews': g.views,
        'accessors': g.accessors,
        'buffers': [{'byteLength': len(g.bin)}],
    }
    bj = json.dumps(gltf, separators=(',', ':')).encode()
    while len(bj) % 4:
        bj += b' '
    while len(g.bin) % 4:
        g.bin.append(0)
    total = 12 + 8 + len(bj) + 8 + len(g.bin)
    out = b'glTF' + struct.pack('<I', 2) + struct.pack('<I', total)
    out += struct.pack('<I', len(bj)) + b'JSON' + bj
    out += struct.pack('<I', len(g.bin)) + b'BIN\x00' + bytes(g.bin)
    path = os.path.join(OUT, name + '.glb')
    open(path, 'wb').write(out)
    tris = sum(len(p['idx']) // 3 for p in parts)
    print(f'{name}.glb: {len(parts)} parts, {tris} tris, {os.path.getsize(path)//1024} KB')
    return path

# ---------------- SR car conversion ----------------
def sim_to_game(v):
    # sim (x=right, y=fwd, z=up) -> mesh (X=fwd, Y=up, Z=right) -> game (x=right, y=up, z=-fwd)
    x, y, z = v
    return (z, y, -x)
def parse_ogre_full(path):
    """same as parse_ogre but keeps uv"""
    data = open(path, 'rb').read()
    n = len(data)
    nl = data.index(b'\n', 2)
    p = nl + 1
    cid, ln = struct.unpack_from('<HI', data, p)
    assert cid == 0x3000
    mesh_end = p + ln
    q = p + 6 + 1
    subs = []
    while q < mesh_end - 6:
        cid, ln = struct.unpack_from('<HI', data, q)
        if cid in (0x9000, 0xa000):
            break
        if ln < 6 or q + ln > n:
            break
        if cid == 0x5000:
            vc = struct.unpack_from('<I', data, q + 6)[0]
            r = q + 10
            cid2, ln2 = struct.unpack_from('<HI', data, r)
            assert cid2 == 0x5100
            decl_end = r + ln2
            er = r + 6
            offs = {}
            while er < decl_end:
                ec, el = struct.unpack_from('<HI', data, er)
                src, etype, sem, off, eidx = struct.unpack_from('<HHHHH', data, er + 6)
                offs[sem] = off
                er += el
            vr = decl_end
            cid3, ln3 = struct.unpack_from('<HI', data, vr)
            assert cid3 == 0x5200
            bind, vsize = struct.unpack_from('<HH', data, vr + 6)
            cid4, ln4 = struct.unpack_from('<HI', data, vr + 10)
            assert cid4 == 0x5210
            vdata = data[vr + 16: vr + 10 + ln4]
            subs.append({'vc': vc, 'offs': offs, 'vsize': vsize, 'vdata': vdata})
            q += ln
        elif cid == 0x4000:
            r = q + 6
            e = data.index(b'\n', r)
            mat = data[r:e].decode('latin1')
            r = e + 1
            r += 1
            idxcount = struct.unpack_from('<I', data, r)[0]
            r += 5
            idx = struct.unpack_from(f'<{idxcount}H', data, r)
            if 'mat' in subs[-1]:
                # Mallas con varios submeshes sobre UNA geometria compartida
                # (Ogre v1.41: SX_interior.mesh trae SX_exterior + SX_interior;
                # S8_interior.mesh trae S8_interior + S8_rear_lights): el ultimo
                # submesh NO debe sobrescribir al primero, se clona la geometria.
                g = subs[-1]
                subs.append({'vc': g['vc'], 'offs': g['offs'],
                             'vsize': g['vsize'], 'vdata': g['vdata']})
            subs[-1].update({'mat': mat, 'idx': idx, 'idxcount': idxcount})
            q += ln
        else:
            q += ln
    out = []
    for s in subs:
        if 'mat' not in s:
            continue
        offs, vsize, vdata = s['offs'], s['vsize'], s['vdata']
        pos = []
        uvs = []
        for i in range(s['vc']):
            b = i * vsize
            pos.append(struct.unpack_from('<3f', vdata, b + offs[1]))
            if 7 in offs:
                u, v = struct.unpack_from('<2f', vdata, b + offs[7])
                # SIN flip V: verificado empiricamente en ES por normales de cara
                # (las caras exteriores muestrean pintura 58%/detalles 14% sin flip;
                # con flip 1-v caen 48% en detalles oscuros = atlas cruzado).
                uvs.append((u, v))
            else:
                uvs.append((0.0, 0.0))
        out.append({'name': s['mat'], 'pos': pos, 'uv': uvs, 'idx': list(s['idx']),
                    'idxcount': s['idxcount']})
    return out

def _ogre_geometry(data, g, glen=None):
    """Parsea un chunk M_GEOMETRY (formato 2.1): vc + decl 0x5100 + binding
    0x5200 {bind u16, vsize u16, 0x5210 datos}. Los lens declarados del
    exporter 2.1 mienten (+6): se navega validando cabeceras, sin stride.
    Retorna (vc, offs, vsize, vdata, end) con end tras los datos."""
    n = len(data)
    g0 = g + 6
    vc = struct.unpack_from('<I', data, g0)[0]
    if not 0 < vc < 300000:
        raise ValueError('vc invalido')
    r = g0 + 4
    if struct.unpack_from('<H', data, r)[0] != 0x5100:
        raise ValueError('decl no encontrada')
    er = r + 6
    offs = {}
    while er + 6 <= n and struct.unpack_from('<H', data, er)[0] == 0x5110:
        src, etype, sem, off, eidx = struct.unpack_from('<HHHHH', data, er + 6)
        offs[sem] = off
        er += 16
    b = er
    while b < er + 32 and b + 6 <= n and struct.unpack_from('<H', data, b)[0] != 0x5200:
        b += 1
    if b + 8 > n or struct.unpack_from('<H', data, b)[0] != 0x5200:
        raise ValueError('binding no encontrado')
    vsize = struct.unpack_from('<H', data, b + 8)[0]
    if not 0 < vsize < 512:
        raise ValueError('vsize invalido')
    c = b + 6
    while c < b + 24 and struct.unpack_from('<H', data, c)[0] != 0x5210:
        c += 2
    if c >= b + 24 or struct.unpack_from('<H', data, c)[0] != 0x5210:
        raise ValueError('buffer no encontrado')
    need = vc * vsize
    vdata = data[c + 6: c + 6 + need]
    if len(vdata) < need:
        raise ValueError('buffer corto')
    return vc, offs, vsize, vdata, c + 6 + need


def parse_ogre_v141(path):
    """OGRE .mesh v1.41 de SR 2.0/2.1 (heredados de VDrift), variante con
    submallas primero y geometria embebida por submesh (useShared=0) o
    compartida (0x5000 hermano). El exporter 2.1 escribe lens de chunk
    infladas (+6) y un byte extra tras indexCount, asi que el scan es byte
    a byte con validacion estricta de cada estructura. El material suele
    venir como '_missing_material_': el rol real lo da el nombre del
    fichero (role_of_file)."""
    data = open(path, 'rb').read()
    n = len(data)
    nl = data.index(b'\n', 2)
    p = nl + 1
    cid, ln = struct.unpack_from('<HI', data, p)
    assert cid == 0x3000
    mesh_end = p + 6 + ln
    shared = None
    subs = []

    def try_submesh(q):
        b = q + 6
        e = data.find(b'\n', b, b + 64)
        if e < 0:
            return None
        mat = data[b:e].decode('latin1', 'replace')
        if not mat or any(c < 32 or c > 126 for c in mat.encode('latin1', 'replace')):
            return None
        r = e + 1
        if r + 6 > n:
            return None
        use_shared = data[r]
        ic = struct.unpack_from('<I', data, r + 1)[0]
        if ic <= 0 or ic > 400000:
            return None
        idx_start = r + 6
        if idx_start + ic * 2 > n:
            return None
        idx = list(struct.unpack_from(f'<{ic}H', data, idx_start))
        if idx and max(idx) >= 300000:
            return None
        gpos = idx_start + ic * 2
        gend = gpos
        geom = None
        for cand in range(gpos - 4, min(gpos + 9, n - 10)):
            if struct.unpack_from('<H', data, cand)[0] == 0x5000:
                try:
                    geom = _ogre_geometry(data, cand)
                    gend = geom[4]
                except (ValueError, struct.error):
                    geom = None
                if geom:
                    break
        return {'mat': mat, 'use_shared': use_shared, 'idx': idx,
                'geom': geom, 'end': gend}

    q = p + 7
    while q < mesh_end - 6:
        cid = struct.unpack_from('<H', data, q)[0]
        if cid == 0x5000 and shared is None:
            try:
                shared = _ogre_geometry(data, q)
                q = shared[4]
                continue
            except (ValueError, struct.error):
                pass
        elif cid == 0x4000:
            s = try_submesh(q)
            if s:
                subs.append(s)
                q = s['end']
                continue
        q += 1
    out = []
    for s in subs:
        geom = s['geom'] if s['geom'] else shared
        if not geom:
            continue
        vc, offs, vsize, vdata = geom[0], geom[1], geom[2], geom[3]
        if not vsize or not vdata or not s['idx']:
            continue
        if max(s['idx']) >= vc:
            continue
        pos = []
        uvs = []
        for i in range(vc):
            b = i * vsize
            pos.append(struct.unpack_from('<3f', vdata, b + offs[1]))
            if 7 in offs:
                u, v = struct.unpack_from('<2f', vdata, b + offs[7])
                uvs.append((u, v))
            else:
                uvs.append((0.0, 0.0))
        out.append({'name': s['mat'], 'pos': pos, 'uv': uvs,
                    'idx': s['idx'], 'idxcount': len(s['idx'])})
    return out


def parse_ogre_any(path):
    """Dispatch: primero el layout de SR 2.7/3.x (geometria por submalla);
    si no aplica, el v1.41 compartido de SR 2.0/2.1."""
    try:
        out = parse_ogre_full(path)
        if out:
            return out
    except (AssertionError, struct.error, IndexError, ValueError):
        pass
    return parse_ogre_v141(path)


def parse_car_positions(path, sect_re):
    """Parse [section] position = x,y,z entries. sect_re: function(section_name)->key or None."""
    out = {}
    cur = None
    for line in open(path, errors='ignore'):
        ls = line.strip()
        if ls.startswith('[') and ls.endswith(']'):
            cur = sect_re(ls[1:-1].strip())
        elif '=' in ls and cur:
            k, v = [t.strip() for t in ls.split('=', 1)]
            if k == 'position':
                try:
                    out[cur] = [float(t) for t in v.split(',')[:3]]
                except ValueError:
                    pass
                cur = None
    return out

def conv_sr_cardir(cardir, code, name):
    texdir = os.path.join(cardir, 'textures')
    def tex_for(role, matname):
        # SR 2.1 (UPG/VDrift): el material es 'UPG13000_window' etc. y la
        # textura real es '{code}_window.png', '{code}_Details.png'...
        suf = matname.rsplit('_', 1)[-1] if matname else ''
        sufs = []
        for s in (suf, suf.rstrip('A')):
            if s and s.lower() not in [x.lower() for x in sufs]:
                sufs.append(s)
        extra = []
        for s in sufs:
            for v in (s, s.capitalize(), s.upper()):
                for ext in ('.png', '.jpg'):
                    extra.append(f'{code}_{v}{ext}')
        cands = {
            'body': [f'{code}_body00_red.png', f'{code}_body00.png', 'body00_add.png', 'body00.png'],
            'glass': [f'{code}_glass.png', 'glass.png'],
            'interior': [f'{code}_interior.png', 'interior.png'],
            'wheel': [f'{code}_wheel.png', 'wheel.png', f'{code}_Tire.png', 'Tire.png'],
            'brake': [f'{code}_Brake.png', f'{code}_brake.png', f'{code}_brake.jpg', f'{code}_wheel.png', 'wheel.png', f'{code}_Tire.png', 'Tire.png'],
            'lights': [f'{code}_lights.png', f'{code}_light.png'],
            'driver': [f'{code}_driver.png', 'driver.png'],
        }
        for c in extra + cands.get(role, []) + [f'{matname}.png', f'{matname}.jpg']:
            p = os.path.join(texdir, c)
            if os.path.exists(p):
                return p
        return None

    def role_of(matname):
        m = matname.lower()
        if 'glass' in m: return 'glass'
        if 'interior' in m: return 'interior'
        if 'wheel' in m or 'brake' in m: return 'wheel'
        if 'body' in m or 'realtime' in m or 'carpaint' in m or 'missing' in m: return 'body'
        return 'other'

    # El rol se decide por el NOMBRE DEL FICHERO .mesh primero: en varios
    # coches el material interno no coincide (V1_body.mesh lleva material
    # 'V1_interior', S8_interior.mesh lleva 'S8_rear_lights').
    def role_of_file(fn):
        m = fn.lower()
        if 'glass' in m: return 'glass'
        if 'interior' in m: return 'interior'
        if 'wheel' in m: return 'wheel'
        if 'brake' in m: return 'brake'
        if 'driver' in m: return 'driver'
        if 'body' in m: return 'body'
        return None

    # El flip ya no es tabla manual: los mapas base se derivaron del codigo
    # fuente de SR (CarModel_Create/Axes) y se verificaron contra los previews
    # oficiales del juego (build/refs/sr_*.jpg).

    # wheel/brake positions + tire radius from carsim .car (sim coords: x=right, y=fwd, z=up)
    carfile = None
    for root, dirs, files in os.walk(os.path.join(SR_DATA_REF, 'carsim')):
        for f in files:
            if f == code + '.car':
                carfile = os.path.join(root, f)
    wheelpos = {}
    rot_fix = False
    if carfile:
        wheelpos = parse_car_positions(
            carfile, lambda s: s.replace('wheel-', '') if s.startswith('wheel-') and 'tire' not in s and 'brake' not in s and 'coilover' not in s else None)
        for line in open(carfile, errors='ignore'):
            ls = line.strip()
            if ls == 'rot_fix = on' or ls == 'rot_fix=true':
                rot_fix = True
    # file->game. Cadena completa desde el codigo fuente de SR:
    #  fisica v1 (tras ConvertV2to1): fwd=+x, left=+y, up=+z
    #  Axes::toOgre: (x,z,-y)  => frame coche-local C: fwd=+x_C, up=+y_C, right=+z_C
    #  el cuerpo pasa ademas por qFixCar=RotY180 (Axes.cpp) porque el nodo raiz
    #  lleva la orientacion fisica compuesta con qFixCar (CarModel_Update:223).
    #  game = (right_C, up_C, -fwd_C) para el NODO; ver marco de malla mas abajo.
    # non-rot_fix (ES/SX/S8/FN): el marco de la MALLA es x+=atras y+=ABAJO z+=derecha
    #   (comentario del propio SR en CarModel_Create.cpp:496 "x+ back y+ down z+ right").
    #   Evidencia ES: anclaje exhaust=(2.13,0.31,0.40) en ES.car -> escape en x_m=+2.13
    #   (la carroceria termina en x_m=+2.138, el morro en -2.353) => atras=+x_m, frente=-x_m;
    #   escape a 0.31 por DEBAJO del origen => y+=down. Con y-down, bbox del cuerpo
    #   y_m [-0.902,+0.474] da en juego y [-0.47,+0.90]: umbral a -0.47 (28cm de altura
    #   libre, suelo del juego en -0.75) y techo a +0.90 (Evo alto 1.65m). Con y-up el
    #   umbral quedaria 15cm BAJO el suelo y el techo a 0.53m del suelo (absurdo).
    #   => game = (z_m, -y_m, x_m)  (rotacion propia, det=+1).
    #   El mapa anterior (-z, y, x) trataba y_m como up => cuerpo BOCA ABAJO
    #   (techo hacia las llantas), que es exactamente lo que reporto el usuario.
    #   Nota: el frente/atrás es identico en ambos mapas (x_m -> game Z); lo roto
    #   era el eje vertical (y el lateral hermana por la rotacion propia).
    # rot_fix (XZ/V3/SZ/V1/LK4): ndCar rota RotY90*RotX180 (CarModel_Create.cpp:488)
    #   pero la evidencia empirica de los 5 meshes (el cristal de LK4/SZ/XZ/V3
    #   queda en la BANDA SUPERIOR del cuerpo solo si y mesh es UP; bajo y-down
    #   el cristal tocaria el suelo) da game = (-x, y, -z).
    #   Cross-check: previews XZ/SZ del juego (no invertidos, mismo lado) y
    #   pasos de rueda en espacio juego (bodymin bajo wheelTop en 5/5).
    # Ruedas y frenos: hijos de ndRoot en espacio MUNDO con qFixWh=RotY90
    #   (CarModel_Create:510, CarModel_Update:358) => game = (-x, y, -z) para
    #   ambas familias (eje de rueda x -> X lateral, verificado en los 9 GLB;
    #   posiciones de nodo = posiciones carsim al centimetro).
    # 3S exporta la malla girada 180 en yaw respecto a los demas no-rot_fix
    # (verificado contra el preview oficial: morro opuesto al resto)
    BODY_YAW180 = {'3S'}
    def body_map(v):
        x, y, z = v
        if code in BODY_YAW180:
            return (-z, -y, -x)
        return (-x, y, -z) if rot_fix else (z, -y, x)
    def wheel_map(v):
        x, y, z = v
        return (-x, y, -z)
    # Color de pintura por coche (carColour del shader de SR), muestreado de la
    # carroceria en el preview oficial (build/refs/sr_*.jpg). Blanco si no esta.
    # carColour por coche muestreado de data/cars/_previews/<CODE>.jpg (el
    # color de pintura en SR lo elige el jugador; el preview fija el por
    # defecto). Fallback blanco. Excluida la banda de fondo (hierba oliva).
    CAR_PAINT = {'ES': (0.914, 0.541, 0.043),
                 'SX': (0.000, 0.314, 0.941),
                 'S8': (0.314, 0.690, 0.627),
                 'FN': (0.250, 0.600, 0.200),
                 'XZ': (0.627, 0.627, 0.627),
                 'SZ': (0.439, 0.565, 0.627),
                 'LK4': (0.188, 0.188, 0.188),
                 'HI': (0.050, 0.450, 0.780),
                 'Y7': (0.960, 0.720, 0.060),
                 '360': (0.800, 0.500, 0.100),
                 '3S': (0.300, 0.540, 0.720),
                 'CT': (0.420, 0.100, 0.120),
                 'FM': (0.360, 0.540, 0.780),
                 'N1': (0.180, 0.240, 0.420),
                 'S1': (0.060, 0.120, 0.360),
                 'TC6': (0.060, 0.060, 0.070)}

    _brighten_cache = {}

    def brighten_texbuf(path, gain):
        import numpy as np
        im = Image.open(path).convert('RGB')
        a = np.asarray(im).astype(np.float32)
        if gain is None:
            # objetivo de brillo medio ~60/255: el gain fijo 3.0 blanqueaba
            # los interiores ya claros (LK4) y dejaba oscuros los muy oscuros
            mean = max(a.mean(), 1.0)
            gain = min(4.0, 60.0 / mean)
        a = a * gain
        im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGB')
        w, h = im.size
        s = min(1024 / max(w, h), 1.0)
        if s < 1.0:
            im = im.resize((int(w * s), int(h * s)), Image.LANCZOS)
        buf = io.BytesIO()
        im.save(buf, 'PNG', optimize=True)
        _brighten_cache[path] = buf
        return buf

    def tint_texbuf(path, rgb):
        import numpy as np
        im = Image.open(path).convert('RGB')
        a = np.asarray(im).astype(np.float32)
        a = a * np.array(rgb, dtype=np.float32)
        im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGB')
        buf = io.BytesIO()
        im.save(buf, 'PNG', optimize=True)
        buf.seek(0)
        return buf

    def flat_texbuf(rgb):
        buf = io.BytesIO()
        Image.new('RGBA', (4, 4), tuple(rgb) + (255,)).save(buf, 'PNG', optimize=True)
        buf.seek(0)
        return buf

    # UV fuera de [0,1]: FN guarda el cuerpo con UV en [-1,1] y la mascara
    # body00_red tiene los shells de la carroceria centrados: el muestreo raw
    # pinta el 14% de los vertices (coche negro) y con shift +0.5,+0.5 el 52%
    # (carroceria verde, negro solo bajos/interior). Empirico contra el preview
    # oficial de SR (_previews/FN.jpg, carroceria verde claro completa).
    UV_SHIFT = {'FN': (0.5, 0.5)}

    _albedo_cache = {}

    def body_albedo_texbuf(red_path):
        if red_path in _albedo_cache:
            return _albedo_cache[red_path]
        # Compone el albedo del cuerpo igual que el shader de SR
        # (materials/main.shader:396-398):
        #   albedo = lerp(diffuseMap.rgb, carPaintMap.r * carColour, 1 - diffuseMap.a)
        # diffuseMap = {code}_body00_add.png (detalles: faros, pilotos, molduras,
        # sombras; su ALFA decide donde se ve la pintura) y carPaintMap =
        # {code}_body00_red.png (mascara de pintura, canal R). Incrustar solo la
        # mascara (lo que se hacia antes) da un rojo oscuro plano sin faros.
        add_p = None
        for c in (f'{code}_body00_add.png', 'body00_add.png'):
            p = os.path.join(texdir, c)
            if os.path.exists(p):
                add_p = p
                break
        if add_p is None:
            return None
        import numpy as np
        add_im = Image.open(add_p).convert('RGBA')
        red_im = Image.open(red_path).convert('RGB')
        if red_im.size != add_im.size:
            red_im = red_im.resize(add_im.size, Image.NEAREST)
        add = np.asarray(add_im).astype(np.float32) / 255.0
        red = np.asarray(red_im).astype(np.float32) / 255.0
        paint = np.array(CAR_PAINT.get(code, (1.0, 1.0, 1.0)), dtype=np.float32)
        a = add[..., 3:4]
        albedo = add[..., :3] * a + paint * red[..., :1] * (1.0 - a)
        im = Image.fromarray((np.clip(albedo, 0.0, 1.0) * 255.0).astype(np.uint8), 'RGB')
        w, h = im.size
        s = min(1024 / max(w, h), 1.0)
        if s < 1.0:
            im = im.resize((int(w * s), int(h * s)), Image.LANCZOS)
        buf = io.BytesIO()
        im.save(buf, 'PNG', optimize=True)
        _albedo_cache[red_path] = buf
        return buf
    tire_r = 0.31
    if carfile:
        for line in open(carfile, errors='ignore'):
            ls = line.strip()
            if ls.startswith('radius'):
                try:
                    v = float(ls.split('=')[1])
                    if 0.2 < v < 0.6: tire_r = v; break
                except (ValueError, IndexError): pass

    parts = []
    wheel_parts = []   # (part_index, 'front'/'rear'/None)
    brake_parts = []
    ymin = 1e9
    for fn in sorted(os.listdir(cardir)):
        if not fn.endswith('.mesh'):
            continue
        path = os.path.join(cardir, fn)
        frole = role_of_file(fn)
        for s in parse_ogre_any(path):
            role = frole if frole else role_of(s['name'])
            if 'light' in s['name'].lower():
                # S8_rear_lights: submesh propio de pilotos. El rol por fichero
                # daria 'interior' (S8_interior.mesh) y su textura oscura; en
                # SR el material car.mat lleva diffuse 1.0 0.2 0.2 (rojo) sobre
                # S8_rear_lights.png (gris). Rol 'lights' + texbuf tintado.
                role = 'lights'
            if role == 'driver':
                tex = None
                for c in (f'{code}_driver.png', 'driver.png'):
                    p = os.path.join(cardir, c)
                    if os.path.exists(p): tex = p; break
                if tex is None:
                    continue
                alpha = has_alpha(tex)
                is_wheelish = False
            else:
                tex = tex_for(role, s['name'])
                if tex is None:
                    print(f'  ! no tex for {code}/{s["name"]} role={role}')
                    continue
                alpha = False
                is_wheelish = role in ('wheel', 'brake')
                glass = role == 'glass'
            fmap = wheel_map if is_wheelish else body_map
            ush = UV_SHIFT.get(code, (0.0, 0.0)) if not is_wheelish else (0.0, 0.0)
            body_buf = None
            if role == 'body' and tex:
                body_buf = body_albedo_texbuf(tex)
            verts = [(fmap(p), (u + ush[0], v + ush[1]))
                     for p, (u, v) in zip(s['pos'], s['uv'])]
            if role == 'body' and body_buf is not None:
                import numpy as _np
                _im = Image.open(body_buf).convert('RGB')
                _arr = _np.asarray(_im)
                _cols, _counts = _np.unique(_arr.reshape(-1, 3), axis=0,
                                            return_counts=True)
                _target = tuple(int(c) for c in _cols[_counts.argmax()])
                verts = remap_collapsed_uv(verts, body_buf, _target)
            ymin = min(ymin, min(p[0][1] for p in verts))
            pi = len(parts)
            nm = (fn + ' ' + s['name']).lower()
            if 'wheel' in nm:
                ax = 'front' if 'front' in nm else ('rear' if 'rear' in nm else None)
                sd = 'left' if 'left' in nm else ('right' if 'right' in nm else None)
                wheel_parts.append((pi, ax, sd))
            elif 'brake' in nm and frole == 'brake':
                brake_parts.append(pi)
            part = {'name': s['name'], 'verts': verts, 'idx': s['idx'],
                    'texpath': tex, 'alpha': alpha, 'role': role}
            if glass:
                part['ds'] = True
                part['texbuf'] = smoked_texbuf()
            if role == 'body' and body_buf is not None:
                part['texbuf'] = body_buf
            if role == 'interior' and tex:
                # interior visible: doble cara (desde fuera se ven caras traseras
                # por los cristales) y aclarado al hornear (la textura de SR es
                # muy oscura, brillo medio 22/255, y sin env-map de SR se ve vacio)
                part['ds'] = True
                part['texbuf'] = brighten_texbuf(tex, None)
            if role == 'lights':
                # doble cara y tinte rojo del material SR (car.mat diffuse
                # 1.0 0.2 0.2); sin textura, rojo plano
                part['ds'] = True
                if tex:
                    part['texbuf'] = tint_texbuf(tex, (1.0, 0.2, 0.2))
                else:
                    part['texbuf'] = flat_texbuf((224, 40, 36))
            parts.append(part)

    # Carroceria mal etiquetada en el fuente de SR (caso HR): HR_body.mesh
    # es un resto de 112 tris con material 'HR_interior' y la carroceria real
    # (14579 tris) vive en HR_interior.mesh. Si el total body es minimo y hay
    # una pieza de interior grande, intercambiar roles y texturas.
    def tris_of(p):
        return len(p['idx']) // 3
    body_tris = sum(tris_of(p) for p in parts if p.get('role') == 'body')
    if 0 < body_tris < 500:
        cands = [i for i, p in enumerate(parts)
                 if p.get('role') == 'interior' and tris_of(p) > 5000]
        if cands:
            big = max(cands, key=lambda i: tris_of(parts[i]))
            redp = tex_for('body', parts[big]['name'])
            bb = body_albedo_texbuf(redp) if redp else None
            if bb is not None:
                import numpy as _np
                _arr = _np.asarray(Image.open(bb).convert('RGB'))
                _cols, _counts = _np.unique(_arr.reshape(-1, 3), axis=0,
                                            return_counts=True)
                _target = tuple(int(c) for c in _cols[_counts.argmax()])
                p = parts[big]
                p['role'] = 'body'
                p['ds'] = False
                p['name'] = code + '_carpaint'
                p['texpath'] = redp
                p['texbuf'] = bb
                p['verts'] = remap_collapsed_uv(p['verts'], bb, _target)
                for p in parts:
                    if p.get('role') == 'body' and p is not parts[big]:
                        p['role'] = 'interior'
                        p['ds'] = True
                        it = tex_for('interior', p['name'])
                        if it:
                            p['texpath'] = it
                            p['texbuf'] = brighten_texbuf(it, None)
                print(f'  body mal etiquetado en {code}: promovido {tris_of(parts[big])} tris')

    nrem = dedup_coplanar(parts)
    keep = [i for i, p in enumerate(parts) if p['idx']]
    if len(keep) != len(parts):
        remap = {old: new for new, old in enumerate(keep)}
        parts = [parts[i] for i in keep]
        wheel_parts = [(remap[pi], ax, sd) for pi, ax, sd in wheel_parts if pi in remap]
        brake_parts = [remap[pi] for pi in brake_parts if pi in remap]
    if nrem:
        print(f'  zfight: {nrem} tris coplanares eliminados entre piezas')

    # --- faros/pilotos horneados -------------------------------------------
    # En SR las luces son ARTE de la textura body00_add (shader main.shader:
    # albedo = lerp(diffuse, red.r*carColour, 1-diffuse.a)). Los coches cuya
    # body00_add esta VACIA (alpha max 0, verificado PNG para SX y S8) no
    # tienen nada: el shader los deja igual a la pintura y en el GLB se ve el
    # hueco. Se hornean quads finos (malla propia, material *_lights => region
    # LIGHTS en model.c, se dibujan sin tinte y con su color) pegados al skin
    # del body: 2 quads curvados (grid 3x3 por lado) muestreando la superficie.
    # Banda frontal del BRZ: cluster geometrico (morro -2.14, y hasta 0.20).
    # Banda trasera del BRZ: arte rojo real medido en SX_exterior.png via UV
    #   (lentes x +-0.76..0.84, y 0.04..0.26, z 1.67..1.78, enterradas bajo el
    #   skin que llega a z 1.87: los quads van por FUERA, z = max local +0.012).
    # Impreza 2008 (S8): solo faros; los pilotos ya son S8_rear_lights.
    LIGHT_BAKE = {
        'SX': {'front': ((0.46, 0.84), (0.02, 0.20)),
               'rear':  ((0.70, 0.90), (0.02, 0.26))},
        'S8':  {'front': ((0.45, 0.87), (-0.25, 0.03))},
    }
    def add_light_quads(parts, code):
        spec = LIGHT_BAKE.get(code)
        if not spec:
            return
        import numpy as np
        addp = os.path.join(texdir, code + '_body00_add.png')
        if os.path.exists(addp):
            im = Image.open(addp)
            if im.mode in ('RGBA', 'LA') or (im.mode == 'P' and 'transparency' in im.info):
                if im.convert('RGBA').getchannel('A').getextrema()[1] > 0:
                    print(f'  luces: {code}_body00_add tiene arte, sin quads')
                    return
        # superficie: body + trim exterior (el parachoques de SX_exterior
        # llega mas lejos que el skin del body y taparia el quad en angulo)
        skin = [p for p in parts if p.get('role') == 'body'
                or 'exterior' in p['name'].lower()]
        B = np.array([v[0] for p in skin for v in p['verts']], dtype=np.float64)
        if len(B) == 0:
            return
        zmin, zmax = B[:, 2].min(), B[:, 2].max()
        zmid = 0.5 * (zmin + zmax)
        for kind, (xband, yband) in spec.items():
            front = kind == 'front'
            verts, idx = [], []
            for sx in (1.0, -1.0):
                xs = [sx * (xband[0] + (xband[1] - xband[0]) * t) for t in (0, 0.5, 1)]
                ys = [yband[0] + (yband[1] - yband[0]) * t for t in (0, 0.5, 1)]
                base = len(verts)
                for yi, yy in enumerate(ys):
                    for xi, xx in enumerate(xs):
                        d2 = (B[:, 0] - xx) ** 2 + (B[:, 1] - yy) ** 2
                        nb = B[(d2 < 0.09 ** 2)
                               & ((B[:, 2] < zmid) if front else (B[:, 2] > zmid))]
                        if len(nb):
                            zz = (nb[:, 2].min() if front else nb[:, 2].max())
                        else:
                            zz = zmin if front else zmax
                        zz += -0.02 if front else 0.02
                        verts.append(((xx, yy, zz), (xi / 2.0, 1.0 - yi / 2.0)))
                for yi in range(2):
                    for xi in range(2):
                        a = base + yi * 3 + xi
                        # ambos windings: raylib cullea backfaces (ignora
                        # doubleSided del glTF) y el lado espejado invierte
                        idx += [a, a + 3, a + 1, a + 1, a + 3, a + 4,
                                a + 1, a + 3, a, a + 4, a + 3, a + 1]
            color = (218, 224, 235) if front else (186, 22, 20)
            parts.append({'name': f'{code}_{kind}_lights', 'verts': verts,
                          'idx': idx, 'texpath': None, 'alpha': False,
                          'role': 'lights', 'texbuf': flat_texbuf(color),
                          'ds': True})
            print(f'  luces horneadas: {code}_{kind}_lights '
                  f'({len(idx) // 3} tris)')
    add_light_quads(parts, code)

    # no wheel mesh in this car? borrow ES's
    if not wheel_parts:
        s = parse_ogre_any(os.path.join(SR_DATA_REF, 'cars/ES/ES_wheel.mesh'))[0]
        tex = tex_for('wheel', 'wheel') or os.path.join(SR_DATA_REF, 'cars/ES/textures/ES_wheel.png')
        verts = [(wheel_map(p), uv) for p, uv in zip(s['pos'], s['uv'])]
        pi = len(parts)
        wheel_parts.append((pi, None, None))
        parts.append({'name': 'ES_wheel', 'verts': verts, 'idx': s['idx'],
                      'texpath': tex, 'alpha': False, 'role': 'wheel'})
        print(f'  borrowed ES wheel for {code}')

    wr = tire_r
    wp = wheelpos if wheelpos else {'FR': (0.75, 1.3, -0.4), 'FL': (-0.75, 1.3, -0.4),
                                    'RR': (0.75, -1.3, -0.4), 'RL': (-0.75, -1.3, -0.4)}
    node_defs = []
    added = set()
    for pi, p in enumerate(parts):
        if any(pi == wpi for wpi, _, _ in wheel_parts) or pi in brake_parts:
            continue
        node_defs.append({'mesh': pi, 'name': p['name']})
    mir_cache = {}
    def mir_of(pi, key, force):
        if not force:
            return pi
        if pi not in mir_cache:
            parts.append(mirror_part(parts[pi]))
            mir_cache[pi] = len(parts) - 1
        return mir_cache[pi]
    side_of = {pi: sd for pi, ax, sd in wheel_parts}
    has_sided = any(sd for sd in side_of.values())
    for key in ['FR', 'FL', 'RR', 'RL']:
        if key not in wp:
            continue
        sx, sy, sz = wp[key]
        gx, wy, gz = sx, sz, -sy
        axle = 'front' if key in ('FR', 'FL') else 'rear'
        left = key in ('FL', 'RL')
        if has_sided:
            want = 'left' if left else 'right'
            srcs = ([pi for pi, ax, sd in wheel_parts if ax == axle and sd == want]
                    or [pi for pi, ax, sd in wheel_parts if sd == want]
                    or [pi for pi, ax, sd in wheel_parts if ax == axle and sd is None]
                    or [pi for pi, ax, sd in wheel_parts])
        else:
            srcs = ([pi for pi, ax, sd in wheel_parts if ax == axle]
                    or [pi for pi, ax, sd in wheel_parts])
        for pi in srcs:
            nk = (pi, 'wheel_' + key)
            if nk not in added:
                added.add(nk)
                force = left and side_of.get(pi) != 'left'
                node_defs.append({'mesh': mir_of(pi, key, force), 'name': f'wheel_{key}', 't': (gx, wy, gz)})
        for pi in brake_parts:
            nk = (pi, 'brake_' + key)
            if nk not in added:
                added.add(nk)
                node_defs.append({'mesh': mir_of(pi, key, left), 'name': f'brake_{key}', 't': (gx, wy, gz)})
    print(f'  rot_fix={rot_fix} wheels: {[n["name"] for n in node_defs if n["name"].startswith("wheel_")]} wr={wr} wy={wy if "wy" in dir() else "?"}')
    return build_glb(parts, node_defs, name)

SR_DATA_REF = os.environ.get('SR_DATA_REF', '/tmp/sr/data')
VD_TL2_REF = os.environ.get('VD_TL2_REF', '/tmp/vd-data/cars/TL2')

VD_PAINT = {
    'TL2': (205, 45, 45),
    'XS': (55, 55, 150),
    'M3': (60, 75, 140),
    'NS': (170, 170, 178),
    'M7': (40, 70, 150),
}

def bake_body_albedo(path, paint, overlays=()):
    """Bake del albedo del cuerpo: pintura * (1-alpha) + albedo * alpha, y
    encima las capas emisivas (brake.png = piloto trasero encendido,
    reverse.png = lampara blanca) en sus zonas brillantes. Mismas UV que body00
    (en VDrift son draw=emissive sobre body.joe)."""
    import numpy as np
    im = Image.open(path).convert('RGBA')
    arr = np.asarray(im).astype(np.float32)
    a = arr[..., 3:4] / 255.0
    pr, pg, pb = paint
    out = arr[..., :3] * a + np.array([pr, pg, pb], dtype=np.float32) * (1.0 - a)
    for ov_path in overlays:
        if not os.path.exists(ov_path):
            continue
        ov = np.asarray(Image.open(ov_path).convert('RGB')).astype(np.float32)
        h = min(out.shape[0], ov.shape[0])
        w = min(out.shape[1], ov.shape[1])
        ov = ov[:h, :w]
        bright = ov.sum(axis=2, keepdims=True) > 90.0
        out[:h, :w] = np.where(bright, ov, out[:h, :w])
    res = Image.fromarray(np.uint8(np.clip(out, 0, 255)))
    import io
    buf = io.BytesIO()
    res.save(buf, 'PNG', optimize=True)
    buf.seek(0)
    return buf

def bake_paint_albedo(path, paint):
    from PIL import Image
    im = Image.open(path).convert('RGBA')
    px = im.load()
    w, h = im.size
    pr, pg, pb = paint
    out = Image.new('RGBA', (w, h))
    po = out.load()
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            af = a / 255.0
            po[x, y] = (int(pr * (1 - af) + r * af),
                        int(pg * (1 - af) + g * af),
                        int(pb * (1 - af) + b * af), 255)
    import io
    buf = io.BytesIO()
    out.save(buf, 'PNG', optimize=True)
    buf.seek(0)
    return buf

def remap_collapsed_uv(verts, texbuf, target_rgb):
    """Los cuerpos sin UVs reales (caras sin textura de VDrift -> uv (0,1);
    mallas carpaint de SR -> uv (0,0)) colapsan todo el cuerpo en UN texel
    que aqui cae en un pixel oscuro del albedo. Detecta el uv exacto
    dominante (>30% de los verts) y lo remapea al punto del albedo horneado
    mas cercano a target_rgb (vecindario 3x3), con la orientacion uv->PIL
    del juego (v=1 = fila superior)."""
    from collections import Counter
    cnt = Counter(uv for _, uv in verts)
    if not cnt:
        return verts
    uvc, share = cnt.most_common(1)[0]
    if share < 0.3 * len(verts):
        return verts
    import io
    src = texbuf if hasattr(texbuf, 'read') else io.BytesIO(texbuf)
    img = Image.open(src).convert('RGB')
    w, h = img.size
    px = img.load()
    best = None
    best_d = 1e18
    for gy in range(8, h - 8, 16):
        for gx in range(8, w - 8, 16):
            d = 0
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    p = px[gx + dx, gy + dy]
                    d = max(d, abs(p[0] - target_rgb[0]) + abs(p[1] - target_rgb[1]) + abs(p[2] - target_rgb[2]))
            if d < best_d:
                best_d = d
                best = (gx, gy)
    if best is None:
        return verts
    gx, gy = best
    tu, tv = gx / (w - 1), 1.0 - gy / (h - 1)
    out = [((p, (tu, tv)) if uv == uvc else (p, uv)) for p, uv in verts]
    print(f'  remap uv colapsado {uvc} ({100.0*share/len(verts):.0f}% verts) -> ({tu:.3f},{tv:.3f}) pintura~{target_rgb}')
    return out

def conv_vdrift_cardir(cardir, code, name):
    # flip 180 grados en Y solo en la carroceria para coches cuya malla body
    # esta authorizada con el frente al reves respecto al sistema del .car
    # (frente sim = +y: chase camera en y=-6 y hood camera en +y). Se verifica
    # visualmente con renders frente/cola contra la convencion -Z del juego.
    VD_FLIP = set()
    do_flip = code in VD_FLIP
    paint = VD_PAINT.get(code, (180, 180, 185))
    overlays = [os.path.join(cardir, 'brake.png'), os.path.join(cardir, 'reverse.png')]
    texmap = {
        'body': ['body00.png', 'body.png'],
        'glass': ['glass.png'],
        'interior': ['interior.png'],
        'oem_wheel': ['oem_wheel.png'],
        'wheel': ['oem_wheel.png'],
    }
    texmap['wheel'] = ['oem_wheel.png', 'wheel.png'] + ['__fallback_base__']
    def role_of(nm):
        m = nm.lower()
        if 'glass' in m: return 'glass'
        if 'interior' in m: return 'interior'
        if 'wheel' in m: return 'wheel'
        if 'collision' in m or 'driver' in m: return None
        if 'body' in m: return 'body'
        return 'other'

    # wheel positions + tire size from .car
    wheelpos = []
    tiresize = {}
    cur = None
    cur_tire = None
    for line in open(os.path.join(cardir, code + '.car'), errors='ignore'):
        ls = line.strip()
        if ls.startswith('[') and ls.endswith(']'):
            sec = ls[1:-1]
            if sec.startswith('wheel.') and len(sec.split('.')) == 2:
                cur = sec.split('.')[1]
                cur_tire = None
            elif sec.startswith('wheel.') and sec.endswith('.tire'):
                cur_tire = sec.split('.')[1]
                cur = None
            else:
                cur = None; cur_tire = None
        elif '=' in ls:
            k, v = [s.strip() for s in ls.split('=', 1)]
            if '#' in v:
                v = v.split('#', 1)[0].strip()
            if cur and k == 'position':
                wheelpos.append((cur, [float(t) for t in v.split(',')[:3]]))
                cur = None
            elif cur_tire and k == 'size':
                try:
                    tiresize[cur_tire] = [float(t) for t in v.split(',')[:3]]
                except ValueError: pass

    # vdrift coords: x=lateral, y=fwd, z=up; game: x=right,y=up,z=-fwd
    def vd_to_game(v):
        x, y, z = v
        return (x, z, -y)

    def vd_to_game_flip(v):
        x, y, z = v
        return (-x, z, y)

    parts = []
    wheel_part_i = None
    for fn in sorted(os.listdir(cardir)):
        if not fn.endswith('.joe'):
            continue
        base = fn[:-4]
        role = role_of(base)
        if role is None:
            continue
        tex = None
        for c in texmap.get(role, [base + '.png']):
            if c == '__fallback_base__':
                c = base + '.png'
            p = os.path.join(cardir, c)
            if os.path.exists(p):
                tex = p
                break
        if tex is None:
            print(f'  ! no tex for {code}/{base}')
            continue
        alpha = False
        glass = role == 'glass'
        texbuf = None
        if role == 'body':
            texbuf = bake_body_albedo(tex, paint, overlays)
            print(f'  baked paint albedo {code} paint={paint} overlays={[os.path.basename(o) for o in overlays if os.path.exists(o)]}')
        ms = parse_joe(os.path.join(cardir, fn))
        body_map_vd = vd_to_game_flip if (do_flip and role == 'body') else vd_to_game
        for s in ms:
            verts = [(body_map_vd(p), uv) for p, uv in s['verts']]
            if role == 'body' and texbuf is not None:
                verts = remap_collapsed_uv(verts, texbuf, paint)
            if role == 'wheel':
                # scale rim mesh to tire size: mesh fits unit cube, axle along X
                if s['verts']:
                    mw = max(v[0][0] for v in verts) - min(v[0][0] for v in verts)
                    md = max(max(v[0][1] for v in verts), max(v[0][2] for v in verts)) * 2
                    sz = tiresize.get('fl') or tiresize.get('rr')
                    if sz and len(sz) == 3 and md > 0:
                        d = sz[2] * 0.0254 + 2 * (sz[0] * sz[1] / 100.0) / 1000.0
                        sc_d = d / md
                        sc_w = (sz[0] / 1000.0) / mw if mw > 0 else 1.0
                        verts = [((p[0][0] * sc_w, p[0][1] * sc_d, p[0][2] * sc_d), p[1]) for p in verts]
                        print(f'  wheel scaled by d={d:.3f} (x{sc_d:.2f}, w x{sc_w:.2f})')
            entry = {'name': s['name'], 'verts': verts, 'idx': s['idx'],
                     'texpath': tex, 'alpha': alpha}
            if glass:
                entry['ds'] = True
                entry['texbuf'] = smoked_texbuf()
            if texbuf is not None:
                entry['texbuf'] = texbuf
            parts.append(entry)
    # no wheel mesh? borrow TL2's
    if not any('wheel' in p['name'] for p in parts):
        ms = parse_joe(os.path.join(VD_TL2_REF, 'oem_wheel.joe'))
        sz = tiresize.get('fl') or tiresize.get('rr')
        for s in ms:
            verts = [(vd_to_game(p), uv) for p, uv in s['verts']]
            if sz and len(sz) == 3:
                mw = max(v[0][0] for v in verts) - min(v[0][0] for v in verts)
                md = max(max(v[0][1] for v in verts), max(v[0][2] for v in verts)) * 2
                if md > 0:
                    d = sz[2] * 0.0254 + 2 * (sz[0] * sz[1] / 100.0) / 1000.0
                    sc_d = d / md
                    sc_w = (sz[0] / 1000.0) / mw if mw > 0 else 1.0
                    verts = [((p[0][0] * sc_w, p[0][1] * sc_d, p[0][2] * sc_d), p[1]) for p in verts]
            parts.append({'name': 'oem_wheel', 'verts': verts, 'idx': s['idx'],
                          'texpath': os.path.join(VD_TL2_REF, 'oem_wheel.png'), 'alpha': False})
        print(f'  borrowed TL2 wheel for {code}')

    node_defs = []
    wheel_i = next((i for i, p in enumerate(parts) if 'wheel' in p['name']), None)
    for pi, part in enumerate(parts):
        if pi == wheel_i:
            continue
        node_defs.append({'mesh': pi, 'name': part['name']})
    wy = -0.4
    if wheel_i is not None:
        mir_cache = {}
        for key, (sx, sy, sz) in wheelpos:
            gx, gy, gz = vd_to_game((sx, sy, sz))
            wy = sz
            use = wheel_i
            if key.lower() in ('fl', 'rl'):
                if wheel_i not in mir_cache:
                    parts.append(mirror_part(parts[wheel_i]))
                    mir_cache[wheel_i] = len(parts) - 1
                use = mir_cache[wheel_i]
            node_defs.append({'mesh': use, 'name': f'wheel_{key}', 't': (gx, wy, gz)})
    print(f'  wheels: {[n["name"] for n in node_defs if n["name"].startswith("wheel_")]} wy={wy}')
    return build_glb(parts, node_defs, name)

if __name__ == '__main__':
    what = sys.argv[1]
    if what == 'sr':
        conv_sr_cardir(sys.argv[2], sys.argv[3], sys.argv[4])
    else:
        conv_vdrift_cardir(sys.argv[2], sys.argv[3], sys.argv[4])
