"""Parche de rangos UV del body (backlog #3, diagnosticado con
uv_atlas_report.py). Los sr_* salieron del conversor .joe->GLB con UVs
fuera de [0,1] o colapsadas; el muestreo repetia/envolvia el atlas y el
coche se veia "buggeado":

  sr_fn   u,v en [0.5,1.5]  -> shift -0.5 (restaura el mapeo original)
  sr_s8   u,v en [-1,1]     -> mod 1.0 (mitad espejada reusa el atlas)
  sr_mo   u,v fuera x4-x11  -> mod 1.0 (idem)
  sr_hr   u en [-1,1], v colapsado a +/-0.05 (tira del 5% del atlas)
          -> u mod 1.0 + v re-expandido por posicion z del vertice
  rx7fd   1489 verts del body caen en la celda (0,0) del atlas casi
          NEGRA (media 3/255) -> se remapean a la celda (2,0) con
          detalle, con mapeo coherente por posicion (x,z), y la celda
          negra se repinta con el color del coche.

Todas las operaciones son deterministas y solo tocan el accessor TEXCOORD_0
del body (in-place, mismo tamano) y, para rx7fd, anaden una textura nueva
(sin tocar la original). Uso: python3 tools/cars/fix_uvranges.py [id...]
"""
import io
import json
import os
import struct
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from patch_glb import read_glb, write_glb, add_view  # noqa: E402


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


def acc_offset(j, binc, idx):
    a = j['accessors'][idx]
    bv = j['bufferViews'][a['bufferView']]
    return bv.get('byteOffset', 0) + a.get('byteOffset', 0), a['count']


def patch_inplace_uv(j, binc, prim, fn):
    uv_i = prim['attributes']['TEXCOORD_0']
    off, n = acc_offset(j, binc, uv_i)
    vals = list(struct.unpack_from(f'<{n * 2}f', binc, off))
    for k in range(n):
        u, v = vals[2 * k], vals[2 * k + 1]
        nu, nv, _ = fn(u, v, k)
        vals[2 * k] = nu
        vals[2 * k + 1] = nv
    struct.pack_into(f'<{n * 2}f', binc, off, *vals)
    return n


def positions_minmax(j, binc, prim):
    pos_i = prim['attributes']['POSITION']
    off, n = acc_offset(j, binc, pos_i)
    vals = struct.unpack_from(f'<{n * 3}f', binc, off)
    xs = vals[0::3]
    zs = vals[2::3]
    return min(xs), max(xs), min(zs), max(zs), n


def fix_wrapped(cars):
    for c in cars:
        path = f'assets/cars/{c}.glb'
        j, binc = read_glb(path)
        res = body_prim(j)
        if res is None:
            print(f'{c}: sin body, saltado')
            continue
        n, mi, prim = res
        pos_i = prim['attributes']['POSITION']
        poff, pn = acc_offset(j, binc, pos_i)
        pv = struct.unpack_from(f'<{pn * 3}f', binc, poff)

        if c == 'sr_fn':
            fn = lambda u, v, k: (u - 0.5, v - 0.5, k)
        elif c in ('sr_s8', 'sr_mo'):
            fn = lambda u, v, k: (u - float(int(u // 1.0)),
                                  v - float(int(v // 1.0)), k)
        elif c == 'sr_hr':
            zs = pv[2::3]
            zmin, zmax = min(zs), max(zs)
            def fn(u, v, k):
                z = pv[3 * k + 2]
                t = (z - zmin) / (zmax - zmin) if zmax > zmin else 0.5
                return u, 0.06 + 0.88 * t, k
        else:
            print(f'{c}: sin regla, saltado')
            continue
        cnt = patch_inplace_uv(j, binc, prim, fn)
        write_glb(path, j, binc)
        print(f'{c}: {cnt} UVs parcheadas (mesh {mi})')


def fix_rx7fd(path='assets/cars/rx7fd.glb'):
    j, binc = read_glb(path)
    res = body_prim(j)
    n, mi, prim = res
    uv_i = prim['attributes']['TEXCOORD_0']
    off, cnt = acc_offset(j, binc, uv_i)
    vals = list(struct.unpack_from(f'<{cnt * 2}f', binc, off))

    im_bv = None
    tex_i = prim_mat_texture(j, prim)
    im = j['images'][j['textures'][tex_i]['source']]
    im_bv = j['bufferViews'][im['bufferView']]
    blob = bytes(binc[im_bv['byteOffset']:
                      im_bv['byteOffset'] + im_bv['byteLength']])
    atlas = Image.open(io.BytesIO(blob)).convert('RGB')
    px = atlas.load()
    cs = 1.0 / 8.0

    def cell_mean(cu, cv):
        tot = [0, 0, 0]
        x0, y0 = int(cu * 512), int(cv * 512)
        for yy in range(y0, y0 + 64, 4):
            for xx in range(x0, x0 + 64, 4):
                p = px[xx, yy]
                tot[0] += p[0]; tot[1] += p[1]; tot[2] += p[2]
        return tuple(t // 256 for t in tot)

    src_mean = cell_mean(0.0, 0.0)
    if sum(src_mean) > 90:
        print('rx7fd: celda (0,0) ya no es negra, sin cambios')
        return
    dst_mean = cell_mean(0.25, 0.0)
    pos_i = prim['attributes']['POSITION']
    poff, pn = acc_offset(j, binc, pos_i)
    pv = struct.unpack_from(f'<{pn * 3}f', binc, poff)
    xs = pv[0::3]; zs = pv[2::3]
    xmin, xmax, zmin, zmax = min(xs), max(xs), min(zs), max(zs)
    changed = 0
    for k in range(cnt):
        u, v = vals[2 * k], vals[2 * k + 1]
        if u < cs and v < cs:
            fx = (pv[3 * k] - xmin) / (xmax - xmin)
            fz = (pv[3 * k + 2] - zmin) / (zmax - zmin)
            vals[2 * k] = 0.252 + 0.118 * fx
            vals[2 * k + 1] = 0.004 + 0.118 * fz
            changed += 1
    struct.pack_into(f'<{cnt * 2}f', binc, off, *vals)

    paint = Image.new('RGB', (128, 128), dst_mean)
    ppx = paint.load()
    for yy in range(128):
        for xx in range(128):
            g = ((xx * 7 + yy * 13) % 17) - 8
            ppx[xx, yy] = tuple(max(0, min(255, ch + g)) for ch in dst_mean)
    buf = io.BytesIO()
    paint.save(buf, 'PNG', optimize=True)
    vi = add_view(binc, buf.getvalue())
    j['images'].append({'bufferView': vi, 'mimeType': 'image/png'})
    j['textures'].append({'source': len(j['images']) - 1, 'sampler': 0})
    mat = j['materials'][prim['material']]
    mat.setdefault('pbrMetallicRoughness', {})[
        'baseColorTexture'] = {'index': len(j['textures']) - 1}

    write_glb(path, j, binc)
    print(f'rx7fd: {changed} UVs fuera de la celda negra; textura '
          f'repintada {dst_mean}')


def prim_mat_texture(j, prim):
    mat = j['materials'][prim['material']]
    return mat['pbrMetallicRoughness']['baseColorTexture']['index']


if __name__ == '__main__':
    ids = sys.argv[1:] or ['sr_fn', 'sr_s8', 'sr_mo', 'sr_hr']
    fix_wrapped(ids)
    fix_rx7fd()
