"""Enriquecimiento de celdas planas del atlas (backlog #3, "albedo plano").

rx7fd: 53% del body pinta de la celda (row0,col0) que es azul LISO
(39,65,135); r32: 62% pinta de una sola celda. Diagnostico §6.2b de
docs/CARS_PIEZAS.md. Fix: repintar esas celdas con sombreado de paneles
(gradiente vertical por altura del coche, oscurecimiento en bordes
laterales, ruido sutil, costuras horizontales tenues) manteniendo el
color base. No se toca la textura original: se anade una nueva y se
retargetea el material del body.

Uso: python3 tools/cars/enrich_paint_cells.py [id ...]  (default: rx7fd ae86 s2000)
"""
import io
import os
import struct
import sys
from collections import Counter

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import patch_glb  # noqa: E402
from patch_glb import read_glb, write_glb  # noqa: E402


def body_prim(j):
    best = None
    for mi, m in enumerate(j['meshes']):
        for p in m['primitives']:
            uv_i = p['attributes'].get('TEXCOORD_0')
            pos_i = p['attributes'].get('POSITION')
            if uv_i is None or pos_i is None:
                continue
            n = j['accessors'][pos_i]['count']
            if best is None or n > best[0]:
                best = (n, mi, p)
    return best


def enrich(c):
    path = f'assets/cars/{c}.glb'
    j, binc = read_glb(path)
    res = body_prim(j)
    if res is None:
        print(f'{c}: sin body')
        return
    n, mi, prim = res
    uv_i = prim['attributes']['TEXCOORD_0']
    a = j['accessors'][uv_i]
    bv = j['bufferViews'][a['bufferView']]
    off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    vals = struct.unpack_from(f'<{n * 2}f', binc, off)
    us = vals[0::2]
    vs = vals[1::2]
    tex_i = j['materials'][prim['material']][
        'pbrMetallicRoughness']['baseColorTexture']['index']
    im = j['images'][j['textures'][tex_i]['source']]
    tbv = j['bufferViews'][im['bufferView']]
    blob = bytes(binc[tbv['byteOffset']:
                      tbv['byteOffset'] + tbv['byteLength']])
    img = Image.open(io.BytesIO(blob)).convert('RGB')
    W, H = img.size
    px = img.load()
    cnt = Counter()
    for u, v in zip(us, vs):
        col = min(7, max(0, int(u * 8)))
        row = min(7, max(0, int(v * 8)))
        cnt[(row, col)] += 1
    (row, col), verts = cnt.most_common(1)[0]
    if verts < n * 0.35:
        print(f'{c}: celda dominante solo {verts}/{n}, sin cambios')
        return
    cw, ch = W // 8, H // 8
    x0, y0 = col * cw, row * ch
    tot = [0, 0, 0]
    k = 0
    for yy in range(y0, y0 + ch, 2):
        for xx in range(x0, x0 + cw, 2):
            p = px[xx, yy]
            tot[0] += p[0]; tot[1] += p[1]; tot[2] += p[2]; k += 1
    base = tuple(t // k for t in tot)
    lum = sum(base) / 3.0
    if lum < 60.0:
        base = tuple(min(255, int(b * (100.0 / max(40.0, lum))))
                     for b in base)
    new = img.copy()
    npx = new.load()
    rng_state = 12345
    for yy in range(ch):
        for xx in range(cw):
            fx = xx / (cw - 1.0)
            fy = yy / (ch - 1.0)
            rng_state = (1103515245 * rng_state + 12345) & 0x7FFFFFFF
            noise = ((rng_state >> 16) % 21) - 10
            vert = 1.0 - 0.30 * fy
            edge = 1.0 - 0.28 * (abs(fx - 0.5) * 2.0) ** 2.2
            seam = 0.90 if abs(fy - 0.36) < 0.012 or \
                abs(fy - 0.68) < 0.012 else 1.0
            g = vert * edge * seam
            npx[x0 + xx, y0 + yy] = tuple(
                max(0, min(255, int(b * g) + noise)) for b in base)
    buf = io.BytesIO()
    new.save(buf, 'PNG', optimize=True)
    patch_glb.j_views = j['bufferViews']
    patch_glb.j_accs = j['accessors']
    vi = patch_glb.add_view(binc, buf.getvalue())
    j['images'].append({'bufferView': vi, 'mimeType': 'image/png'})
    j['textures'].append({'source': len(j['images']) - 1, 'sampler': 0})
    j['materials'][prim['material']].setdefault(
        'pbrMetallicRoughness', {})[
        'baseColorTexture'] = {'index': len(j['textures']) - 1}
    write_glb(path, j, binc)
    print(f'{c}: celda (row{row},col{col}) enriquecida '
          f'({verts}/{n} verts, base {base})')


if __name__ == '__main__':
    for cid in (sys.argv[1:] or ['ae86', 's2000']):
        enrich(cid)
