#!/usr/bin/env python3
"""
Extrae la centerline de una pista TORCS directamente del .acc original.

trackgen escribe la calzada principal como strips de quads (objetos
'TKMN<id>' o, en su defecto, strips con textura de asfalto y ancho de
calzada). Los vertices van en pares a ambos lados del ancho, asi que el
punto medio de cada par es una seccion de la centerline. Los strips se
encadenan por secciones compartidas y forman un ciclo ordenado en el
mismo marco de coordenadas que el GLB (verificado: vertices identicos).

Genera assets/tracks/<pista>.route ('<n> <cerrado>' + 'x y z' por punto)
e imprime el spawn sugerido (s=0, yaw del tangente) para track_model.c.

Uso: route_extract.py <pista.acc> <pista.glb> [sx,sz,yaw]
"""
import math
import os
import re
import struct
import sys

import numpy as np

OUT_STEP = 5.0
ROAD_TEX = re.compile(r'road|asphalt|tarmac|street|concrete-pit|line2',
                      re.IGNORECASE)
TKMN = re.compile(r'^TKMN\d+$')


def parse_acc_strips(acc_path):
    txt = open(acc_path, encoding='utf-8', errors='replace').read()
    strips = []
    for m in re.finditer(
            r'OBJECT poly\nname "([^"]+)"\n((?:[^\n]*\n)*?)numvert (\d+)\n'
            r'((?:[-\d.eE+ ]+\n)+)', txt):
        name, hdr, nv, body = m.group(1), m.group(2), int(m.group(3)), m.group(4)
        if nv < 4 or nv % 2:
            continue
        vs = []
        for l in body.strip().split('\n')[:nv]:
            p = l.split()
            if len(p) >= 3:
                try:
                    vs.append((float(p[0]), float(p[1]), float(p[2])))
                except ValueError:
                    vs = []
                    break
        if len(vs) != nv:
            continue
        tm = re.search(r'texture "([^"]+)"', hdr)
        tex = tm.group(1) if tm else ''
        pts = [tuple(np.mean(vs[i:i + 2], axis=0)) for i in range(0, nv, 2)]
        w = float(np.median([math.hypot(vs[i][0] - vs[i + 1][0],
                                        vs[i][2] - vs[i + 1][2])
                             for i in range(0, nv, 2)]))
        strips.append({'name': name, 'tex': tex, 'pts': pts, 'w': w})
    return strips


def select_main_strips(strips):
    tkmn = [s for s in strips if TKMN.match(s['name'])]
    if len(tkmn) >= 20:
        return tkmn, 'TKMN'
    cand = [s for s in strips if 5.0 <= s['w'] <= 30.0 and ROAD_TEX.search(s['tex'])]
    return cand, 'textura'


def chain(strips, jump=25.0):
    """Encadena strips por secciones compartidas (<0.5 m), recorriendo cada
    componente de extremo a extremo y saltando huecos entre componentes
    (costuras de hasta ~25 m). Devuelve (orden de strips, sin usar)."""
    cell = 0.5
    nodes = {}

    def node_of(p):
        for k in nodes:
            q = nodes[k]
            if abs(q[0] - p[0]) < 0.5 and abs(q[2] - p[2]) < 0.5 \
                    and abs(q[1] - p[1]) < 1.0:
                return k
        key = (int(p[0] // cell), int(p[2] // cell), len(nodes))
        nodes[key] = tuple(p)
        return key

    edges = []
    for si, s in enumerate(strips):
        a = node_of(s['pts'][0])
        b = node_of(s['pts'][-1])
        edges.append((si, a, b))
    by_node = {}
    for e in edges:
        by_node.setdefault(e[1], []).append(e)
        by_node.setdefault(e[2], []).append(e)

    def strip_dir_at(e, node):
        si, a, b = e
        pts = strips[si]['pts']
        if len(pts) < 2:
            return np.array([1.0, 0.0])
        if a == node:
            d = np.array(pts[1][:2]) - np.array(pts[0][:2])
        else:
            d = np.array(pts[-2][:2]) - np.array(pts[-1][:2])
        n = math.hypot(*d)
        return d / n if n > 1e-9 else np.array([1.0, 0.0])

    def walk(si, side, used, order):
        """Recorre desde el extremo 'side' del strip si; devuelve ultimo punto."""
        cur = edges[si]
        enter = cur[1] if side == 0 else cur[2]
        first = True
        while True:
            s, a, b = cur
            if s in used:
                return
            used.add(s)
            exit_node = b if a == enter else a
            order.append((s, 0 if exit_node == a else 1))
            inc = strip_dir_at(cur, exit_node)
            nxt = None
            best_dot = -2.0
            for e in by_node.get(exit_node, ()):
                if e[0] == s or e[0] in used:
                    continue
                dot = float(np.dot(inc, strip_dir_at(e, exit_node)))
                if dot > best_dot:
                    best_dot = dot
                    nxt = e
            if nxt is None:
                return
            enter = exit_node
            cur = nxt
            first = False

    comp_of = {}
    comp_sizes = {}

    def comp(si):
        if si not in comp_of:
            stack = [si]
            group = []
            comp_of[si] = si
            while stack:
                x = stack.pop()
                group.append(x)
                s, a, b = edges[x]
                for e in by_node.get(a, ()) + by_node.get(b, ()):
                    if e[0] not in comp_of:
                        comp_of[e[0]] = si
                        stack.append(e[0])
            comp_sizes[si] = len(group)
        return comp_of[si]

    for si in range(len(strips)):
        comp(si)
    deg = {}
    for _, a, b in edges:
        deg[a] = deg.get(a, 0) + 1
        deg[b] = deg.get(b, 0) + 1
    endpoints = {}
    for si in range(len(strips)):
        endpoints[si] = (strips[si]['pts'][0], strips[si]['pts'][-1])

    total = len(strips)
    roots = sorted(comp_sizes, key=lambda k: -comp_sizes[k])
    taken = {roots[0]}
    changed = True
    while changed:
        changed = False
        for root in roots[1:]:
            if root in taken:
                continue
            for si in range(len(strips)):
                if comp_of[si] != root:
                    continue
                pa = endpoints[si][0]
                pb = endpoints[si][1]
                for tsi in range(len(strips)):
                    if comp_of[tsi] not in taken:
                        continue
                    qa = endpoints[tsi][0]
                    qb = endpoints[tsi][1]
                    for p in (pa, pb):
                        for q in (qa, qb):
                            d = math.hypot(p[0] - q[0], p[2] - q[2])
                            if d <= jump:
                                taken.add(root)
                                changed = True
                                break
                        if root in taken:
                            break
                    if root in taken:
                        break
                if root in taken:
                    break

    used = set()
    order = []
    cur_point = None
    while len(used) < sum(comp_sizes[r] for r in taken):
        si = side = None
        if cur_point is None:
            cand = [s for s in range(len(strips))
                    if s not in used and comp_of[s] in taken]
            leaf = next((s for s in cand
                         if deg[edges[s][1]] == 1 or deg[edges[s][2]] == 1),
                        cand[0] if cand else None)
            if leaf is None:
                break
            si = leaf
            side = 0 if deg[edges[leaf][1]] == 1 else 1
        else:
            best = None
            for s in range(len(strips)):
                if s in used or comp_of[s] not in taken:
                    continue
                for w, p in ((0, strips[s]['pts'][0]), (1, strips[s]['pts'][-1])):
                    d = math.hypot(p[0] - cur_point[0], p[2] - cur_point[1])
                    if d <= jump and (best is None or d < best[0]):
                        best = (d, s, w)
            if best is None:
                break
            si, side = best[1], best[2]
        before = len(used)
        walk(si, side, used, order)
        if len(used) == before:
            break
        last_si, last_side = order[-1]
        p = strips[last_si]['pts'][-1 if last_side == 1 else 0]
        cur_point = (p[0], p[2])
    return order, len(strips) - len(used)


def strip_points(strips, cyc):
    pts = []
    for si, exit_side in cyc:
        s = strips[si]
        pp = s['pts'] if exit_side == 1 else s['pts'][::-1]
        if pts:
            pp = pp[1:]
        pts.extend(pp)
    return pts


def resample3(pts, step):
    p = np.array([(q[0], q[2]) for q in pts])
    y = np.array([q[1] for q in pts])
    seg = np.hypot(*np.diff(p, axis=0).T)
    s = np.concatenate([[0.0], np.cumsum(seg)])
    total = float(s[-1])
    n = max(2, int(total / step))
    st = np.linspace(0, total, n, endpoint=False)
    out = np.empty((n, 2))
    for k in range(2):
        out[:, k] = np.interp(st, s, p[:, k])
    oy = np.interp(st, s, y)
    return out, oy, st, total


def load_glb(path):
    d = open(path, 'rb').read()
    jlen, = struct.unpack('<I', d[12:16])
    import json
    j = json.loads(d[20:20 + jlen])
    blen, = struct.unpack('<I', d[20 + jlen:24 + jlen])
    blob = d[28 + jlen:28 + jlen + blen]
    return j, blob


def acc_read(blob, j, ai):
    a = j['accessors'][ai]
    v = j['bufferViews'][a['bufferView']]
    off = v.get('byteOffset', 0) + a.get('byteOffset', 0)
    n = a['count']
    ncomp = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
    fmt = {5126: 'f', 5123: 'H', 5125: 'I'}[a['componentType']]
    return struct.unpack_from('<%d%s' % (n * ncomp, fmt), blob, off)


def point_on_tri(px, pz, tri):
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = tri
    if px < min(ax, bx, cx) or px > max(ax, bx, cx):
        return None
    if pz < min(az, bz, cz) or pz > max(az, bz, cz):
        return None
    den = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz)
    if abs(den) < 1e-9:
        return None
    w1 = ((bz - cz) * (px - cx) + (cx - bx) * (pz - cz)) / den
    w2 = ((cz - az) * (px - cx) + (ax - bx) * (pz - cz)) / den
    w3 = 1.0 - w1 - w2
    if w1 >= -1e-6 and w2 >= -1e-6 and w3 >= -1e-6:
        return ay * w1 + by * w2 + cy * w3
    return None


def load_road_tris(glb_path):
    j, blob = load_glb(glb_path)
    tris = []
    for node in j['nodes']:
        if not node.get('name', '').startswith('road_'):
            continue
        for prim in j['meshes'][node['mesh']]['primitives']:
            pos = acc_read(blob, j, prim['attributes']['POSITION'])
            idx = acc_read(blob, j, prim['indices'])
            for k in range(0, len(idx), 3):
                tris.append((pos[idx[k] * 3:idx[k] * 3 + 3],
                             pos[idx[k + 1] * 3:idx[k + 1] * 3 + 3],
                             pos[idx[k + 2] * 3:idx[k + 2] * 3 + 3]))
    return tris


def load_rail_segs(glb_path):
    """Segmentos 2D de las mallas rail_* del GLB con su rango vertical."""
    j, blob = load_glb(glb_path)
    segs = []
    for node in j['nodes']:
        if not node.get('name', '').startswith('rail_'):
            continue
        for prim in j['meshes'][node['mesh']]['primitives']:
            pos = acc_read(blob, j, prim['attributes']['POSITION'])
            idx = acc_read(blob, j, prim['indices'])
            for k in range(0, len(idx), 3):
                a = pos[idx[k] * 3:idx[k] * 3 + 3]
                b = pos[idx[k + 1] * 3:idx[k + 1] * 3 + 3]
                c = pos[idx[k + 2] * 3:idx[k + 2] * 3 + 3]
                for p, q in ((a, b), (b, c), (c, a)):
                    segs.append((p[0], p[2], q[0], q[2],
                                 min(p[1], q[1]), max(p[1], q[1])))
    return segs


def seg_dist_lat(px, pz, s):
    x1, z1, x2, z2 = s[0], s[1], s[2], s[3]
    dx, dz = x2 - x1, z2 - z1
    L2 = dx * dx + dz * dz
    t = 0.0 if L2 < 1e-9 else max(0.0, min(1.0, ((px - x1) * dx + (pz - z1) * dz) / L2))
    qx, qz = x1 + t * dx, z1 + t * dz
    return math.hypot(px - qx, pz - qz)


def nearest_walls(px, pz, py, tx, tz, rail_segs, search=22.0):
    """Distancia al muro mas cercano a cada lado de la tangente (side>0 = +n)."""
    bestP = bestN = None
    for s in rail_segs:
        if s[5] < py - 2.5 or s[4] > py + 1.5:
            continue
        d = seg_dist_lat(px, pz, s)
        if d > search:
            continue
        mx = (s[0] + s[2]) / 2.0 - px
        mz = (s[1] + s[3]) / 2.0 - pz
        side = tx * mz - tz * mx
        if side > 0 and (bestP is None or d < bestP):
            bestP = d
        elif side < 0 and (bestN is None or d < bestN):
            bestN = d
    return bestP, bestN


def recenter_walls(rpts, ry, rail_segs, target=3.0, max_push=4.0, search=22.0):
    """En zonas anchas (recta de boxes) el punto medio de los strips TKMN
    roza los muros del pit. Si hay muro a ambos lados se recoloca al punto
    medio; si solo hay muro a un lado se aleja de el hasta target.
    El campo de desplazamientos se suaviza (laplaciano) para que la ruta
    corregida no presente kinks, y se re-verifica la holgura final."""
    n = len(rpts)
    disp = [(0.0, 0.0)] * n
    accepted = 0
    for i in range(n):
        px, pz = float(rpts[i][0]), float(rpts[i][1])
        py = float(ry[i])
        t = rpts[(i + 1) % n] - rpts[(i - 1) % n]
        ln = math.hypot(t[0], t[1])
        if ln < 1e-6:
            continue
        tx, tz = t[0] / ln, t[1] / ln
        nx, nz = -tz, tx
        dP, dN = nearest_walls(px, pz, py, tx, tz, rail_segs, search)
        delta = None
        if dP is not None and dN is not None:
            if min(dP, dN) < target + 0.5:
                delta = (dP - dN) / 2.0
        elif dP is not None and dP < target + 0.5:
            delta = target - dP
        elif dN is not None and dN < target + 0.5:
            delta = -(target - dN)
        if delta is None or abs(delta) < 0.2:
            continue
        if delta > max_push:
            delta = max_push
        elif delta < -max_push:
            delta = -max_push
        qx, qz = px + delta * nx, pz + delta * nz
        qP, qN = nearest_walls(qx, qz, py, tx, tz, rail_segs, search)
        clear = min(qP if qP is not None else 1e9,
                    qN if qN is not None else 1e9)
        if clear < 2.0:
            continue
        disp[i] = (delta * nx, delta * nz)
        accepted += 1
    for _ in range(6):
        nxt = list(disp)
        for i in range(n):
            a, b, c = disp[(i - 1) % n], disp[i], disp[(i + 1) % n]
            nxt[i] = (b[0] + 0.35 * (a[0] + c[0] - 2.0 * b[0]),
                      b[1] + 0.35 * (a[1] + c[1] - 2.0 * b[1]))
        disp = nxt
    out = []
    mask = [False] * n
    for i in range(n):
        px, pz = float(rpts[i][0]), float(rpts[i][1])
        dx, dz = disp[i]
        qx, qz = px + dx, pz + dz
        if abs(dx) + abs(dz) < 0.05:
            out.append((px, pz))
            continue
        py = float(ry[i])
        t = rpts[(i + 1) % n] - rpts[(i - 1) % n]
        ln = math.hypot(t[0], t[1])
        tx, tz = (t[0] / ln, t[1] / ln) if ln > 1e-6 else (1.0, 0.0)
        qP, qN = nearest_walls(qx, qz, py, tx, tz, rail_segs, search)
        clear = min(qP if qP is not None else 1e9,
                    qN if qN is not None else 1e9)
        if clear < 1.0:
            out.append((px, pz))
            continue
        if clear < 1.5:
            qx, qz = px + dx * 0.5, pz + dz * 0.5
            mask[i] = True
            out.append((qx, qz))
            continue
        mask[i] = True
        out.append((qx, qz))
    return out, mask


class RoadIndex:
    def __init__(self, tris):
        self.tris = tris
        self.grid = {}
        for t in tris:
            minx = min(t[0][0], t[1][0], t[2][0])
            maxx = max(t[0][0], t[1][0], t[2][0])
            minz = min(t[0][2], t[1][2], t[2][2])
            maxz = max(t[0][2], t[1][2], t[2][2])
            for gx in range(int(minx // 20), int(maxx // 20) + 1):
                for gz in range(int(minz // 20), int(maxz // 20) + 1):
                    self.grid.setdefault((gx, gz), []).append(t)

    def height_at(self, px, pz):
        gx, gz = int(px // 20), int(pz // 20)
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for t in self.grid.get((gx + dx, gz + dz), ()):
                    h = point_on_tri(px, pz, t)
                    if h is not None:
                        return h
        return None


def main():
    acc = sys.argv[1]
    glb = sys.argv[2]
    anchor = None
    if len(sys.argv) > 3:
        sx, sz, syaw = (float(v) for v in sys.argv[3].split(','))
        anchor = (sx, sz, syaw)
    name = os.path.basename(acc).rsplit('.', 1)[0]

    strips = parse_acc_strips(acc)
    main_strips, how = select_main_strips(strips)
    cyc, unused = chain(main_strips)
    if cyc is None:
        raise SystemExit(name + ': no se pudo encadenar')
    pts = strip_points(main_strips, cyc)
    closure = math.hypot(pts[-1][0] - pts[0][0], pts[-1][2] - pts[0][2])

    rpts, ry, st, total = resample3(pts, OUT_STEP)

    road_idx = RoadIndex(load_road_tris(glb))
    rail_segs = load_rail_segs(glb)
    rpts_c, mask = recenter_walls(rpts, ry, rail_segs)
    moved = sum(mask)
    if moved:
        rpts_c = np.asarray(rpts_c)
        for i in range(len(rpts)):
            if (abs(rpts_c[i, 0] - rpts[i, 0]) > 1e-6
                    or abs(rpts_c[i, 1] - rpts[i, 1]) > 1e-6):
                h = road_idx.height_at(rpts_c[i, 0], rpts_c[i, 1])
                if h is not None:
                    ry[i] = h
        rpts = rpts_c

    if anchor is not None:
        sx, sz, syaw = anchor
        d = np.hypot(rpts[:, 0] - sx, rpts[:, 1] - sz)
        i0 = int(d.argmin())
        rpts = np.roll(rpts, -i0, axis=0)
        ry = np.roll(ry, -i0)
        tang = rpts[min(1, len(rpts) - 1)] - rpts[0]
        n = math.hypot(*tang)
        fx, fz = tang / n
        yaw = math.degrees(math.atan2(-fx, -fz)) % 360.0
        flip = abs((yaw - syaw + 180) % 360 - 180) > 90
        if flip:
            rpts = np.roll(rpts[::-1], 1, axis=0)
            ry = np.roll(ry[::-1], 1)
            tang = rpts[min(1, len(rpts) - 1)] - rpts[0]
            n = math.hypot(*tang)
            fx, fz = tang / n
            yaw = math.degrees(math.atan2(-fx, -fz)) % 360.0

    off = [road_idx.height_at(px, pz) is None for px, pz in rpts]
    noff = sum(off)

    out = os.path.join('assets', 'tracks', name + '.route')
    with open(out, 'w') as f:
        f.write('%d 1\n' % len(rpts))
        for (px, pz), yy in zip(rpts, ry):
            f.write('%.2f %.2f %.2f\n' % (px, yy, pz))

    tang = rpts[1] - rpts[0]
    n = math.hypot(*tang)
    fx, fz = tang / n
    yaw = math.degrees(math.atan2(-fx, -fz)) % 360.0
    print('%s [%s]: strips=%d sinusar=%d pts=%d len=%.0fm cierre=%.2fm '
          'fuera_asfalto=%d/%d movidos=%d spawn=(%.1f, %.1f) yaw=%.1f'
          % (name, how, len(main_strips), unused, len(rpts), total, closure,
             noff, len(rpts), moved, rpts[0][0], rpts[0][1], yaw))


if __name__ == '__main__':
    main()
