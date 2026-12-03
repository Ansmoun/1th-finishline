#!/usr/bin/env python3
"""
Extrae la centerline de una pista TORCS a partir de su XML de definicion
(section 'Track Segments': rectas con lg, curvas con radius/end radius/arc),
la integra en un marco canonico y la ajusta (ICP 2D) al marco del GLB.

El XML define el trazado de forma analitica y cerrada, asi que la ruta es
exacta y no depende de la fragmentacion del asfalto del GLB. La altura de
cada punto se muestrea de las mallas road_ del GLB.

Genera assets/tracks/<pista>.route (formato: '<n> <cerrado>' + 'x y z') e
imprime el spawn sugerido (s=0, yaw del tangente) para track_model.c.

Uso: route_from_xml.py <dir_pista> [<pista.glb>]
"""
import math
import os
import re
import struct
import sys

import numpy as np

CELL = 20.0
STEP = 2.0
OUT_STEP = 5.0


def parse_segments(xml_path):
    txt = open(xml_path, encoding='utf-8', errors='replace').read()
    txt = re.sub(r'&default-surfaces;|&default-objects;', '', txt)
    import xml.etree.ElementTree as ET
    root = ET.fromstring(txt)
    segs = root.find(".//section[@name='Track Segments']")
    out = []
    for s in segs.findall('section'):
        def num(name, default=None):
            a = s.find("attnum[@name='%s']" % name)
            return float(a.get('val')) if a is not None else default
        typ = s.find("attstr[@name='type']")
        d = {'name': s.get('name'), 'type': typ.get('val') if typ is not None else 'str'}
        d['lg'] = num('lg')
        d['radius'] = num('radius')
        d['rend'] = num('end radius', d['radius'])
        d['arc'] = num('arc')
        d['grade'] = num('grade', 0.0) or 0.0
        d['gtan'] = num('profil end tangent', d['grade'])
        d['zstart'] = num('z start')
        d['zend'] = num('z end')
        out.append(d)
    return out


def build_path(segs, width=15.0):
    """Replica el algoritmo de trackgen (src/modules/track/track4.cpp):
    cada segmento se subdivide en pasos, el radio interpola linealmente
    por paso con normalizacion de longitud para que el arco total sea
    exacto. La centerline arranca en (0, width/2) con rumbo +X."""
    pts = [(0.0, width / 2.0)]
    x, y = 0.0, width / 2.0
    h = 0.0
    for d in segs:
        if d['type'] == 'str':
            lg = d['lg']
            n = max(1, int(math.ceil(lg / STEP)))
            for i in range(n):
                dh = lg / n
                x += dh * math.cos(h)
                y += dh * math.sin(h)
                pts.append((x, y))
        else:
            r = d['radius']
            rend = d['rend']
            arc = math.radians(d['arc'])
            sign = -1.0 if d['type'] == 'rgt' else 1.0
            length = 0.5 * (r + rend) * abs(arc)
            n = max(2, int(math.ceil(length / STEP)))
            drad = (rend - r) / (n - 1) if (rend != r and n > 1) else 0.0
            if drad != 0.0:
                tmpang = 0.0
                tmpr = r
                for i in range(n):
                    tmpang += (length / n) / tmpr
                    tmpr += drad
                curlen = (length / n) * abs(arc) / tmpang
            else:
                curlen = length / n
            for i in range(n):
                darc = curlen / r
                if sign > 0:
                    x += r * (math.sin(h + darc) - math.sin(h))
                    y -= r * (math.cos(h + darc) - math.cos(h))
                else:
                    x += r * (math.sin(h) - math.sin(h - darc))
                    y += r * (math.cos(h - darc) - math.cos(h))
                h += sign * darc
                r += drad
                pts.append((x, y))
    p = np.array(pts)
    closure = math.hypot(*(p[-1] - p[0]))
    return p, None, closure


def load_glb(path):
    d = open(path, 'rb').read()
    jlen, = struct.unpack('<I', d[12:16])
    j = json_loads(d[20:20 + jlen])
    blen, = struct.unpack('<I', d[20 + jlen:24 + jlen])
    blob = d[28 + jlen:28 + jlen + blen]
    return j, blob


def json_loads(b):
    import json
    return json.loads(b)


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


def load_road(glb_path):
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
    if not tris:
        raise SystemExit('sin mallas road_ en ' + glb_path)
    return tris


class RoadIndex:
    def __init__(self, tris):
        self.tris = tris
        self.cents = np.array([[(a[0] + b[0] + c[0]) / 3.0,
                                (a[2] + b[2] + c[2]) / 3.0] for a, b, c in tris])
        self.grid = {}
        for i, (cx, cz) in enumerate(self.cents):
            self.grid.setdefault((int(cx // CELL), int(cz // CELL)), []).append(i)

    def neigh(self, q, radius_cells):
        gx, gz = int(q[0] // CELL), int(q[1] // CELL)
        out = []
        for dx in range(-radius_cells, radius_cells + 1):
            for dz in range(-radius_cells, radius_cells + 1):
                out.extend(self.grid.get((gx + dx, gz + dz), ()))
        return out

    def nearest_dist(self, p):
        best = 1e9
        for r in (1, 2, 4, 8, 16):
            idx = self.neigh(p, r)
            if not idx:
                continue
            q = self.cents[idx]
            dd = ((q - p) ** 2).sum(axis=1)
            m = dd.min()
            if m < best:
                best = m
            if best < (CELL * r) ** 2:
                break
        return math.sqrt(best)

    def height_at(self, px, pz, fallback=None):
        gx, gz = int(px // CELL), int(pz // CELL)
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for t in self.grid.get((gx + dx, gz + dz), ()):
                    tri = self.tris[t]
                    h = point_on_tri(px, pz, tri)
                    if h is not None:
                        return h
        if fallback is not None:
            idx = self.neigh((px, pz), 2)
            if idx:
                q = self.cents[idx]
                j = int(((q - np.array([px, pz])) ** 2).sum(axis=1).argmin())
                return self.tris[j][0][1]
        return fallback


def kabsch2d(P, Q):
    pc = P.mean(axis=0)
    qc = Q.mean(axis=0)
    H = (P - pc).T @ (Q - qc)
    U, S, Vt = np.linalg.svd(H)
    d = np.sign(np.linalg.det(Vt.T @ U.T))
    D = np.diag([1.0, d])
    R = Vt.T @ D @ U.T
    t = qc - R @ pc
    return R, t


SEED_CELL = 10.0


def rot2(th):
    c, s = math.cos(th), math.sin(th)
    return np.array([[c, -s], [s, c]])


def hit_frac(pt, occ):
    hit = 0
    n = 0
    for px, pz in pt[::4]:
        gx, gz = int(px // SEED_CELL), int(pz // SEED_CELL)
        n += 1
        if any((gx + a, gz + b) in occ for a in (-1, 0, 1) for b in (-1, 0, 1)):
            hit += 1
    return hit / max(1, n)


def tangents(p):
    t = np.zeros_like(p)
    t[1:-1] = p[2:] - p[:-2]
    t[0] = p[1] - p[0]
    t[-1] = p[-1] - p[-2]
    return _unit(t)


def _unit(t):
    n = np.hypot(t[:, 0], t[:, 1])
    n[n == 0] = 1.0
    return np.column_stack([t[:, 0] / n, t[:, 1] / n])


def fit(path, road, anchor=None, verbose=False):
    sub = path[::max(1, len(path) // 600)]
    occ = set()
    for cx, cz in road.cents:
        occ.add((int(cx // SEED_CELL), int(cz // SEED_CELL)))
    rbox = road.cents.max(axis=0) + road.cents.min(axis=0)
    seeds = []

    def add_seed(score, mirror, R0, t0):
        seeds.append((score, mirror, R0, t0))

    pm = sub.copy()
    pm[:, 1] *= 1.0
    p0 = pm @ rot2(0.0).T
    t0 = rbox / 2.0 - p0.mean(axis=0)
    for mirror in (1.0, -1.0):
        pm = sub.copy()
        pm[:, 1] *= mirror
        for deg in range(0, 360, 5):
            R0 = rot2(math.radians(deg))
            base = pm @ R0.T
            tb = rbox / 2.0 - base.mean(axis=0)
            for dx in (-2, -1, 0, 1, 2):
                for dz in (-2, -1, 0, 1, 2):
                    tt = tb + np.array([dx * SEED_CELL, dz * SEED_CELL])
                    add_seed(hit_frac(base + tt, occ), mirror, R0, tt)

    if anchor is not None:
        sx, sz, yaw = anchor
        tgt = math.atan2(-math.cos(math.radians(yaw)),
                         -math.sin(math.radians(yaw)))
        tang = tangents(sub)
        for mirror in (1.0, -1.0):
            for i in range(0, len(sub), 3):
                a = math.atan2(mirror * tang[i][1], tang[i][0])
                th = tgt - a
                R0 = rot2(th)
                pi = np.array([sub[i][0], mirror * sub[i][1]])
                t0 = np.array([sx, sz]) - R0 @ pi
                add_seed(hit_frac(sub @ np.array([[1.0, 0.0], [0.0, mirror]]).T
                                  @ R0.T + t0, occ), mirror, R0, t0)

    seeds.sort(key=lambda z: -z[0])
    cand = seeds[:3]
    if anchor is not None:
        for sc, mirror, R0, t0 in seeds[3:400:40][:3]:
            cand.append((sc, mirror, R0, t0))

    best = None
    for sc, mirror, R0, t0 in cand:
        p = sub.copy()
        p[:, 1] *= mirror
        p = p @ R0.T + t0
        for it in range(40):
            d = np.array([road.nearest_dist(pp) for pp in p])
            keepm = d < np.quantile(d, 0.8)
            pk = p[keepm]
            Qn = np.empty_like(pk)
            for i, pp in enumerate(pk):
                q = None
                for r in (2, 4, 8, 16):
                    idx = road.neigh(pp, r)
                    if idx:
                        qc = road.cents[idx]
                        q = qc[((qc - pp) ** 2).sum(axis=1).argmin()]
                        break
                if q is None:
                    q = road.cents[((road.cents - pp) ** 2).sum(axis=1).argmin()]
                Qn[i] = q
            R2, t2 = kabsch2d(pk, Qn)
            p = p @ R2.T + t2
            d2 = float(np.mean([road.nearest_dist(pp) for pp in p]))
            if verbose:
                print('  icp %d: %.2f' % (it, d2))
            if d2 < 0.05:
                break
        if best is None or d2 < best[0]:
            best = (d2, mirror, R2, t2)
    d0, mirror, R, t = best
    return mirror, 0.0, R, t, seeds[0][0], d0


def transform_full(path, mirror, R, t):
    p = path.copy()
    p[:, 1] *= mirror
    return p @ R.T + t


def resample(p, step):
    seg = np.sqrt(((p[1:] - p[:-1]) ** 2).sum(axis=1))
    s = np.concatenate([[0.0], np.cumsum(seg)])
    total = s[-1]
    n = max(2, int(total / step))
    st = np.linspace(0, total, n, endpoint=False)
    out = np.empty((n, 2))
    for k in range(2):
        out[:, k] = np.interp(st, s, p[:, k])
    return out, st, total


def main():
    tdir = sys.argv[1]
    name = os.path.basename(tdir.rstrip('/'))
    glb = sys.argv[2] if len(sys.argv) > 2 else \
        os.path.join('assets', 'tracks', name + '.glb')
    anchor = None
    if len(sys.argv) > 3:
        sx, sz, syaw = (float(v) for v in sys.argv[3].split(','))
        anchor = (sx, sz, syaw)
    segs = parse_segments(os.path.join(tdir, name + '.xml'))
    total_lg = sum((d['lg'] if d['type'] == 'str' else
                    abs(math.radians(d['arc'])) * 0.5 * (d['radius'] + d['rend']))
                   for d in segs)
    road = RoadIndex(load_road(glb))

    path, zs, closure = build_path(segs)
    mirror, th, R, t, d0, d1 = fit(path, road, anchor=anchor)
    print('%s: segs=%d lenXML=%.0fm cierre=%.2fm seed=%.2fm icp=%.2fm mirror=%g'
          % (name, len(segs), total_lg, closure, d0, d1, mirror))

    p2 = transform_full(path, mirror, R, t)
    rpts, st, total = resample(p2, OUT_STEP)
    ys = np.array([road.height_at(px, pz, fallback=0.0) or 0.0 for px, pz in rpts])
    badh = 0
    for (px, pz), yc in zip(rpts, ys):
        if road.height_at(px, pz) is None:
            badh += 1

    tx, tz = rpts[1] - rpts[0]
    n = math.hypot(tx, tz)
    fx, fz = tx / n, tz / n
    yaw = math.degrees(math.atan2(-fx, -fz)) % 360.0

    out = os.path.join('assets', 'tracks', name + '.route')
    with open(out, 'w') as f:
        f.write('%d 1\n' % len(rpts))
        for (px, pz), yy in zip(rpts, ys):
            f.write('%.2f %.2f %.2f\n' % (px, yy, pz))

    off = [road.nearest_dist(pp) for pp in rpts[::max(1, len(rpts) // 40)]]
    print('  RUTA %s: %d pts, %.0fm, fuera=%d/40 (max %.1fm), spawn=(%.1f, %.1f) yaw=%.1f'
          % (out, len(rpts), total, sum(1 for o in off if o > 4.0), max(off),
             rpts[0][0], rpts[0][1], yaw))


if __name__ == '__main__':
    main()
