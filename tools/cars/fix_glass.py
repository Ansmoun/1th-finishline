#!/usr/bin/env python3
"""Cristal translucido para los GLB de assets/cars.

Dos requisitos:
  - raylib ignora alphaMode del glTF, pero su blend por defecto es alpha y
    el shader multiplica texelColor*colDiffuse: basta con que el ALPHA llegue
    por textura o por baseColorFactor.
  - el rasterizador software del sandbox (RLSW) desactiva el blend si la
    textura no tiene canal alfa (rlsw.h: boundTexture->alpha ==
    SW_PIXEL_ALPHA_NONE). Para ser identico en GPU real y en RLSW, el alpha
    va horneado en una textura RGBA nueva (4x4, misma tinta, alpha 107) y
    baseColorFactor queda con alpha 1.0 (evita multiplicarlo dos veces).

Ademas el nodo glass se mueve al final del orden de nodos: raylib dibuja
los meshes en orden y el cristal debe ir DESPUES del interior y del body
(si no, el depth test tapa lo que hay detras del cristal).

Uso: python3 tools/cars/fix_glass.py [assets/cars]
"""
import io
import json
import os
import struct
import sys

GLASS_ALPHA = 107  # 0.42 * 255


def pad4(n):
    return (4 - (n % 4)) % 4


def load(path):
    d = open(path, 'rb').read()
    magic, ver, tlen = struct.unpack('<III', d[:12])
    assert magic == 0x46546C67
    jlen, jtype = struct.unpack('<I4s', d[12:20])
    j = json.loads(d[20:20 + jlen])
    bin_off = 20 + jlen + pad4(jlen) + 8
    bin_len, = struct.unpack('<I', d[bin_off - 8:bin_off - 4])
    assert bin_off + bin_len == len(d), f'BIN inconsistente en {path}'
    return j, d, bin_off, bin_len


def save(path, j, d, bin_off, bin_len):
    jtxt = json.dumps(j, separators=(',', ':')).encode()
    jtxt += b' ' * pad4(len(jtxt))
    total = 12 + 8 + len(jtxt) + 8 + bin_len
    out = struct.pack('<III', 0x46546C67, 2, total)
    out += struct.pack('<I4s', len(jtxt), b'JSON') + jtxt
    out += struct.pack('<I4s', bin_len, b'BIN\0') + d[bin_off:bin_off + bin_len]
    assert len(out) == total
    open(path, 'wb').write(out)


def rgba_tex_append(j, d, bin_off, bin_len, rgba):
    """Anade una imagen RGBA 4x4 al final del buffer.

    Devuelve (tex_idx_nueva, bin_nuevo). Los bufferViews existentes no se
    tocan: los datos nuevos van al final del buffer.
    """
    data = bytes(rgba)
    data += b'\0' * pad4(len(data))
    # anclar al final REAL del chunk BIN (puede llevar padding que
    # buffers[0].byteLength no cuenta) y alinear el offset a 4
    view_off = bin_len + pad4(bin_len)
    j['bufferViews'].append({'buffer': 0, 'byteOffset': view_off, 'byteLength': len(data)})
    j['images'].append({'bufferView': len(j['bufferViews']) - 1, 'mimeType': 'image/png'})
    tex_idx = len(j['textures'])
    j['textures'].append({'source': len(j['images']) - 1})
    j['buffers'][0]['byteLength'] = view_off + len(data)
    gap = d[bin_off + bin_len:bin_off + view_off]  # padding existente, si hay
    newbin = d[bin_off:bin_off + bin_len] + gap + data
    return tex_idx, newbin


def fix(path):
    j, d, bin_off, bin_len = load(path)
    nodes = j.get('nodes', [])
    # E1: sr_N1/sr_S1 nombran su cristal *_window (mismo tratamiento)
    glass_nodes = [i for i, n in enumerate(nodes)
                   if (lambda s: s.endswith('glass') or s.endswith('window'))
                   ((n.get('name') or '').lower())]
    if not glass_nodes:
        return 'sin nodo glass'

    mats = j.get('materials', [])
    tex_idx_new = None

    for gi in glass_nodes:
        mesh = nodes[gi].get('mesh')
        if mesh is None:
            continue
        for prim in j['meshes'][mesh].get('primitives', []):
            mi = prim.get('material')
            if mi is None:
                continue
            mat = mats[mi]
            pbr = mat.setdefault('pbrMetallicRoughness', {})
            f = pbr.get('baseColorFactor', [1, 1, 1, 1])

            if tex_idx_new is None:
                texi = pbr.get('baseColorTexture', {}).get('index')
                if texi is not None:
                    src = j['textures'][texi].get('source')
                    im = j['images'][src]
                    bv = j['bufferViews'][im['bufferView']]
                    raw = d[bin_off + bv.get('byteOffset', 0):
                            bin_off + bv.get('byteOffset', 0) + bv['byteLength']]
                    t = None
                    try:
                        from PIL import Image
                        t = Image.open(io.BytesIO(raw)).convert('RGB')
                    except Exception:
                        pass
                    if t is not None and min(t.size) <= 8:
                        from PIL import Image
                        w, h = t.size
                        c = t.getpixel((0, 0))
                        rgba = bytes((c[0], c[1], c[2], GLASS_ALPHA)) * (w * h)
                        pio = io.BytesIO()
                        Image.frombytes('RGBA', (w, h), rgba).save(pio, 'PNG')
                        tex_idx_new, nb = rgba_tex_append(j, d, bin_off, bin_len, pio.getvalue())
                        d = d[:bin_off] + nb
                        bin_len = len(nb)

            if tex_idx_new is not None:
                pbr['baseColorTexture'] = {'index': tex_idx_new}
            pbr['baseColorFactor'] = [f[0], f[1], f[2], 1.0]
            mat['alphaMode'] = 'BLEND'

    if tex_idx_new is None:
        # sin textura 4x4 que sustituir: alpha por factor (GPU real; RLSW no
        # blendara sin textura con alfa, pero el cristal en RLSW ya era opaco)
        for gi in glass_nodes:
            mesh = nodes[gi].get('mesh')
            if mesh is None:
                continue
            for prim in j['meshes'][mesh].get('primitives', []):
                mi = prim.get('material')
                if mi is None:
                    continue
                pbr = mats[mi].setdefault('pbrMetallicRoughness', {})
                f = pbr.get('baseColorFactor', [1, 1, 1, 1])
                pbr['baseColorFactor'] = [f[0], f[1], f[2], GLASS_ALPHA / 255.0]
                mats[mi]['alphaMode'] = 'BLEND'

    # nodo glass al final del orden de dibujo
    order = [i for i in range(len(nodes)) if i not in glass_nodes] + glass_nodes
    remap = {old: new for new, old in enumerate(order)}
    new_nodes = [nodes[old] for old in order]
    for n in new_nodes:
        if 'children' in n:
            n['children'] = [remap[c] for c in n['children']]
    for scene in j.get('scenes', []):
        scene['nodes'] = [remap[r] for r in scene.get('nodes', [])]
    j['nodes'] = new_nodes

    save(path, j, d, bin_off, bin_len)
    return f'glass RGBA alpha={GLASS_ALPHA}/255, orden={len(nodes)} nodos'


def main():
    base = sys.argv[1] if len(sys.argv) > 1 else 'assets/cars'
    for f in sorted(os.listdir(base)):
        if not f.endswith('.glb'):
            continue
        p = os.path.join(base, f)
        try:
            print(f'{f}: {fix(p)}')
        except Exception as e:
            print(f'{f}: ERROR {e}')


if __name__ == '__main__':
    main()
