"""Re-UV completo del body de r32 (backlog #3, residual).

r32: 62% de los verts del body pinta una sola celda del atlas cuya region
real son ventanas/sombras (media ~33), por lo que repintar la celda
en sitio destruiria detalle util y un remapeo ciego fue revertido. Fix:
atlas NUEVO de pintura anexado al GLB (gradiente por altura, oscurecido
en extremos de carroceria, costuras horizontales tenues, ruido sutil) y
UVs del body reescritas a una proyeccion plana largo*altura. La textura
original queda intacta y el material body apunta al atlas nuevo.

Uso: python3 tools/cars/refix_r32.py
"""
import io
import struct
import sys

from PIL import Image

sys.path.insert(0, 'tools/cars')
import patch_glb  # noqa: E402
from patch_glb import read_glb, write_glb  # noqa: E402

SIZE = 512
BASE = (70, 74, 82)


def build_paint():
    img = Image.new('RGB', (SIZE, SIZE))
    px = img.load()
    rng = 12345
    for yy in range(SIZE):
        for xx in range(SIZE):
            fx = xx / (SIZE - 1.0)
            fy = yy / (SIZE - 1.0)
            rng = (1103515245 * rng + 12345) & 0x7FFFFFFF
            noise = ((rng >> 16) % 21) - 10
            vert = 1.0 - 0.30 * fy
            edge = 1.0 - 0.22 * (abs(fx - 0.5) * 2.0) ** 2.2
            seam = 0.90 if abs(fy - 0.30) < 0.010 or \
                abs(fy - 0.62) < 0.010 else 1.0
            g = vert * edge * seam
            px[xx, yy] = tuple(
                max(0, min(255, int(b * g) + noise)) for b in BASE)
    buf = io.BytesIO()
    img.save(buf, 'PNG', optimize=True)
    return buf.getvalue()


def main():
    path = 'assets/cars/r32.glb'
    j, binc = read_glb(path)
    prim = None
    for m in j['meshes']:
        for p in m['primitives']:
            if 'TEXCOORD_0' in p['attributes'] and \
                    'POSITION' in p['attributes']:
                n = j['accessors'][p['attributes']['POSITION']]['count']
                if prim is None or n > prim[0]:
                    prim = (n, p)
    n, prim = prim
    uv_i = prim['attributes']['TEXCOORD_0']
    a = j['accessors'][uv_i]
    bv = j['bufferViews'][a['bufferView']]
    users = [x for x in j['accessors'] if x.get('bufferView') == a['bufferView']]
    if len(users) != 1:
        print(f'r32: bufferView de UVs compartido por {len(users)} accessors, abort')
        return

    pa = j['accessors'][prim['attributes']['POSITION']]
    pbv = j['bufferViews'][pa['bufferView']]
    poff = pbv.get('byteOffset', 0) + pa.get('byteOffset', 0)
    stride = pbv.get('byteStride', 12)
    pos = []
    for i in range(n):
        pos.append(struct.unpack_from('<3f', binc, poff + i * stride))
    ys = [p[1] for p in pos]
    zs = [p[2] for p in pos]
    y0, y1 = min(ys), max(ys)
    z0, z1 = min(zs), max(zs)
    dy = max(1e-6, y1 - y0)
    dz = max(1e-6, z1 - z0)

    uvs = bytearray(8 * n)
    for i, p in enumerate(pos):
        u = (p[2] - z0) / dz
        v = (y1 - p[1]) / dy
        struct.pack_into('<2f', uvs, 8 * i, u, v)

    a['min'] = [0.0, 0.0]
    a['max'] = [1.0, 1.0]
    struct.pack_into(f'<{2 * n}f', binc,
                     bv.get('byteOffset', 0) + a.get('byteOffset', 0),
                     *[x for uv in struct.iter_unpack('<2f', bytes(uvs))
                       for x in uv])

    patch_glb.j_views = j['bufferViews']
    patch_glb.j_accs = j['accessors']
    vi = patch_glb.add_view(binc, build_paint())
    j['images'].append({'bufferView': vi, 'mimeType': 'image/png'})
    j['textures'].append({'source': len(j['images']) - 1, 'sampler': 0})
    j['materials'][prim['material']].setdefault('pbrMetallicRoughness', {})[
        'baseColorTexture'] = {'index': len(j['textures']) - 1}
    write_glb(path, j, binc)
    print(f'r32: body re-UV ({n} verts, y {y0:.2f}..{y1:.2f}, '
          f'z {z0:.2f}..{z1:.2f}) + atlas de pintura anexado')


if __name__ == '__main__':
    main()
