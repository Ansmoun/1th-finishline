#!/usr/bin/env python3
"""
Conversor AC3D (.ac / .acc de TORCS / Speed Dreams) -> GLB.

- Un mesh por textura base (igual que los alpine del juego: nodos
  other_N / rail_N / road_N, orden alfabetico dentro de cada categoria
  y categorias en orden other, rail, road).
- Texturas PNG embebidas en el GLB (raylib 6 no compila JPG).
- Clasificacion para colisiones: road = asfalto, rail = vallas/muros,
  resto = decoracion.
- Al final imprime el contenido sugerido de los .road/.rail, el bbox y
  una salida (spawn) sobre el asfalto con su rumbo.

Uso: acc2glb.py <pista.ac|pista.acc> <dir_texturas> <salida.glb>
"""
import math
import os
import re
import struct
import sys
from collections import OrderedDict

ROAD_PAT = re.compile(r'road|asphalt|tarmac|street|concrete-pit', re.I)
RAIL_PAT = re.compile(r'wall|barrier|fence|mur|poutre|barg|bar-|tirewall|haywall|stonewall|tr-bar|arms', re.I)


class Node:
    __slots__ = ('typ', 'name', 'tex', 'loc', 'rot', 'verts', 'surfs', 'kids', 'children')

    def __init__(self):
        self.typ = 'poly'
        self.name = ''
        self.tex = None
        self.loc = (0.0, 0.0, 0.0)
        self.rot = None
        self.verts = []
        self.surfs = []
        self.kids = []
        self.children = []


def parse_ac(path):
    lines = open(path, 'r', errors='ignore').read().splitlines()
    pos = 0
    materials = []

    def skip_ws():
        nonlocal pos
        while pos < len(lines) and not lines[pos].strip():
            pos += 1

    def peek():
        skip_ws()
        return lines[pos].strip() if pos < len(lines) else None

    def take():
        nonlocal pos
        skip_ws()
        l = lines[pos].strip()
        pos += 1
        return l

    # header + materials
    if not take().startswith('AC3D'):
        raise SystemExit('no es AC3D: ' + path)
    while True:
        l = peek()
        if l is None:
            break
        if l.startswith('OBJECT'):
            break
        l = take()
        if l.startswith('MATERIAL'):
            nums = re.findall(r'-?[\d.]+', l)
            rgb = [float(x) for x in nums[0:3]]
            materials.append(rgb)

    def parse_body():
        n = Node()
        n.typ = 'poly'
        while True:
            l = peek()
            if l is None or l.startswith('OBJECT'):
                break
            l = take()
            key = l.split(None, 1)[0]
            if key == 'OBJECT' or key == 'kids':
                # kids se procesa fuera; OBJECT no deberia ocurrir aqui
                if key == 'kids':
                    n.kids = int(l.split()[1])
            elif key == 'numvert':
                cnt = int(l.split()[1])
                for _ in range(cnt):
                    p = take().split()
                    n.verts.append((float(p[0]), float(p[1]), float(p[2])))
            elif key == 'numsurf':
                cnt = int(l.split()[1])
                for _ in range(cnt):
                    sl = take()          # SURF 0x..
                    ml = take()          # mat N
                    rl = take()          # refs K
                    k = int(rl.split()[1])
                    refs = []
                    for _ in range(k):
                        rr = take().split()
                        refs.append((int(rr[0]), float(rr[1]), float(rr[2])))
                    n.surfs.append((int(ml.split()[1]), refs, sl))
            elif key == 'data':
                cnt = int(l.split()[1])
                for _ in range(cnt):
                    take()
            elif key == 'texture':
                q = re.findall(r'"([^"]+)"', l)
                if not q:
                    q = l.split()[1:]
                suffix = l.split('"')[-1].strip()
                is_base = suffix in ('', 'base')
                if q and is_base and 'empty' not in q[0] and q[0] != '(null)':
                    n.tex = q[0]
            elif key == 'loc':
                v = l.split()[1:4]
                n.loc = tuple(float(x) for x in v)
            elif key == 'rot':
                n.rot = [float(x) for x in l.split()[1:10]]
            elif key == 'name':
                q = re.findall(r'"([^"]*)"', l)
                if q:
                    n.name = q[0]
            elif key == 'OBJECT':
                break
        return n

    # Maquina de pila secuencial: los ACC reales a veces declaran mas
    # hijos de los que trae el fichero; se recorta sin romper el arbol.
    world = Node()
    world.typ = 'world'
    world.kids = 1
    stack = [(world, 1)]
    total = 0
    while peek() is not None:
        l = take()
        if not l.startswith('OBJECT'):
            continue
        node = parse_body()
        total += 1
        parent, rem = stack[-1]
        parent.children.append(node)
        if rem - 1 > 0:
            stack[-1] = (parent, rem - 1)
        else:
            stack.pop()
        if node.kids > 0:
            stack.append((node, node.kids))
    while len(stack) > 1:
        stack.pop()
    return materials, world


def flatten(node, mat, loc, rot, out):
    m = rot
    l = loc
    if node.rot is not None:
        r = node.rot
        m = [sum(m[ci * 3 + cj] * r[cj * 3 + ri] for cj in range(3))
             for ri in range(3) for ci in range(3)] if m else node.rot
    tl = list(node.loc)
    if m:
        base = (l[0] + m[0] * tl[0] + m[3] * tl[1] + m[6] * tl[2],
                l[1] + m[1] * tl[0] + m[4] * tl[1] + m[7] * tl[2],
                l[2] + m[2] * tl[0] + m[5] * tl[1] + m[8] * tl[2])
    else:
        base = (l[0] + tl[0], l[1] + tl[1], l[2] + tl[2])

    if node.typ in ('poly', 'world'):
        def xf(v):
            x, y, z = v
            if m:
                return (l[0] + m[0] * x + m[3] * y + m[6] * z,
                        l[1] + m[1] * x + m[4] * y + m[7] * z,
                        l[2] + m[2] * x + m[5] * y + m[8] * z)
            return (l[0] + x, l[1] + y, l[2] + z)

        if node.verts:
            out.append((node, [xf(v) for v in node.verts], base))
    for k in node.children:
        flatten(k, mat, base, m, out)


def classify(tex):
    if not tex:
        return 'other'
    if ROAD_PAT.search(tex):
        return 'road'
    if RAIL_PAT.search(tex):
        return 'rail'
    return 'other'


def resolve_tex(tex, texdirs):
    if not tex:
        return None
    base = os.path.basename(tex)
    cands = [base]
    if base.endswith('.rgb'):
        cands.append(base[:-4] + '.png')
    if base.endswith('.png'):
        cands.append(base[:-4] + '.rgb')
    for d in texdirs:
        for c in cands:
            p = os.path.join(d, c)
            if os.path.isfile(p):
                # .rgb (SGI) se lee con PIL en load_png_scaled y se
                # re-empaqueta como PNG dentro del GLB.
                if c.endswith('.png'):
                    return p
                try:
                    from PIL import Image  # noqa: F401
                    return p
                except ImportError:
                    warn_once('%s solo existe (sin PIL para leer .rgb), se ignora color' % p)
                    return None
    warn_once('textura no encontrada: %s (gris)' % base)
    return None


def load_png_scaled(path, max_dim=384):
    """Lee un PNG (o .rgb SGI via PIL) y lo reescala (LANCZOS) si supera
    max_dim en cualquier lado. Reduce mucho el peso del GLB; raylib
    muestrea igual.

    Hitos 6 (fix aura arboles): si la textura trae canal alfa con valores
    parciales, se binariza con cutoff 0.5 (mismo semantics del alpha-test
    de TORCS/trackgen). raylib ignora alphaMode del glTF y el raster
    software mezcla alfa parcial: una copa con 37% de pixeles alfa 1..254
    se ve translucida y deja ver el vacio detras. Con alfa binario la copa
    es solida y solo los huecos reales son transparentes."""
    try:
        from PIL import Image
        import io
    except ImportError:
        return open(path, 'rb').read()
    im = Image.open(path)
    if im.mode not in ('RGB', 'RGBA'):
        im = im.convert('RGBA' if 'A' in im.mode or im.mode == 'P' else 'RGB')
    w, h = im.size
    if max(w, h) > max_dim:
        if w >= h:
            nw, nh = max_dim, max(1, round(h * max_dim / w))
        else:
            nw, nh = max(1, round(w * max_dim / h)), max_dim
        im = im.resize((nw, nh), Image.LANCZOS)
    if im.mode == 'RGBA':
        # despues del resize: LANCZOS re-introduciria alfa parcial entre
        # los bordes 0/255 de la binarizacion.
        import numpy as np
        a = np.array(im)
        alpha = a[..., 3]
        if ((alpha > 0) & (alpha < 255)).any():
            alpha = np.where(alpha >= 128, 255, 0).astype('uint8')
            a[..., 3] = alpha
            im = Image.fromarray(a, 'RGBA')
    buf = io.BytesIO()
    im.save(buf, 'PNG', optimize=True)
    return buf.getvalue()


def write_glb(path, meshes):
    """meshes: list of (name, positions, normals, uvs, indices, png_bytes|None)"""
    blob = bytearray()
    buffer_views = []
    accessors = []
    images = []
    textures = []
    materials = []
    nodes = []
    meshes_j = []

    def add_view(data, target=None):
        pad = (4 - len(blob) % 4) % 4
        blob.extend(b'\0' * pad)
        off = len(blob)
        blob.extend(data)
        v = {'buffer': 0, 'byteOffset': off, 'byteLength': len(data)}
        if target:
            v['target'] = target
        buffer_views.append(v)
        return len(buffer_views) - 1

    for (name, pos, nrm, uv, idx, png) in meshes:
        pa = None
        f = struct.pack('<%df' % len(pos), *pos)
        v = add_view(f, 34962)
        accessors.append({'bufferView': v, 'componentType': 5126, 'count': len(pos) // 3,
                          'type': 'VEC3', 'min': [min(pos[0::3]), min(pos[1::3]), min(pos[2::3])],
                          'max': [max(pos[0::3]), max(pos[1::3]), max(pos[2::3])]})
        pa = len(accessors) - 1
        f = struct.pack('<%df' % len(nrm), *nrm)
        v = add_view(f, 34962)
        accessors.append({'bufferView': v, 'componentType': 5126, 'count': len(nrm) // 3, 'type': 'VEC3'})
        na = len(accessors) - 1
        f = struct.pack('<%df' % len(uv), *uv)
        v = add_view(f, 34962)
        accessors.append({'bufferView': v, 'componentType': 5126, 'count': len(uv) // 2, 'type': 'VEC2'})
        ua = len(accessors) - 1
        f = struct.pack('<%dI' % len(idx), *idx)
        v = add_view(f, 34963)
        accessors.append({'bufferView': v, 'componentType': 5125, 'count': len(idx), 'type': 'SCALAR'})
        ia = len(accessors) - 1

        mat_idx = 0
        if png:
            v = add_view(png)
            images.append({'bufferView': v, 'mimeType': 'image/png'})
            textures.append({'source': len(images) - 1})
            materials.append({'name': name + '_mat', 'pbrMetallicRoughness':
                              {'baseColorTexture': {'index': len(textures) - 1},
                               'metallicFactor': 0.0, 'roughnessFactor': 1.0},
                              'doubleSided': True})
            mat_idx = len(materials) - 1
        else:
            materials.append({'name': name + '_mat', 'pbrMetallicRoughness':
                              {'baseColorFactor': [0.5, 0.5, 0.5, 1.0],
                               'metallicFactor': 0.0, 'roughnessFactor': 1.0},
                              'doubleSided': True})
            mat_idx = len(materials) - 1

        meshes_j.append({'name': name, 'primitives': [
            {'attributes': {'POSITION': pa, 'NORMAL': na, 'TEXCOORD_0': ua},
             'indices': ia, 'material': mat_idx}]})
        nodes.append({'mesh': len(meshes_j) - 1, 'name': name})

    gltf = {
        'asset': {'version': '2.0', 'generator': 'acc2glb 1th-finishline'},
        'scene': 0,
        'scenes': [{'nodes': list(range(len(nodes)))}],
        'nodes': nodes,
        'meshes': meshes_j,
        'materials': materials,
        'buffers': [{'byteLength': len(blob)}],
        'bufferViews': buffer_views,
        'accessors': accessors,
    }
    if images:
        gltf['images'] = images
        gltf['textures'] = textures

    pad = (4 - len(blob) % 4) % 4
    blob.extend(b'\0' * pad)
    jb = json.dumps(gltf, separators=(',', ':')).encode()
    jb += b' ' * ((4 - len(jb) % 4) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sII', b'glTF', 2, 12 + 8 + len(jb) + 8 + len(blob)))
        f.write(struct.pack('<I', len(jb)))
        f.write(b'JSON')
        f.write(jb)
        f.write(struct.pack('<I', len(blob)))
        f.write(b'BIN\0')
        f.write(blob)


_warned = set()


def warn_once(msg):
    if msg not in _warned:
        _warned.add(msg)
        print('AVISO:', msg)


def main():
    src, texdir, out = sys.argv[1], sys.argv[2], sys.argv[3]
    # argv[4:]: directorios extra de texturas (torcs-data comparte
    # texturas en data/textures y en otras pistas).
    texdirs = [texdir, os.path.dirname(src)] + list(sys.argv[4:])
    materials, world = parse_ac(src)

    polys = []
    flatten(world, materials, (0.0, 0.0, 0.0), None, polys)

    groups = OrderedDict()
    tri_count = 0
    for (node, wverts, base) in polys:
        tex = node.tex
        texpath = resolve_tex(tex, texdirs)
        key = tex if tex else 'none'
        g = groups.setdefault(key, {'texpath': texpath, 'tris': []})
        for (mat_i, refs, sl) in node.surfs:
            if len(refs) < 3:
                continue
            vs = node.verts
            for k in range(1, len(refs) - 1):
                a, b, c = refs[0], refs[k], refs[k + 1]
                if a[0] >= len(vs) or b[0] >= len(vs) or c[0] >= len(vs):
                    continue
                g['tris'].append((wverts[a[0]], a[1], a[2],
                                  wverts[b[0]], b[1], b[2],
                                  wverts[c[0]], c[1], c[2]))
                tri_count += 1

    cats = {'other': [], 'rail': [], 'road': []}
    for key, g in groups.items():
        if not g['tris']:
            continue
        cat = classify(key)
        cats[cat].append((key, g))

    meshes = []
    idx_by_cat = {'other': 0, 'rail': 0, 'road': 0}
    report = []
    for cat in ('other', 'rail', 'road'):
        for (key, g) in sorted(cats[cat], key=lambda e: e[0]):
            name = '%s_%d' % (cat, idx_by_cat[cat])
            idx_by_cat[cat] += 1
            positions = []
            uvs = []
            indices = []
            normals = []
            for (pa, ua, va, pb, ub, vb, pc, uc, vc) in g['tris']:
                i0 = len(positions) // 3
                positions += [pa[0], pa[1], pa[2], pb[0], pb[1], pb[2], pc[0], pc[1], pc[2]]
                uvs += [ua, va, ub, vb, uc, vc]
                ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
                vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
                nx = uy * vz - uz * vy
                ny = uz * vx - ux * vz
                nz = ux * vy - uy * vx
                ln = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
                for _ in range(3):
                    normals += [nx / ln, ny / ln, nz / ln]
                indices += [i0, i0 + 1, i0 + 2]
            png = load_png_scaled(g['texpath']) if g['texpath'] else None
            meshes.append((name, positions, normals, uvs, indices, png))
            report.append((name, key, len(g['tris'])))

    write_glb(out, meshes)
    print('escrito %s: %d mallas, %d triangulos' % (out, len(meshes), tri_count))
    for (name, key, nt) in report:
        print('%-10s %-28s %7d tris' % (name, key, nt))

    idx = {m[0]: i for i, m in enumerate(meshes)}
    for cat in ('road', 'rail'):
        ids = [idx[n] for (n, k, t) in report if n.startswith(cat)]
        if ids:
            fn = os.path.splitext(out)[0] + ('.road' if cat == 'road' else '.rail')
            with open(fn, 'w') as f:
                for i in ids:
                    f.write('%d %d\n' % (i, i))
            print('%s: %s' % (fn, ids))


if __name__ == '__main__':
    import json
    main()
