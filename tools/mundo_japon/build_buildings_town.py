#!/usr/bin/env python3
"""B1 (#22/#33): edificios creibles en el pueblo de la ruta (JPN_TOWN).

Diagnostico (ver ia-read/ENTREGA-BRAVO-2026-12-08b.md): los 8671 edificios OSM
de buildings.bin estan todos lejos de la ruta principal (0 a <150 m en todo el
recorrido): el jugador nunca ve uno. Este script ANYADE huellas procedurales
alineadas a la carretera dentro del circulo de JPN_TOWN (4899.6, 9625.8,
r=820 m, japon_meta.h) y REESCRIBE assets/mundo_japon/buildings.bin como
[edificios originales sin tocar] + [nuevos]. El formato no cambia, japon.c no
necesita cambios para leerlos.

Reglas de colocacion (2 hileras por lado: fachada a via + trasera):
  - hilera 0: half + 11..23 m; hilera 1: half + 24..33 m
  - huella rectangular alineada a la tangente (w 6-14 m, d 5-9 m)
  - terraza: base = min del terreno; descartada si varia >2.2 m
  - base = min del terreno en las esquinas - 0.15 (como bh_at en el mapeador)
  - alturas: 3.2-9.5 m (1-3 plantas), 8% hasta 12 m
  - rng con semilla fija -> salida determinista; idempotente (recorta a ORIG_N)

La altura del terreno se replica de los tiles .u16 igual que WHeightResident
(src/japon.c): nodo (i,j) en (i+1,j+1) del archivo, h = hmin + v/65535*(hmax-hmin).

Uso: python3 tools/mundo_japon/build_buildings_town.py
"""
import math
import os
import struct

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
ASSETS = os.path.join(ROOT, "assets", "mundo_japon")

WIN_X0 = -6670.61
WIN_Z0 = 2713.77
HM_PX = 8.0
HMIN = 71.929
HMAX = 1679.456
TILE_SIZE = 6912.0
TILE_DIM = int(TILE_SIZE / HM_PX)

TOWN_X, TOWN_Z, TOWN_R = 4899.64, 9625.81, 820.0
PLAZA_X, PLAZA_Z, PLAZA_R = 4933.30, 9624.56, 12.0
START_X, START_Z = 4889.98, 9644.50

ORIG_N = 8671
SEED = 20261208


def load_height():
    tiles = {}
    span = int(math.ceil(22016.0 / TILE_SIZE))
    for tz in range(span):
        for tx in range(span):
            p = os.path.join(ASSETS, "tiles", "tile_%d_%d.u16" % (tx, tz))
            if not os.path.exists(p):
                continue
            side = TILE_DIM + 2
            tiles[(tx, tz)] = np.fromfile(p, dtype="<u2").reshape(side, side)
    return tiles


def height_at(tiles, x, z):
    tx = int((x - WIN_X0) // TILE_SIZE)
    tz = int((z - WIN_Z0) // TILE_SIZE)
    key = (tx, tz)
    if key not in tiles:
        return None
    t = tiles[key]
    fx = (x - (WIN_X0 + tx * TILE_SIZE)) / HM_PX + 0.5
    fz = (z - (WIN_Z0 + tz * TILE_SIZE)) / HM_PX + 0.5
    fx = min(max(fx, 0.0), t.shape[1] - 1.001)
    fz = min(max(fz, 0.0), t.shape[0] - 1.001)
    ix, iz = int(fx), int(fz)
    txr, tzr = fx - ix, fz - iz

    def nd(a, b):
        return HMIN + (t[a, b] / 65535.0) * (HMAX - HMIN)

    h00 = nd(iz, ix)
    h10 = nd(iz, ix + 1)
    h01 = nd(iz + 1, ix)
    h11 = nd(iz + 1, ix + 1)
    if txr + tzr <= 1.0:
        return h00 + (h10 - h00) * txr + (h01 - h00) * tzr
    return h11 + (h01 - h11) * (1.0 - txr) + (h10 - h11) * (1.0 - tzr)


def read_route():
    rd = open(os.path.join(ASSETS, "roads.bin"), "rb").read()
    o = 0
    rn = struct.unpack_from("<I", rd, o)[0]
    o += 8
    pts = []
    for _ in range(rn):
        x, y, h = struct.unpack_from("<fff", rd, o)
        o += 12
        o += 4 + 2
        hl, hr = struct.unpack_from("<ff", rd, o)
        o += 8
        pts.append((x, y, max(hl, hr)))
    return pts


def read_records():
    """Registros originales serializados (con su campo m). Idempotente:
    si el archivo ya tiene generados, conserva solo los ORIG_N primeros."""
    data = open(os.path.join(ASSETS, "buildings.bin"), "rb").read()
    n = struct.unpack_from("<I", data, 0)[0]
    o = 4
    recs = []
    for i in range(min(n, ORIG_N)):
        m = struct.unpack_from("<I", data, o)[0]
        o += 4
        recs.append(data[o - 4:o + 8 + 8 * m])
        o += 8 + 8 * m
    return recs


def main():
    rng = np.random.RandomState(SEED)
    tiles = load_height()
    route = read_route()

    new = []
    placed = []
    for i in range(2, len(route) - 2, 2):
        x, y, half = route[i]
        if math.hypot(x - TOWN_X, y - TOWN_Z) > TOWN_R:
            continue
        ax, ay = route[i - 2][0], route[i - 2][1]
        bx, by = route[i + 2][0], route[i + 2][1]
        tx, ty = bx - ax, by - ay
        ln = math.hypot(tx, ty)
        if ln < 1e-6:
            continue
        tx, ty = tx / ln, ty / ln
        nx, ny = -ty, tx
        for side in (-1, 1):
            for row in (0, 1):
                if row == 0 and rng.random() < 0.15:
                    continue
                if row == 1 and rng.random() < 0.55:
                    continue
                off = half + 11.0 + row * 13.0 + rng.random() * (
                    12.0 if row == 0 else 9.0)
                w = 6.0 + rng.random() * 8.0
                d = 5.0 + rng.random() * 4.0
                along = (rng.random() - 0.5) * 8.0
                cx = x + nx * off * side + tx * along
                cy = y + ny * off * side + ty * along
                if math.hypot(cx - PLAZA_X, cy - PLAZA_Z) < PLAZA_R + 14.0:
                    continue
                if math.hypot(cx - START_X, cy - START_Z) < 18.0:
                    continue
                yaw = math.atan2(ty, tx)
                ca, sa = math.cos(yaw), math.sin(yaw)
                hw, hd = w * 0.5, d * 0.5
                corners = [
                    (cx + ca * hw * sx - sa * hd * sy,
                     cy + sa * hw * sx + ca * hd * sy)
                    for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
                hs = [height_at(tiles, px, py) for px, py in corners]
                if any(h is None for h in hs):
                    continue
                if max(hs) - min(hs) > 2.2:
                    continue
                if any(math.hypot(q[0] - cx, q[1] - cy) < 13.0 for q in placed):
                    continue
                r = rng.random()
                if r < 0.08:
                    h = 9.5 + rng.random() * 2.5
                else:
                    h = 3.2 + rng.random() * 6.3
                base = min(hs) - 0.15
                new.append((corners, base, h))
                placed.append((cx, cy))

    old_recs = read_records()
    with open(os.path.join(ASSETS, "buildings.bin"), "wb") as f:
        f.write((len(old_recs) + len(new)).to_bytes(4, "little"))
        for rec in old_recs:
            f.write(rec)
        for corners, base, h in new:
            f.write(len(corners).to_bytes(4, "little"))
            f.write(np.float32(base).tobytes())
            f.write(np.float32(h).tobytes())
            for px, py in corners:
                f.write(np.float32(px).tobytes())
                f.write(np.float32(py).tobytes())
    print("edificios originales: %d | anyadidos en JPN_TOWN: %d"
          % (len(old_recs), len(new)))


if __name__ == "__main__":
    main()
