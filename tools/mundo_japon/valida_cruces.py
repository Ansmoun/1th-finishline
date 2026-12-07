"""Validacion numerica del fix de cruces (backlog #1).

Comprueba que no queden barreras a <13 m de otra via:
- roads.bin: bits de muro de la ruta principal a <13 m de una via
  secundaria (deben ser 0).
- rails.bin: bits de valla a <13 m de la ruta principal o de OTRA via
  secundaria (deben ser 0).

Uso: python3 tools/mundo_japon/valida_cruces.py [assets/mundo_japon]
"""
import math
import struct
import sys

CLEAR_R = 13.0
CELL = 16.0
STEP = 4.0


def densify(pts):
    out = []
    for i in range(len(pts) - 1):
        (x0, y0), (x1, y1) = pts[i], pts[i + 1]
        d = math.hypot(x1 - x0, y1 - y0)
        m = max(1, int(d / STEP))
        for t in range(m):
            out.append((x0 + (x1 - x0) * t / m, y0 + (y1 - y0) * t / m))
    out.append(pts[-1])
    return out


def load_roads(path):
    data = open(path, 'rb').read()
    n = struct.unpack_from('<I', data, 0)[0]
    version = struct.unpack_from('<I', data, 4)[0]
    assert version == 2002, f'roads.bin version {version}, se espera 2002'
    off = 8
    pts = []
    walls = []
    for _ in range(n):
        x, y, z, s = struct.unpack_from('<4f', data, off)
        w = data[off + 16]
        pts.append((x, y))
        walls.append(w)
        off += 26
    return pts, walls


def load_rails(path):
    data = open(path, 'rb').read()
    nr = struct.unpack_from('<I', data, 0)[0]
    off = 4
    roads = []
    for _ in range(nr):
        n = struct.unpack_from('<I', data, off)[0]
        off += 4 + 4
        pts = []
        mask = []
        for _ in range(n):
            x, y, z = struct.unpack_from('<3f', data, off)
            pts.append((x, y))
            mask.append(data[off + 12])
            off += 13
        roads.append((pts, mask))
    return roads


class Grid:
    def __init__(self, pts):
        self.cells = {}
        for i, (x, y) in enumerate(pts):
            k = (int(x // CELL), int(y // CELL))
            self.cells.setdefault(k, []).append(i)
        self.pts = pts

    def near(self, x, y, r):
        r2 = r * r
        kx, kz = int(x // CELL), int(y // CELL)
        span = int(math.ceil(r / CELL))
        for dx in range(-span, span + 1):
            for dz in range(-span, span + 1):
                for i in self.cells.get((kx + dx, kz + dz), ()):
                    px, py = self.pts[i]
                    if (px - x) ** 2 + (py - y) ** 2 < r2:
                        return True
        return False


def main():
    d = sys.argv[1] if len(sys.argv) > 1 else 'assets/mundo_japon'
    route, walls = load_roads(f'{d}/roads.bin')
    rails = load_rails(f'{d}/rails.bin')

    route_dense = densify(route)
    g_route = Grid(route_dense)
    others = []
    for pts, _m in rails:
        others.extend(densify(pts))
    g_others = Grid(others)

    wall_bad = sum(1 for (x, y), w in zip(route, walls)
                   if w and g_others.near(x, y, CLEAR_R))
    wall_total = sum(walls)

    fence_total = 0
    fence_bad = 0
    for ri, (pts, mask) in enumerate(rails):
        own = set()
        for j, m in enumerate(mask):
            if m:
                own.add(j)
        fence_total += len(own)
        other_pts = route_dense + [p for rj, (rp, _rm) in enumerate(rails)
                                   for p in (densify(rp) if rj != ri else [])
                                   ]
        g = Grid(other_pts)
        for j in own:
            x, y = pts[j]
            if g.near(x, y, CLEAR_R):
                fence_bad += 1

    print(f'roads.bin: ruta {len(route)} pts, {wall_total} con muro')
    print(f'  muros a <{CLEAR_R:.0f} m de otra via: {wall_bad} (esperado 0)')
    print(f'rails.bin: {len(rails)} vias, {fence_total} pts con valla')
    print(f'  vallas a <{CLEAR_R:.0f} m de otra via: {fence_bad} (esperado 0)')
    if wall_bad == 0 and fence_bad == 0:
        print('CRUCES OK')
        return 0
    print('CRUCES CON VIOLACIONES')
    return 1


if __name__ == '__main__':
    sys.exit(main())
