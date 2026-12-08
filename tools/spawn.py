#!/usr/bin/env python3
"""
Calcula un punto de salida sobre el asfalto de un GLB de pista
(nodos road_*). Los GLB de este proyecto son Y-up: plano horizontal XZ,
altura Y.

Para cada candidato (centroide de triangulo road) estima el eje de la via
con PCA sobre los vecinos, exige un corredor recto de +/-8 m y puntua por
el tramo recto mas largo. El yaw se convierte a la convencion del juego
(fwd = (-sin yaw, 0, -cos yaw), es decir yaw = angulo_PCA - 90 grados) y
se valida caminando +/-60 m en esa direccion: el punto debe seguir sobre
mallas road. Solo imprime candidatos que pasan la caminata.

Uso: spawn.py <pista.glb>
"""
import json
import math
import struct
import sys

CELL = 20.0


def load_glb(path):
    d = open(path, 'rb').read()
    jlen, = struct.unpack('<I', d[12:16])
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
    ct = a['componentType']
    fmt = {5126: 'f', 5123: 'H', 5125: 'I'}[ct]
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
    eps = 1e-6
    if w1 >= -eps and w2 >= -eps and w3 >= -eps:
        return ay * w1 + by * w2 + cy * w3
    return None


def main():
    j, blob = load_glb(sys.argv[1])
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
        raise SystemExit('sin mallas road_')

    grid = {}
    for t in tris:
        minx = min(t[0][0], t[1][0], t[2][0])
        maxx = max(t[0][0], t[1][0], t[2][0])
        minz = min(t[0][2], t[1][2], t[2][2])
        maxz = max(t[0][2], t[1][2], t[2][2])
        for gx in range(int(minx // CELL), int(maxx // CELL) + 1):
            for gz in range(int(minz // CELL), int(maxz // CELL) + 1):
                grid.setdefault((gx, gz), []).append(t)

    def road_at(px, pz):
        gx, gz = int(px // CELL), int(pz // CELL)
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for t in grid.get((gx + dx, gz + dz), ()):
                    h = point_on_tri(px, pz, t)
                    if h is not None:
                        return h
        return None

    cents = [((a[0] + b[0] + c[0]) / 3.0, (a[1] + b[1] + c[1]) / 3.0,
              (a[2] + b[2] + c[2]) / 3.0) for (a, b, c) in tris]

    cands = []
    step = max(1, len(cents) // 1500)
    for i in range(0, len(cents), step):
        cx, cy, cz = cents[i]
        near = []
        for cc in cents:
            dx = cc[0] - cx
            dz = cc[2] - cz
            if dx * dx + dz * dz < 625.0:
                near.append((cc[0], cc[2]))
        if len(near) < 10:
            continue
        mx = sum(p[0] for p in near) / len(near)
        mz = sum(p[1] for p in near) / len(near)
        sxx = szz = sxz = 0.0
        for p in near:
            dx = p[0] - mx
            dz = p[1] - mz
            sxx += dx * dx
            szz += dz * dz
            sxz += dx * dz
        ang = 0.5 * math.atan2(2 * sxz, sxx - szz)
        ax, az = math.cos(ang), math.sin(ang)
        fwd = back = latmax = 0
        for p in near:
            t = (p[0] - cx) * ax + (p[1] - cz) * az
            l = -(p[0] - cx) * az + (p[1] - cz) * ax
            latmax = max(latmax, abs(l))
            if abs(l) < 7.0:
                if t > 0:
                    fwd += 1
                else:
                    back += 1
        if latmax > 8.0:
            continue
        cands.append((min(fwd, back), cx, cz, math.degrees(ang) - 90.0))

    cands.sort(reverse=True)

    shown = 0
    for score, cx, cz, yaw in cands[:120]:
        r = math.radians(yaw)
        fx, fz = -math.sin(r), -math.cos(r)
        fwd_ok = back_ok = 0
        for s in range(1, 11):
            t = s * 3.0
            if road_at(cx + fx * t, cz + fz * t) is not None:
                fwd_ok += 1
            if road_at(cx - fx * t, cz - fz * t) is not None:
                back_ok += 1
        h0 = road_at(cx, cz)
        if h0 is None or fwd_ok < 4 or back_ok < 4:
            continue
        print('spawn X=%.2f Z=%.2f Y=%.2f yaw=%.1f (recto %d, camino +%d/12 -%d/12)'
              % (cx, cz, h0, yaw % 360.0, score, fwd_ok, back_ok))
        shown += 1
        if shown >= 5:
            break
    if shown == 0:
        raise SystemExit('ningun candidato valido')


if __name__ == '__main__':
    main()
