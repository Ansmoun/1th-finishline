"""Parcheo determinista de los GLB de assets/cars/ (los fixes que antes solo
existian en el pipeline de conversion, aplicados sobre los GLB ya generados):

 1. Espejo del lado izquierdo: la misma malla de rueda/freno se instanciaba
    en las 4 esquinas solo con traslacion, sin espejar, asi el rin quedaba
    mirando hacia afuera de UN lado y del otro se veia el disco de freno.
    Para los nodos wheel_fl/wheel_rl/brake_fl/brake_rl se crea una copia de
    la malla con x -> -x y el orden de los indices invertido por triangulo
    (mantiene el winding y el backface culling correctos).

 2. Cristal opaco: la textura de cristal de SR/VDrift es transparente al
    100% con RGB negro, asi que a traves del coche se ve la carretera.
    El material de cristal pasa a OPAQUE con un tinte ahumado horneado.

Uso: python3 tools/cars/patch_glb.py [dir]   (por defecto assets/cars)
"""
import io
import json
import os
import struct
import sys

from PIL import Image

SMOKED = (28, 32, 40, 255)


def smoked_png():
    im = Image.new('RGBA', (4, 4), SMOKED)
    buf = io.BytesIO()
    im.save(buf, 'PNG', optimize=True)
    return buf.getvalue()


def read_glb(path):
    d = open(path, 'rb').read()
    clen, ctype = struct.unpack_from('<II', d, 12)
    j = json.loads(d[20:20 + clen])
    off = 20 + clen
    hlen, htype = struct.unpack_from('<II', d, off)
    assert htype == 0x004E4942
    return j, bytearray(d[off + 8:off + 8 + hlen])


def write_glb(path, j, binc):
    while len(binc) % 4:
        binc.append(0)
    j['buffers'][0]['byteLength'] = len(binc)
    bj = json.dumps(j, separators=(',', ':')).encode()
    while len(bj) % 4:
        bj += b' '
    total = 20 + len(bj) + 8 + len(binc)
    out = b'glTF' + struct.pack('<I', 2) + struct.pack('<I', total)
    out += struct.pack('<I', len(bj)) + b'JSON' + bj
    out += struct.pack('<I', len(binc)) + b'BIN\x00' + bytes(binc)
    open(path, 'wb').write(out)


def read_acc(j, binc, idx):
    a = j['accessors'][idx]
    bv = j['bufferViews'][a['bufferView']]
    off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    comp = {'VEC3': 3, 'VEC2': 2, 'SCALAR': 1}[a['type']]
    fmt = {5126: 'f', 5123: 'H', 5125: 'I'}[a['componentType']]
    vals = struct.unpack_from('<' + fmt * (a['count'] * comp), binc, off)
    return a, [tuple(vals[i * comp:(i + 1) * comp]) for i in range(a['count'])]


def add_view(binc, data, target=None):
    while len(binc) % 4:
        binc.append(0)
    bv = {'buffer': 0, 'byteOffset': len(binc), 'byteLength': len(data)}
    if target:
        bv['target'] = target
    binc.extend(data)
    j_views.append(bv)
    return len(j_views) - 1


def add_acc(binc, data, comp_type, vtype, count, mn=None, mx=None, target=None):
    bv = add_view(binc, data, target)
    a = {'bufferView': bv, 'componentType': comp_type, 'count': count, 'type': vtype}
    if mn is not None:
        a['min'] = mn
        a['max'] = mx
    j_accs.append(a)
    return len(j_accs) - 1


def flat(tuples):
    out = []
    for t in tuples:
        out.extend(t)
    return out


j_views = None
j_accs = None


def mirror_mesh(j, binc, mi):
    prims = []
    for prim in j['meshes'][mi]['primitives']:
        _, pos = read_acc(j, binc, prim['attributes']['POSITION'])
        _, nrm = read_acc(j, binc, prim['attributes']['NORMAL'])
        idx_acc, idx = read_acc(j, binc, prim['indices'])
        idx = [v[0] for v in idx]
        mpos = [(-x, y, z) for (x, y, z) in pos]
        mnrm = [(-x, y, z) for (x, y, z) in nrm]
        midx = []
        for t in range(0, len(idx), 3):
            a, b, c = idx[t], idx[t + 1], idx[t + 2]
            midx.extend((a, c, b))
        xs = [p[0] for p in mpos]
        ys = [p[1] for p in mpos]
        zs = [p[2] for p in mpos]
        ai_pos = add_acc(binc, struct.pack(f'<{len(mpos) * 3}f', *flat(mpos)), 5126, 'VEC3',
                         len(mpos), [min(xs), min(ys), min(zs)], [max(xs), max(ys), max(zs)], 34962)
        ai_nrm = add_acc(binc, struct.pack(f'<{len(mnrm) * 3}f', *flat(mnrm)), 5126, 'VEC3',
                         len(mnrm), None, None, 34962)
        fmt = {5123: 'H', 5125: 'I'}[idx_acc['componentType']]
        ai_idx = add_acc(binc, struct.pack(f'<{len(midx)}{fmt}', *midx), idx_acc['componentType'],
                         'SCALAR', len(midx), None, None, 34963)
        prims.append({'attributes': {'POSITION': ai_pos, 'NORMAL': ai_nrm,
                                     'TEXCOORD_0': prim['attributes']['TEXCOORD_0']},
                      'indices': ai_idx, 'material': prim['material']})
    j['meshes'].append({'primitives': prims})
    return len(j['meshes']) - 1


def patch(path):
    global j_views, j_accs
    j, binc = read_glb(path)
    j_views = j['bufferViews']
    j_accs = j['accessors']
    changed = []

    mir = {}
    left = ('fl', 'rl')
    for nd in j['nodes']:
        nm = nd.get('name', '').lower()
        kind = None
        if nm.startswith('wheel_') and nm[6:] in left:
            kind = 'wheel'
        elif nm.startswith('brake_') and nm[6:] in left:
            kind = 'brake'
        if not kind:
            continue
        mi = nd['mesh']
        if mi not in mir:
            mir[mi] = mirror_mesh(j, binc, mi)
        if nd['mesh'] != mir[mi]:
            nd['mesh'] = mir[mi]
            changed.append(f'{kind}-izq espejado')

    sp = smoked_png()
    for mi, mesh in enumerate(j['meshes']):
        for prim in mesh['primitives']:
            mat = j['materials'][prim['material']]
            if 'glass' not in mat.get('name', '').lower():
                continue
            mat['alphaMode'] = 'OPAQUE'
            mat['doubleSided'] = True
            mat.setdefault('pbrMetallicRoughness', {})['roughnessFactor'] = 0.9
            bv = add_view(binc, sp)
            j['images'].append({'bufferView': bv, 'mimeType': 'image/png'})
            j['textures'].append({'source': len(j['images']) - 1, 'sampler': 0})
            mat['pbrMetallicRoughness']['baseColorTexture'] = {'index': len(j['textures']) - 1}
            changed.append(f'cristal opaco ({mat["name"]})')

    write_glb(path, j, binc)
    return changed


if __name__ == '__main__':
    d = sys.argv[1] if len(sys.argv) > 1 else 'assets/cars'
    for fn in sorted(os.listdir(d)):
        if not fn.endswith('.glb'):
            continue
        ch = patch(os.path.join(d, fn))
        print(f'{fn[:-4]:10s} {"; ".join(ch) if ch else "sin cambios"}')
