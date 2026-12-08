#!/usr/bin/env python3
"""
Extrae la linea central (centerline) del asfalto de un GLB de pista
(nodos road_*) y la escribe como archivo .route para el juego.

Metodo: frente de onda sobre el grafo de adyacencia de triangulos.
Los triangulos road que comparten una arista (coordinadas redondeadas,
valido tambien entre mallas) forman la cinta del asfalto. Desde el
triangulo de la salida, el frente avanza solo a vecinos con centroide
por delante (segun la direccion de marcha), se promedian sus centroides
para dar el punto de la linea central y la direccion se actualiza. El
frente nunca salta a tramos no conectados (pasos de montana, puentes,
calles paralelas). Termina al cerrar el lazo o al quedarse sin frente.

Formato .route (texto):
  <n_puntos> <0|1 cerrado>
  x y z            (una linea por punto)

Uso: centerline.py <pista.glb> <salida.route> <spawnX> <spawnZ> <yawGrados>
"""
import json
import math
import struct
import sys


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


def edge_key(v, w):
    a = (round(v[0], 2), round(v[1], 2), round(v[2], 2))
    b = (round(w[0], 2), round(w[1], 2), round(w[2], 2))
    return (a, b) if a <= b else (b, a)


def main():
    glb, out = sys.argv[1], sys.argv[2]
    sx, sz = float(sys.argv[3]), float(sys.argv[4])
    yaw = math.radians(float(sys.argv[5]))

    j, blob = load_glb(glb)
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

    n = len(tris)
    cents = [((a[0] + b[0] + c[0]) / 3.0, (a[1] + b[1] + c[1]) / 3.0,
              (a[2] + b[2] + c[2]) / 3.0) for (a, b, c) in tris]

    adj = [[] for _ in range(n)]
    edge_map = {}
    for i, (a, b, c) in enumerate(tris):
        for (v, w) in ((a, b), (b, c), (c, a)):
            key = edge_key(v, w)
            other = edge_map.get(key)
            if other is None:
                edge_map[key] = i
            elif other != i:
                adj[i].append(other)
                adj[other].append(i)

    seed = min(range(n), key=lambda i: (cents[i][0] - sx) ** 2 + (cents[i][2] - sz) ** 2)
    hx, hz = -math.sin(yaw), -math.cos(yaw)

    pts = []
    visited = [False] * n
    front = [seed]
    visited[seed] = True
    pcx, pcz = cents[seed][0], cents[seed][2]
    closed = False
    for _ in range(30000):
        fcx = sum(cents[i][0] for i in front) / len(front)
        fcz = sum(cents[i][2] for i in front) / len(front)
        fcy = sum(cents[i][1] for i in front) / len(front)
        pts.append((fcx, fcy, fcz))
        dx, dz = fcx - pcx, fcz - pcz
        nl = math.sqrt(dx * dx + dz * dz)
        if nl > 0.5:
            hx = 0.5 * hx + 0.5 * dx / nl
            hz = 0.5 * hz + 0.5 * dz / nl
            nn = math.sqrt(hx * hx + hz * hz)
            hx, hz = hx / nn, hz / nn
        pcx, pcz = fcx, fcz

        nxt = []
        cands = []
        seen = set()
        for i in front:
            for m in adj[i]:
                if visited[m] or m in seen:
                    continue
                seen.add(m)
                ax = (cents[m][0] - fcx) * hx + (cents[m][2] - fcz) * hz
                cands.append((ax, m))
                if ax > 0.5:
                    nxt.append(m)
        if not nxt:
            if not cands:
                break
            cands.sort(reverse=True)
            best = cands[0][1]
            nxt = [best]
            if cands[0][0] < -4.0:
                break
        for m in nxt:
            visited[m] = True
        front = nxt
        d0 = (fcx - pts[0][0]) ** 2 + (fcz - pts[0][2]) ** 2
        if len(pts) > 60 and d0 < 25.0:
            closed = True
            break

    closed = closed and len(pts) > 60 and (pts[-1][0] - pts[0][0]) ** 2 + \
        (pts[-1][2] - pts[0][2]) ** 2 < 100.0
    with open(out, 'w') as f:
        f.write('%d %d\n' % (len(pts), 1 if closed else 0))
        for (x, y, z) in pts:
            f.write('%.2f %.2f %.2f\n' % (x, y, z))
    print('%s: %d puntos, cerrado=%d, salida=(%.1f, %.1f)' % (out, len(pts), closed, pts[0][0], pts[0][2]))


if __name__ == '__main__':
    main()
