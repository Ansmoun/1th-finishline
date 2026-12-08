#!/usr/bin/env python3
"""Prototipo v2: casas minka sobre huellas OSM REALES de la cache.

A diferencia de build_shophouses.py (cajas parametricas), aqui la huella
del suelo es un poligono real de OpenStreetMap (city_cell_*.json en
JPN_DATA_DIR) y el tejado se construye SOBRE ese poligono: cada arista
del anillo superior (expandido = alero) genera su plano hasta la
cumbrera. Arregla los dos defectos que señalo el admin en el prototipo
v1 (shophouses): sin detalle y "techos a medias".

Mejoras v2:
- Techo a dos aguas (gabled, cumbrera a todo el largo) o a cuatro
  (hipped, cumbrera acortada) sobre la huella verdadera, estanco para
  cualquier poligono: cada arista -> quad arista-cumbrera.
- Lineas de teja (franjas kawara oscuras) en todos los faldones.
- Capuchon de cumbrera (ongi) con remates en los extremos.
- Alero volado 0.45 m con friso (fascia) y sofitos cerrando muro-tejado.
- Muros con esquinales de madera en las esquinas reales, zocalo,
  ventanas enmarcadas y puerta con genkan (escalón).

Uso: python3 build_osm_house.py <outdir> [id_osm|variante ...]
Variantes por defecto (huellas reales elegidas por diversidad):
  minka_a  osm 126783290   4 vertices, 97.5 m2, 1 planta, gabled
  minka_b  osm 740443604   6 vertices, 131.0 m2, 2 plantas, gabled
  minka_c  osm 1055932717  8 vertices, 161.0 m2, 1 planta, hipped
"""
import json
import glob
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build_shophouses import Builder, PALETA

PALETA.update({
    "plaster": (0.91, 0.90, 0.86),
    "plaster2": (0.86, 0.84, 0.78),
    "roof_dark": (0.17, 0.20, 0.24),
    "foundation": (0.52, 0.51, 0.49),
    "fascia": (0.48, 0.38, 0.27),
})

DATA_DIR = os.environ.get("JPN_DATA_DIR", "/workspace/akagi-cache")
VARIANTES = {
    "minka_a": {"id": 126783290, "levels": 1, "roof": "gabled"},
    "minka_b": {"id": 740443604, "levels": 2, "roof": "gabled"},
    "minka_c": {"id": 1055932717, "levels": 1, "roof": "hipped"},
}

FLOOR_H = 2.9
RISE = 1.5
OVERHANG = 0.45
SOFT_D = 0.12


def load_footprint(way_id):
    for f in sorted(glob.glob(os.path.join(DATA_DIR, "city_cell_*.json"))):
        els = json.load(open(f)).get("elements", [])
        nodes = {el["id"]: (el["lon"], el["lat"]) for el in els
                 if el["type"] == "node"}
        for el in els:
            if el["type"] == "way" and el["id"] == way_id:
                refs = el.get("nodes", [])
                pts = [nodes[r] for r in refs[:-1] if r in nodes]
                return pts, el.get("tags", {})
    raise SystemExit("way %d no encontrado en %s" % (way_id, DATA_DIR))


def to_frame(pts):
    """lon/lat -> metros locales, rotados para que la ARISTA MAS LARGA
    quede en X (la cumbrera de una minka corre paralela al muro largo)."""
    lat0 = sum(p[1] for p in pts) / len(pts)
    lon0 = sum(p[0] for p in pts) / len(pts)
    mx = 111320.0 * math.cos(math.radians(lat0))
    raw = [((p[0] - lon0) * mx, (p[1] - lat0) * 111320.0) for p in pts]
    cx = sum(p[0] for p in raw) / len(raw)
    cz = sum(p[1] for p in raw) / len(raw)
    raw = [(p[0] - cx, p[1] - cz) for p in raw]
    n = len(raw)
    bi, bl = 0, -1.0
    for i in range(n):
        a, c = raw[i], raw[(i + 1) % n]
        l = math.hypot(c[0] - a[0], c[1] - a[1])
        if l > bl:
            bl, bi = l, i
    a, c = raw[bi], raw[(bi + 1) % n]
    theta = math.atan2(c[1] - a[1], c[0] - a[0])
    ca, sa = math.cos(theta), math.sin(theta)
    frame = [(p[0] * ca + p[1] * sa, -p[0] * sa + p[1] * ca) for p in raw]
    x0 = min(p[0] for p in frame)
    z0 = min(p[1] for p in frame)
    return [(p[0] - x0, p[1] - z0) for p in frame]


def polygon_area(pts):
    s = 0.0
    for i in range(len(pts)):
        x1, z1 = pts[i]
        x2, z2 = pts[(i + 1) % len(pts)]
        s += x1 * z2 - x2 * z1
    return s / 2.0


def expand(pts, d):
    cx = sum(p[0] for p in pts) / len(pts)
    cz = sum(p[1] for p in pts) / len(pts)
    out = []
    for x, z in pts:
        dx, dz = x - cx, z - cz
        l = math.hypot(dx, dz) or 1.0
        out.append((x + dx / l * d, z + dz / l * d))
    return out


def _orient(b, mat, pts, out):
    u = [pts[1][i] - pts[0][i] for i in range(3)]
    v = [pts[2][i] - pts[0][i] for i in range(3)]
    n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2],
         u[0] * v[1] - u[1] * v[0]]
    if n[0] * out[0] + n[1] * out[1] + n[2] * out[2] < 0:
        pts = list(reversed(pts))
    b.quad(mat, *pts)


def oquad(b, mat, p0, p1, p2, p3, out):
    _orient(b, mat, [p0, p1, p2, p3], out)


def ring_faces(b, ring, y0, y1, mat):
    """Muros del anillo con normal hacia FUERA (RLSW hace backface culling
    y la iluminacion usa la normal: inward = muro negro)."""
    n = len(ring)
    cx = sum(p[0] for p in ring) / n
    cz = sum(p[1] for p in ring) / n
    for i in range(n):
        a = ring[i]
        c = ring[(i + 1) % n]
        mx, mz = (a[0] + c[0]) / 2.0, (a[1] + c[1]) / 2.0
        l = math.hypot(c[0] - a[0], c[1] - a[1]) or 1.0
        nx, nz = -(c[1] - a[1]) / l, (c[0] - a[0]) / l
        if (mx - cx) * nx + (mz - cz) * nz < 0:
            nx, nz = -nx, -nz
        oquad(b, mat, (a[0], y0, a[1]), (c[0], y0, c[1]),
              (c[0], y1, c[1]), (a[0], y1, a[1]), (nx, 0.0, nz))


def roof(b, wall, ye, roof_kind):
    """Techo sobre el anillo real del muro. Cumbrera a lo largo de X.
    Cada arista del anillo expandido genera un quad hacia la cumbrera
    (estanco incluso con huellas irregulares); los extremos verticales
    del gabled quedan como fronton de muro."""
    ring = expand(wall, OVERHANG)
    n = len(ring)
    zs = [p[1] for p in ring]
    xs = [p[0] for p in ring]
    zc = (min(zs) + max(zs)) / 2.0
    yr = ye + RISE
    if roof_kind == "gabled":
        t0, t1 = min(xs), max(xs)
    else:
        t0 = min(xs) + (max(xs) - min(xs)) * 0.22
        t1 = max(xs) - (max(xs) - min(xs)) * 0.22

    def ridge(t):
        return (max(t0, min(t1, t)), yr, zc)

    cx = sum(p[0] for p in ring) / n
    for i in range(n):
        a = ring[i]
        c = ring[(i + 1) % n]
        A = (a[0], ye, a[1])
        C = (c[0], ye, c[1])
        ra, rc = ridge(a[0]), ridge(c[0])
        vertical = (roof_kind == "gabled" and abs(rc[0] - ra[0]) < 0.05)
        mat = "plaster" if vertical else "roof_kawara"
        mx = (a[0] + c[0]) / 2.0
        mz = (a[1] + c[1]) / 2.0
        if vertical:
            oquad(b, mat, A, C, rc, ra,
                  (1.0 if mx > cx else -1.0, 0.0, 0.0))
            continue
        front = mz <= zc
        oquad(b, mat, A, C, rc, ra,
              (0.0, 0.55, 0.45 if front else -0.45))
        steps = max(1, int(math.hypot(c[0] - a[0], c[1] - a[1]) / 0.8))
        rows = max(2, int(RISE / 0.33))
        for s_ in range(steps):
            u0 = s_ / steps
            u1 = (s_ + 1) / steps
            p0 = (a[0] + (c[0] - a[0]) * u0, a[1] + (c[1] - a[1]) * u0)
            p1 = (a[0] + (c[0] - a[0]) * u1, a[1] + (c[1] - a[1]) * u1)
            for k in range(rows):
                f0 = k / rows
                f1 = (k + 1) / rows
                y0k = ye + RISE * (1 - f0)
                y1k = ye + RISE * (1 - f1)
                q0 = (p0[0], y0k, p0[1] + (zc - p0[1]) * f0)
                q1 = (p1[0], y0k, p1[1] + (zc - p1[1]) * f0)
                q2 = (p1[0], y1k, p1[1] + (zc - p1[1]) * f1)
                q3 = (p0[0], y1k, p0[1] + (zc - p0[1]) * f1)
                oquad(b, "roof_dark", q0, q1, q2, q3,
                      (0.0, 0.55, 0.45 if (q0[2] + q1[2]) / 2.0 <= zc
                       else -0.45))

    for i in range(n):
        a = wall[i]
        c = wall[(i + 1) % n]
        a2 = ring[i]
        c2 = ring[(i + 1) % n]
        l = math.hypot(c[0] - a[0], c[1] - a[1]) or 1.0
        nx, nz = -(c[1] - a[1]) / l, (c[0] - a[0]) / l
        oquad(b, "fascia", (a[0], ye, a[1]), (c[0], ye, c[1]),
              (c2[0], ye - SOFT_D, c2[1]), (a2[0], ye - SOFT_D, a2[1]),
              (nx, -0.4, nz))
        oquad(b, "wood_dark", (a2[0], ye - SOFT_D, a2[1]),
              (c2[0], ye - SOFT_D, c2[1]),
              (c2[0], ye + 0.05, c2[1]), (a2[0], ye + 0.05, a2[1]),
              (nx, 0.0, nz))

    if roof_kind == "gabled":
        cap_w = 0.30
        b.box("roof_dark", t0 - 0.05, t1 + 0.05, yr - 0.06, yr + 0.12,
              zc - cap_w, zc + cap_w)
        b.box("roof_dark", t0 - 0.24, t0 + 0.08, yr - 0.10, yr + 0.16,
              zc - cap_w - 0.06, zc + cap_w + 0.06)
        b.box("roof_dark", t1 - 0.08, t1 + 0.24, yr - 0.10, yr + 0.16,
              zc - cap_w - 0.06, zc + cap_w + 0.06)
    else:
        cap_w = 0.26
        b.box("roof_dark", t0 - 0.04, t1 + 0.04, yr - 0.05, yr + 0.10,
              zc - cap_w, zc + cap_w)


def edge_normal(ring, i):
    n = len(ring)
    a = ring[i]
    c = ring[(i + 1) % n]
    l = math.hypot(c[0] - a[0], c[1] - a[1]) or 1.0
    nx, nz = -(c[1] - a[1]) / l, (c[0] - a[0]) / l
    cx = sum(p[0] for p in ring) / n
    cz = sum(p[1] for p in ring) / n
    mx = (a[0] + c[0]) / 2.0
    mz = (a[1] + c[1]) / 2.0
    if (mx - cx) * nx + (mz - cz) * nz < 0:
        nx, nz = -nx, -nz
    return nx, nz


def opening(b, ring, i, u0, u1, y0, y1, mat, depth):
    """Abajo/vano rectangular enmarcado sobre la arista i, fracciones u."""
    n = len(ring)
    a = ring[i]
    c = ring[(i + 1) % n]
    nx, nz = edge_normal(ring, i)
    o = depth
    def P(u, y, extra):
        x = a[0] + (c[0] - a[0]) * u + nx * extra
        z = a[1] + (c[1] - a[1]) * u + nz * extra
        return (x, y, z)
    m = 0.09
    oquad(b, "wood_dark", P(u0 - m, y0 - m, 0.02), P(u1 + m, y0 - m, 0.02),
          P(u1 + m, y1 + m, 0.02), P(u0 - m, y1 + m, 0.02), (nx, 0.0, nz))
    oquad(b, mat, P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o),
          (nx, 0.0, nz))
    oquad(b, "wood_dark", P(u0 - m, y1 + m, o + 0.03),
          P(u1 + m, y1 + m, o + 0.03), P(u1 + m, y1 + m, 0.02),
          P(u0 - m, y1 + m, 0.02), (nx, 0.55, nz))


def build(name, spec):
    pts, tags = load_footprint(spec["id"])
    ring = to_frame(pts)
    if polygon_area(ring) < 0:
        ring.reverse()
    b = Builder()
    levels = spec["levels"]
    total_h = FLOOR_H * levels
    ring_faces(b, ring, 0.0, 0.35, "foundation")
    ring_faces(b, ring, 0.35, total_h,
               "plaster" if levels == 1 else "plaster2")
    n = len(ring)
    for i in range(n):
        a = ring[i]
        c = ring[(i + 1) % n]
        l = math.hypot(c[0] - a[0], c[1] - a[1])
        nx, nz = edge_normal(ring, i)
        for u in (0.0, 1.0):
            px = a[0] + (c[0] - a[0]) * u
            pz = a[1] + (c[1] - a[1]) * u
            oquad(b, "wood_dark",
                  (px, 0.35, pz),
                  (px - nx * 0.03, 0.35, pz - nz * 0.03),
                  (px - nx * 0.03, total_h, pz - nz * 0.03),
                  (px, total_h, pz), (-nz, 0.0, nx))
        if l >= 3.6:
            opening(b, ring, i, 0.5 - 0.45 / l, 0.5 + 0.45 / l,
                    0.9, 2.05, "glass", 0.06)
            if levels == 2:
                opening(b, ring, i, 0.5 - 0.35 / l, 0.5 + 0.35 / l,
                        FLOOR_H + 0.75, FLOOR_H + 1.85, "glass", 0.06)
    front = max(range(n), key=lambda i: (ring[i][1] + ring[(i + 1) % n][1]))
    a = ring[front]
    c = ring[(front + 1) % n]
    l = math.hypot(c[0] - a[0], c[1] - a[1])
    if l >= 4.0:
        opening(b, ring, front, 0.5 - 0.5 / l, 0.5 + 0.5 / l,
                0.35, 2.15, "wood_dark", 0.05)
        nx, nz = edge_normal(ring, front)
        def P(u, y, e):
            return (a[0] + (c[0] - a[0]) * u + nx * e,
                    y, a[1] + (c[1] - a[1]) * u + nz * e)
        s0, s1 = 0.5 - 0.7 / l, 0.5 + 0.7 / l
        oquad(b, "foundation", P(s0, 0.0, 0.0), P(s1, 0.0, 0.0),
              P(s1, 0.0, 0.6), P(s0, 0.0, 0.6), (0.0, -1.0, 0.0))
        oquad(b, "foundation", P(s0, 0.14, 0.6), P(s1, 0.14, 0.6),
              P(s1, 0.14, 0.0), P(s0, 0.14, 0.0), (0.0, 1.0, 0.0))
        oquad(b, "foundation", P(s0, 0.0, 0.6), P(s0, 0.14, 0.6),
              P(s0, 0.14, 0.0), P(s0, 0.0, 0.0), (nx, 0.0, nz))
        oquad(b, "foundation", P(s1, 0.14, 0.6), P(s1, 0.0, 0.6),
              P(s1, 0.0, 0.0), P(s1, 0.14, 0.0), (nx, 0.0, nz))
    roof(b, ring, total_h + (0.0 if levels == 1 else 0.55), spec["roof"])
    out = os.path.join(sys.argv[1], name + ".glb")
    b.write_glb(out, name)
    tris = sum(len(v) // 3 for v in b.groups.values())
    print("%s: %s huella osm #%d, %d plantas, %s, %d tris -> %s"
          % (name, tags.get("building", "?"), spec["id"], levels,
             spec["roof"], tris, out))


if __name__ == "__main__":
    outdir = sys.argv[1]
    os.makedirs(outdir, exist_ok=True)
    wanted = sys.argv[2:]
    for name, spec in VARIANTES.items():
        if not wanted or name in wanted or spec["id"] in wanted:
            build(name, spec)
