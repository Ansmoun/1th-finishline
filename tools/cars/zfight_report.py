"""Detector de Z-fighting entre piezas de los GLB de assets/cars.

Un par de triangulos de PIEZAS DISTINTAS que son casi coplanarios y se
solapan en el plano produce parpadeo (Z-fighting) en el renderizador.
Casos tipicos: geometria duplicada entre meshes, interior de doble cara
pegado al body, molduras coplanares con la carroceria.

Metodo (determinista, sin render):
 - Pasada 1: hash de 3 vertices redondeados a 2 mm => duplicados exactos.
 - Pasada 2: hash espacial (celda 6 cm + octante de normal); pares de
   piezas distintas con normales alineadas (dot>0.995), offset de plano
   <4 mm, vertices a <4 mm del plano del otro y solape de bbox 2D.
Salida: por coche, pares de piezas con conteos (DUP exactos, ZF coplanares).

Uso: python3 tools/cars/zfight_report.py [glb...]
"""
import struct, json, sys, os
from collections import defaultdict


def parse_glb(path):
    d = open(path, 'rb').read()
    clen, _ = struct.unpack_from('<II', d, 12)
    j = json.loads(d[20:20 + clen])
    hlen = struct.unpack_from('<I', d, 20 + clen)[0]
    return j, d[20 + clen + 8:20 + clen + 8 + hlen]


def acc(j, binc, idx):
    a = j['accessors'][idx]
    bv = j['bufferViews'][a['bufferView']]
    off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    n = a['count']
    comp = {'VEC3': 3, 'VEC2': 2, 'SCALAR': 1}[a['type']]
    ct = a.get('componentType', 5126)
    fmt = {5120: 'b', 5121: 'B', 5122: 'h', 5123: 'H', 5125: 'I',
           5126: 'f'}[ct]
    sz = struct.calcsize('<' + fmt)
    off += off % sz if sz > 1 else 0
    vals = struct.unpack_from('<' + fmt * n * comp, binc, off)
    if comp == 1:
        return [int(v) for v in vals]
    return [tuple(vals[i * comp:(i + 1) * comp]) for i in range(n)]


def node_transform(j, ni):
    """Matriz 4x4 column-major TRS del nodo o identidad."""
    n = j['nodes'][ni]
    if 'matrix' in n:
        return tuple(n['matrix'])
    import math
    t = n.get('translation', (0.0, 0.0, 0.0))
    s = n.get('scale', (1.0, 1.0, 1.0))
    q = n.get('rotation', (0.0, 0.0, 0.0, 1.0))
    x, y, z, w = q
    r = [
        [1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)],
        [2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)],
        [2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)],
    ]
    # r[c][fila] = R[fila][col]; column-major: m[col*4+fila] = R[fila][col]
    return (r[0][0] * s[0], r[0][1] * s[0], r[0][2] * s[0], 0.0,
            r[1][0] * s[1], r[1][1] * s[1], r[1][2] * s[1], 0.0,
            r[2][0] * s[2], r[2][1] * s[2], r[2][2] * s[2], 0.0,
            t[0], t[1], t[2], 1.0)


def xform(p, m):
    if m is None:
        return p
    x, y, z = p
    # column-major: m[0..3] primera columna
    return (m[0] * x + m[4] * y + m[8] * z + m[12],
            m[1] * x + m[5] * y + m[9] * z + m[13],
            m[2] * x + m[6] * y + m[10] * z + m[14])


def analyze(path):
    j, binc = parse_glb(path)
    # nombre de pieza por nodo (solo nodos con mesh)
    scene = j['scenes'][j.get('scene', 0)]
    tris = []  # (partname, v0, v1, v2)
    for ni in scene['nodes']:
        n = j['nodes'][ni]
        if 'mesh' not in n:
            continue
        pname = n.get('name', f'mesh{n["mesh"]}')
        m = node_transform(j, ni)
        mesh = j['meshes'][n['mesh']]
        for prim in mesh['primitives']:
            pos = acc(j, binc, prim['attributes']['POSITION'])
            idx = acc(j, binc, prim['indices'])
            for t in range(0, len(idx) - 2, 3):
                a, b, c = (xform(pos[idx[t]], m), xform(pos[idx[t + 1]], m),
                           xform(pos[idx[t + 2]], m))
                tris.append((pname, a, b, c))

    def key(p):
        return (round(p[0] / 0.002), round(p[1] / 0.002), round(p[2] / 0.002))

    seen = {}
    dups = defaultdict(int)  # (partA, partB) -> count
    for pname, a, b, c in tris:
        k = tuple(sorted((key(a), key(b), key(c))))
        if k in seen and seen[k][0] != pname:
            pa, pb = seen[k][0], pname
            if pa > pb:
                pa, pb = pb, pa
            dups[(pa, pb)] += 1
        elif k not in seen:
            seen[k] = (pname,)

    total_dups = sum(dups.values())

    # Pasada 2: coplanares casi-solapados entre piezas distintas (Z-fighting
    # real sin duplicacion exacta). Hash espacial por celda de 6 cm + octante
    # de normal para comparar solo vecinos.
    CELL = 0.06

    def cellkey(p, nrm):
        return (round(p[0] / CELL), round(p[1] / CELL), round(p[2] / CELL),
                round(nrm[0] / 0.5), round(nrm[1] / 0.5), round(nrm[2] / 0.5))

    buckets = defaultdict(list)
    for i, (pname, a, b, c) in enumerate(tris):
        ux, uy, uz = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
        vx, vy, vz = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
        nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
        ln = (nx * nx + ny * ny + nz * nz) ** 0.5
        if ln < 1e-9:
            continue
        nrm = (nx / ln, ny / ln, nz / ln)
        ctr = ((a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3,
               (a[2] + b[2] + c[2]) / 3)
        buckets[cellkey(ctr, nrm)].append((i, pname, nrm, a, b, c))

    suspects = defaultdict(int)
    seen_pairs = set()
    for ck, lst in buckets.items():
        for x in range(len(lst)):
            for y in range(x + 1, len(lst)):
                i, pa, n1, a1, b1, c1 = lst[x]
                j, pb, n2, a2, b2, c2 = lst[y]
                if pa == pb or i >= j:
                    continue
                if pa > pb:
                    pa, pb = pb, pa
                pk = (pa, pb, i, j)
                if pk in seen_pairs:
                    continue
                seen_pairs.add(pk)
                dot = (n1[0] * n2[0] + n1[1] * n2[1] + n1[2] * n2[2])
                if dot < 0.995:
                    continue
                # offset del plano por el origen: d = n . a
                d1 = n1[0] * a1[0] + n1[1] * a1[1] + n1[2] * a1[2]
                d2 = n2[0] * a2[0] + n2[1] * a2[1] + n2[2] * a2[2]
                if abs(d1 - d2) > 0.004:
                    continue
                # distancia del vertice de A al plano de B < 4 mm => coplanares
                dmax = 0.0
                for v in (a1, b1, c1):
                    dv = abs(n2[0] * v[0] + n2[1] * v[1] + n2[2] * v[2] - d2)
                    dmax = max(dmax, dv)
                if dmax > 0.004:
                    continue
                # solape 2D: proyectar en el plano dominante de la normal
                ax_n = (abs(n1[0]), abs(n1[1]), abs(n1[2]))
                drop = max(range(3), key=lambda k: ax_n[k])
                keep = [k for k in range(3) if k != drop]
                pa1 = [(a1[keep[0]], a1[keep[1]]), (b1[keep[0]], b1[keep[1]]),
                       (c1[keep[0]], c1[keep[1]])]
                pa2 = [(a2[keep[0]], a2[keep[1]]), (b2[keep[0]], b2[keep[1]]),
                       (c2[keep[0]], c2[keep[1]])]
                bx1 = (min(p[0] for p in pa1), max(p[0] for p in pa1))
                by1 = (min(p[1] for p in pa1), max(p[1] for p in pa1))
                bx2 = (min(p[0] for p in pa2), max(p[0] for p in pa2))
                by2 = (min(p[1] for p in pa2), max(p[1] for p in pa2))
                ox = min(bx1[1], bx2[1]) - max(bx1[0], bx2[0])
                oy = min(by1[1], by2[1]) - max(by1[0], by2[0])
                if ox > 0.002 and oy > 0.002:
                    suspects[(pa, pb)] += 1

    total_susp = sum(suspects.values())
    print(f'{os.path.basename(path)}: tris={len(tris)} '
          f'duplicados_exactos={total_dups} coplanares_solapados={total_susp}')
    for (pa, pb), cnt in sorted(dups.items(), key=lambda x: -x[1])[:6]:
        print(f'    DUP {cnt:6d}  {pa}  <->  {pb}')
    for (pa, pb), cnt in sorted(suspects.items(), key=lambda x: -x[1])[:8]:
        print(f'    ZF  {cnt:6d}  {pa}  <->  {pb}')
    return total_dups + total_susp


if __name__ == '__main__':
    paths = sys.argv[1:]
    if not paths:
        paths = sorted('assets/cars/' + f for f in os.listdir('assets/cars')
                       if f.endswith('.glb'))
    bad = 0
    for p in paths:
        bad += analyze(p) > 0
    print(f'\ncoches con duplicados: {bad}')
