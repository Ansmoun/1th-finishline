#!/usr/bin/env python3
import glob
import json
import math
import os
import random
import xml.etree.ElementTree as ET

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

DATA_DIR = os.environ.get("JPN_DATA_DIR", "/tmp/akagi")
OUT_DIR = os.environ.get("JPN_OUT_DIR", os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "..", "..", "assets", "mundo_japon"))

LON0, LAT1 = 139.06, 36.58
LAT_RAD = math.radians(36.5)
M_PER_DEG_LON = 111320.0 * math.cos(LAT_RAD)
M_PER_DEG_LAT = 111320.0

WIN_SIZE = 6912.0
HM_DIM = 864
HM_PX = 8.0
TILE_SIZE = 6912.0
TILE_DIM = int(TILE_SIZE / HM_PX)
OVERVIEW_PX = 64.0

ROAD_HALF = 4.0
SHOULDER = 9.0
CARVE_HALF = ROAD_HALF + SHOULDER
GRADE_MAX = 0.12
PROFILE_STEP = 6.0
TOWN_R = 820.0
WALL_TOWN_DIST = 460.0

ROAD_CLASSES = {
    "primary": {"half": 5.5, "tex": 5.0},
    "secondary": {"half": 5.0, "tex": 4.5},
    "tertiary": {"half": 4.5, "tex": 4.0},
    "unclassified": {"half": 3.5, "tex": 2.8},
    "residential": {"half": 3.5, "tex": 2.8},
    "trunk": {"half": 5.5, "tex": 5.0},
}
TOWN_CLASSES = {"residential", "unclassified", "tertiary", "primary", "secondary", "service"}

def lonlat_to_local(lon, lat):
    return (lon - LON0) * M_PER_DEG_LON, (LAT1 - lat) * M_PER_DEG_LAT

def local_to_lonlat(x, y):
    return LON0 + x / M_PER_DEG_LON, LAT1 - y / M_PER_DEG_LAT

def resample(pts, step):
    if len(pts) < 2:
        return list(pts)
    out = [pts[0]]
    acc = 0.0
    for i in range(len(pts) - 1):
        ax, ay = pts[i]
        bx, by = pts[i + 1]
        seg = math.hypot(bx - ax, by - ay)
        if seg < 1e-9:
            continue
        pos = 0.0
        while pos + (step - acc) <= seg:
            pos += step - acc
            u = pos / seg
            out.append((ax + (bx - ax) * u, ay + (by - ay) * u))
            acc = 0.0
        acc += seg - pos
    return out

def resample3(pts, step):
    if len(pts) < 2:
        return list(pts)
    out = [pts[0]]
    acc = 0.0
    for i in range(len(pts) - 1):
        ax, ay, az = pts[i]
        bx, by, bz = pts[i + 1]
        seg = math.hypot(bx - ax, by - ay)
        if seg < 1e-9:
            continue
        pos = 0.0
        while pos + (step - acc) <= seg:
            pos += step - acc
            u = pos / seg
            out.append((ax + (bx - ax) * u, ay + (by - ay) * u,
                        az + (bz - az) * u))
            acc = 0.0
        acc += seg - pos
    out.append(pts[-1])
    return out

def moving_avg(vals, win_pts):
    n = len(vals)
    if n == 0 or win_pts < 2:
        return vals[:]
    half = win_pts // 2
    csum = np.concatenate(([0.0], np.cumsum(vals)))
    idx_lo = np.clip(np.arange(n) - half, 0, n)
    idx_hi = np.clip(np.arange(n) + half + 1, 0, n)
    return list((csum[idx_hi] - csum[idx_lo]) / np.maximum(idx_hi - idx_lo, 1))

def blur_f(a, sigma):
    r = max(1, int(sigma * 3))
    x = np.arange(-r, r + 1, dtype=np.float32)
    k = np.exp(-x * x / (2.0 * sigma * sigma))
    k /= k.sum()
    p = np.pad(a, ((0, 0), (r, r)), mode="edge")
    out = np.zeros_like(a)
    for i, w in enumerate(k):
        out += w * p[:, i:i + a.shape[1]]
    p = np.pad(out, ((r, r), (0, 0)), mode="edge")
    out = np.zeros_like(a)
    for i, w in enumerate(k):
        out += w * p[i:i + a.shape[0], :]
    return out.astype(np.float32)

def circ_blur(a, r):
    acc = np.zeros_like(a, dtype=np.float32)
    for dy in range(-r, r + 1):
        for dx in range(-r, r + 1):
            acc += np.roll(np.roll(a, dy, axis=0), dx, axis=1)
    return acc / float((2 * r + 1) * (2 * r + 1))

def tile_noise(size, rng, octaves):
    acc = np.zeros((size, size), dtype=np.float32)
    for cells, amp in octaves:
        g = (rng.random((cells, cells)) * 255.0).astype(np.uint8)
        up = np.repeat(np.repeat(g, size // cells, axis=0),
                       size // cells, axis=1).astype(np.float32)
        acc += (circ_blur(up, max(1, size // cells // 3)) / 255.0 - 0.5) * 2.0 * amp
    return acc

def clamp_grade(xs, ys, zs, gmax):
    for _ in range(3):
        for i in range(1, len(xs)):
            ds = math.hypot(xs[i] - xs[i - 1], ys[i] - ys[i - 1])
            if ds < 1e-6:
                continue
            dh = zs[i] - zs[i - 1]
            lim = gmax * ds
            if dh > lim:
                zs[i] = zs[i - 1] + lim
            elif dh < -lim:
                zs[i] = zs[i - 1] - lim
        for i in range(len(xs) - 2, -1, -1):
            ds = math.hypot(xs[i + 1] - xs[i], ys[i + 1] - ys[i])
            if ds < 1e-6:
                continue
            dh = zs[i] - zs[i + 1]
            lim = gmax * ds
            if dh > lim:
                zs[i] = zs[i + 1] + lim
            elif dh < -lim:
                zs[i] = zs[i + 1] - lim
    return zs

def write_tiles(u16, hmap, wx0, wy0, win, hmin, hmax, out_dir):
    """Reparte la heightmap en tiles de TILE_DIM nodos + apron de 1 nodo.

    Cada tile guarda (TILE_DIM+2)^2 u16: el nodo (i,j) real esta en (i+1,j+1)
    del archivo, y el anillo exterior duplica el borde del tile vecino para
    que el C nunca cruce de tile al interpolar (ventana de stencil de 4 nodos
    garantizada dentro del archivo). Cuantizacion GLOBAL hmin/hmax para que
    los tiles sean intercambiables. Devuelve la lista de tiles emitidos.
    """
    tdir = os.path.join(out_dir, "tiles")
    os.makedirs(tdir, exist_ok=True)
    span = int(math.ceil(win / TILE_SIZE))
    emitted = []
    for tz in range(span):
        for tx in range(span):
            x0 = wx0 + tx * TILE_SIZE
            y0 = wy0 + tz * TILE_SIZE
            side = TILE_DIM + 2
            t = np.zeros((side, side), dtype="<u2")
            for dz in range(side):
                gy = int(round((y0 + (dz - 1 + 0.5) * HM_PX - wy0) / HM_PX - 0.5))
                gy = min(max(gy, 0), hmap.shape[0] - 1)
                for dx in range(side):
                    gx = int(round((x0 + (dx - 1 + 0.5) * HM_PX - wx0) / HM_PX - 0.5))
                    gx = min(max(gx, 0), hmap.shape[1] - 1)
                    t[dz, dx] = u16[gy, gx]
            t.tofile(os.path.join(tdir, "tile_%d_%d.u16" % (tx, tz)))
            emitted.append({"tx": tx, "tz": tz, "x0": x0, "z0": y0})
    with open(os.path.join(out_dir, "tiles.bin"), "wb") as f:
        f.write(len(emitted).to_bytes(4, "little"))
        f.write(int(round(TILE_SIZE)).to_bytes(4, "little"))
        f.write(TILE_DIM.to_bytes(4, "little"))
        f.write(int(round(OVERVIEW_PX)).to_bytes(4, "little"))
        ovdim = int(math.ceil(win / OVERVIEW_PX))
        f.write(ovdim.to_bytes(4, "little"))
        for tinfo in emitted:
            f.write(tinfo["tx"].to_bytes(4, "little"))
            f.write(tinfo["tz"].to_bytes(4, "little"))
            f.write(np.float32(tinfo["x0"]).tobytes())
            f.write(np.float32(tinfo["z0"]).tobytes())
        f.write(np.float32(wx0).tobytes())
        f.write(np.float32(wy0).tobytes())
        f.write(np.float32(hmin).tobytes())
        f.write(np.float32(hmax).tobytes())
    return emitted


def write_overview(u16, hmdim, wx0, wy0, win, hmpx, hmin, hmax, out_dir):
    """Malla global de fallback a OVERVIEW_PX m (siempre residente en el C)."""
    img = Image.fromarray(u16)
    ovdim = int(math.ceil(win / OVERVIEW_PX))
    ov = np.asarray(img.resize((ovdim, ovdim), Image.BILINEAR), dtype="<u2")
    ov.tofile(os.path.join(out_dir, "overview.u16"))
    return ovdim


def fuse_shared_corridor(px, py, zs, sres, match_r=24.0, s_gap=300.0,
                         min_run=8, blend=10):
    """Fusion topologica de pases que comparten corredor (12.2).

    Donde un pase posterior (s mayor) queda a < match_r en planta de un pase
    anterior con s-gap > s_gap, el lecho es el mismo (calzada bidireccional):
    la cota del pase posterior adopta la del anterior (interp de vecinos) y
    los extremos del tramo se mezclan con smoothstep de `blend` muestras
    (60 m). Sin esto, dos lechos paralelos a 9-19 m con dz 3-8 m se filtran
    por el gaussiano del tallado y crean un escalon (pendiente fisica local
    ~22% y ribbon 1.5 m en la cara norte de la caldera).
    """
    n = len(zs)
    Z = np.asarray(zs, dtype=np.float64)
    P = np.asarray(list(zip(px, py)), dtype=np.float64)
    S = np.asarray(sres, dtype=np.float64)
    target = np.full(n, np.nan)
    for j in range(n):
        cand = np.where(S[:j] < S[j] - s_gap)[0]
        if len(cand) == 0:
            continue
        d = np.sqrt(((P[cand] - P[j]) ** 2).sum(-1))
        k = int(d.argmin())
        if d[k] < match_r and abs(Z[cand[k]] - Z[j]) > 0.5:
            target[j] = Z[cand[k]]
    have = ~np.isnan(target)
    runs = []
    j = 0
    while j < n:
        if have[j]:
            k = j
            while k + 1 < n and have[k + 1]:
                k += 1
            runs.append((j, k))
            j = k + 1
        else:
            j += 1
    runs = [(a, b) for a, b in runs if b - a + 1 >= min_run]
    if not runs:
        print('fusion corredores: sin tramos compartidos')
        return zs
    out = Z.copy()
    n_merged = 0
    lo_all, hi_all = n, 0
    for a, b in runs:
        # objetivo suavizado a lo largo del tramo (ma5) + relleno de huecos
        seg = target[a:b + 1].copy()
        for q in range(len(seg)):
            if np.isnan(seg[q]):
                seg[q] = seg[q - 1] if q > 0 else Z[a]
        k = 5
        seg = np.asarray(moving_avg(list(seg), k))
        dzmax = float(np.max(np.abs(seg - Z[a:b + 1])))
        # rampa adaptativa: longitud para salvar dzmax a GRADE_MAX
        E = int(min(40, math.ceil(dzmax / (GRADE_MAX * PROFILE_STEP)) + 4))
        lo, hi = max(0, a - E), min(n, b + E + 1)
        lo_all, hi_all = min(lo_all, lo), max(hi_all, hi)
        for q in range(lo, hi):
            if q < a:
                w = 1.0 - (a - q) / float(max(1, E))
            elif q > b:
                w = 1.0 - (q - b) / float(max(1, E))
            else:
                w = 1.0
            w = w * w * (3.0 - 2.0 * w)
            tq = seg[min(max(q - a, 0), len(seg) - 1)]
            out[q] = (1.0 - w) * Z[q] + w * tq
            n_merged += 1
        print('  tramo s=%.0f-%.0f m: dzmax %.1f m, rampa %d muestras'
              % (S[a], S[b], dzmax, E))
    # limitador de grado en las zonas tocadas: |dz| por muestra <= GRADE_MAX
    lim = GRADE_MAX * PROFILE_STEP
    for _ in range(2):
        for q in range(max(1, lo_all), hi_all):
            d = out[q] - out[q - 1]
            if d > lim:
                out[q] = out[q - 1] + lim
            elif d < -lim:
                out[q] = out[q - 1] - lim
        for q in range(min(n - 2, hi_all - 2), lo_all - 2, -1):
            if q < 0:
                break
            d = out[q] - out[q + 1]
            if d > lim:
                out[q] = out[q + 1] + lim
            elif d < -lim:
                out[q] = out[q + 1] - lim
    print('fusion corredores: %d tramos, %d muestras, dz max eliminado %.2f m'
          % (len(runs), n_merged,
             float(np.max(np.abs(out[have] - Z[have]))) if n_merged else 0.0))
    return list(out)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    rng = random.Random(20251204)

    meta = json.load(open(os.path.join(DATA_DIR, "mosaic_meta.json")))
    dem = np.load(os.path.join(DATA_DIR, "mosaic.npy"))
    W, H = meta["W"], meta["H"]
    lat0, lat1, lon0, lon1 = meta["LAT0"], meta["LAT1"], meta["LON0"], meta["LON1"]

    def _ym(la):
        return math.log(math.tan(math.pi / 4.0 + math.radians(la) / 2.0))
    _ym1, _ym0 = _ym(lat1), _ym(lat0)

    def dem_at(x, y):
        lon, lat = local_to_lonlat(x, y)
        fx = (lon - lon0) / (lon1 - lon0) * (W - 1)
        fy = (_ym1 - _ym(lat)) / (_ym1 - _ym0) * (H - 1)
        ix, iy = int(fx), int(fy)
        if ix < 0 or iy < 0 or ix >= W - 1 or iy >= H - 1:
            return None
        tx, ty = fx - ix, fy - iy
        a = dem[iy, ix] * (1 - tx) + dem[iy, ix + 1] * tx
        b = dem[iy + 1, ix] * (1 - tx) + dem[iy + 1, ix + 1] * tx
        v = a * (1 - ty) + b * ty
        return None if v <= -32760 else float(v)

    chain_path = os.environ.get("JPN_CHAIN")
    if chain_path:
        cor = json.load(open(chain_path))
        if "chains" in cor:
            segs = cor["chains"]
        else:
            segs = [cor["main_chain"], cor["onuma_chain"]]
            if "return_chain" in cor:
                segs.append(cor["return_chain"])
        main_ll = list(segs[0])
        for sgi in segs[1:]:
            main_ll = main_ll + sgi[1:]
    else:
        line = json.load(open(os.path.join(DATA_DIR, "akagi_line.json")))
        main_ll = line["main_chain"][::-1]
    main_pts = [lonlat_to_local(lo, la) for lo, la in main_ll]

    roads = []
    osm = json.load(open(os.path.join(DATA_DIR, "osm_roads_raw.json")))
    seen = set()
    for el in osm["elements"]:
        if el["type"] != "way" or "highway" not in el.get("tags", {}):
            continue
        seen.add(el["id"])
        cls = el["tags"]["highway"]
        if cls not in ROAD_CLASSES and cls not in ("track", "path", "service", "living_street"):
            continue
        pts = [lonlat_to_local(g["lon"], g["lat"]) for g in el.get("geometry", [])]
        if len(pts) >= 2:
            roads.append({"id": el["id"], "cls": cls, "pts": pts})

    for f in sorted(glob.glob(os.path.join(DATA_DIR, "town*.osm"))):
        root = ET.parse(f).getroot()
        nodes = {}
        for el in root:
            if el.tag == "node":
                nodes[el.get("id")] = (float(el.get("lon")), float(el.get("lat")))
            elif el.tag == "way":
                tags = {t.get("k"): t.get("v") for t in el.findall("tag")}
                wid = int(el.get("id"))
                if wid in seen or "highway" not in tags:
                    continue
                seen.add(wid)
                cls = tags["highway"]
                pts = [lonlat_to_local(*nodes[nd.get("ref")]) for nd in el.findall("nd")
                       if nd.get("ref") in nodes]
                if len(pts) >= 2:
                    roads.append({"id": wid, "cls": cls, "pts": pts})

    foot = main_pts[0]
    xs = [p[0] for p in main_pts]
    ys = [p[1] for p in main_pts]
    bx0, bx1 = min(xs), max(xs)
    by0, by1 = min(ys), max(ys)
    city_nodes = {}
    city_blds_raw = []
    city_bounds = None
    cbx0 = cby0 = 1e18
    cbx1 = cby1 = -1e18
    for cf in sorted(glob.glob(os.path.join(DATA_DIR, "city_cell*.json"))):
        cel = json.load(open(cf))
        for el in cel.get("elements", []):
            if el.get("type") == "node":
                city_nodes[el["id"]] = (float(el["lon"]), float(el["lat"]))
        for el in cel.get("elements", []):
            if el.get("type") != "way":
                continue
            tags = el.get("tags", {})
            wid = el["id"]
            refs = el.get("nodes", [])
            if "highway" in tags:
                cls = tags["highway"]
                if (cls in ROAD_CLASSES or cls in ("service", "living_street")) \
                        and wid not in seen:
                    pts = [lonlat_to_local(*city_nodes[r]) for r in refs if r in city_nodes]
                    if len(pts) >= 2:
                        seen.add(wid)
                        roads.append({"id": wid, "cls": cls, "pts": pts})
            elif "building" in tags and len(refs) >= 4 and refs[0] == refs[-1]:
                pts = [city_nodes[r] for r in refs[:-1] if r in city_nodes]
                if len(pts) >= 3:
                    try:
                        lv = float(tags.get("building:levels", 2))
                    except ValueError:
                        lv = 2.0
                    city_blds_raw.append((pts, max(1.0, min(6.0, lv)) * 3.1))
        cb = cel.get("bounds")
        if cb:
            x0, y0 = lonlat_to_local(cb["minlon"], cb["maxlat"])
            x1, y1 = lonlat_to_local(cb["maxlon"], cb["minlat"])
            # JPN_CITY_OUT=1 (mundo sin la ciudad, ej. Haruna): las celdas de
            # ciudad no participan del bbox de la ventana; sus vias/edificios
            # se recortan igualmente por clip_pts
            if not os.environ.get("JPN_CITY_OUT"):
                bx0 = min(bx0, x0)
                bx1 = max(bx1, x1)
                by0 = min(by0, y0)
                by1 = max(by1, y1)
            cbx0 = min(cbx0, x0)
            cbx1 = max(cbx1, x1)
            cby0 = min(cby0, y0)
            cby1 = max(cby1, y1)
            city_bounds = True
    print('DEBUG celdas ciudad: %d nodos, %d edificios' % (len(city_nodes), len(city_blds_raw)))
    town_centers = [(foot[0], foot[1], TOWN_R)]
    TOWN2_R = 0.0
    TOWN2_X = TOWN2_Z = 0.0
    if city_blds_raw:
        sx = sy = 0.0
        for pts, _h in city_blds_raw:
            for lo, la in pts:
                sx += lo
                sy += la
        n_b = sum(len(pts) for pts, _h in city_blds_raw)
        TOWN2_X, TOWN2_Z = lonlat_to_local(sx / n_b, sy / n_b)
        TOWN2_R = 1600.0
        town_centers.append((TOWN2_X, TOWN2_Z, TOWN2_R))
        print('DEBUG centro urbano 2: (%.0f, %.0f) r=%.0f m (%d edificios)'
              % (TOWN2_X, TOWN2_Z, TOWN2_R, len(city_blds_raw)))
    MARGIN = 160.0
    min_win = float(os.environ.get("JPN_MIN_WINDOW", 9216.0))
    side = int(math.ceil(max(bx1 - bx0 + 2 * MARGIN,
                             by1 - by0 + 2 * MARGIN, min_win) / 256.0)) * 256
    WIN_SIZE = float(side)
    HM_DIM = side // 8
    cx = (bx0 + bx1) / 2
    cy = (by0 + by1) / 2
    wx0 = cx - WIN_SIZE / 2
    wy0 = cy - WIN_SIZE / 2

    def in_win(x, y, m=CARVE_HALF):
        return wx0 - m <= x <= wx0 + WIN_SIZE + m and wy0 - m <= y <= wy0 + WIN_SIZE + m

    def clip_pts(pts):
        return [p for p in pts if in_win(*p)]

    main_pts_w = clip_pts(main_pts)
    roads = [r for r in roads if len(clip_pts(r["pts"])) >= 2]
    for r in roads:
        r["pts"] = clip_pts(r["pts"])

    def near_town(r):
        for x, y in r["pts"][::3]:
            for (tcx, tcy, tr) in town_centers:
                if math.hypot(x - tcx, y - tcy) < tr * 1.6:
                    return True
        return False

    town_roads = [r for r in roads if r["cls"] in TOWN_CLASSES and near_town(r)]
    mountain_roads = [r for r in roads if r not in town_roads]

    chain_cell = {}
    for idx, (x, y) in enumerate(main_pts_w):
        chain_cell.setdefault((int(x // 32), int(y // 32)), []).append(idx)

    def near_chain(x, y, rad=12.0):
        cx, cz = int(x // 32), int(y // 32)
        r2 = rad * rad
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for k in chain_cell.get((cx + dx, cz + dz), ()):
                    px, py = main_pts_w[k]
                    ddx = px - x
                    ddy = py - y
                    if ddx * ddx + ddy * ddy < r2:
                        return True
        return False

    for r in roads:
        samples = r["pts"][::4]
        if not samples:
            r["dup"] = True
            continue
        hits = sum(1 for x, y in samples if near_chain(x, y))
        r["dup"] = hits / len(samples) > 0.6
    ndup = sum(1 for r in roads if r["dup"])
    town_roads = [r for r in town_roads if not r["dup"]]
    mountain_roads = [r for r in mountain_roads if not r["dup"]]
    print('DEBUG duplicatas de la cadena eliminadas: %d' % ndup)

    gx = wx0 + (np.arange(HM_DIM) + 0.5) * HM_PX
    gy = wy0 + (np.arange(HM_DIM) + 0.5) * HM_PX
    GX, GY = np.meshgrid(gx, gy)
    lon_g = LON0 + GX / M_PER_DEG_LON
    lat_g = LAT1 - GY / M_PER_DEG_LAT
    fx = (lon_g - lon0) / (lon1 - lon0) * (W - 1)
    ym = lambda la: np.log(np.tan(np.pi / 4.0 + np.radians(la) / 2.0))
    fy = (ym(lat1) - ym(lat_g)) / (ym(lat1) - ym(lat0)) * (H - 1)
    ix = np.clip(np.floor(fx).astype(np.int64), 0, W - 2)
    iy = np.clip(np.floor(fy).astype(np.int64), 0, H - 2)
    tx = np.clip(fx - ix, 0.0, 1.0)
    ty = np.clip(fy - iy, 0.0, 1.0)
    dem_f = dem.astype(np.float32)
    a = dem_f[iy, ix] * (1 - tx) + dem_f[iy, ix + 1] * tx
    b = dem_f[iy + 1, ix] * (1 - tx) + dem_f[iy + 1, ix + 1] * tx
    filled = a * (1 - ty) + b * ty
    bad = filled < -32760
    if bad.any():
        valid = filled[~bad]
        med = float(np.median(valid)) if valid.size else 300.0
        filled = filled.copy()
        filled[bad] = med
        for _ in range(24):
            m = filled < -32760
            if not m.any():
                break
            sh = np.zeros_like(filled)
            cnt = np.zeros_like(filled)
            for dj, di in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                src = np.roll(np.roll(filled, dj, axis=0), di, axis=1)
                vm = np.roll(np.roll(~m, dj, axis=0), di, axis=1)
                sh += src * vm
                cnt += vm
            upd = m & (cnt > 0)
            filled[upd] = sh[upd] / cnt[upd]
        filled[filled < -32760] = med
    hnat = blur_f(filled, 1.6)

    profiles = []

    rp = resample(main_pts_w, PROFILE_STEP)
    zs = [dem_at(x, y) or 500.0 for x, y in rp]
    zs = moving_avg(zs, int(round(150.0 / PROFILE_STEP)))
    px = [p[0] for p in rp]
    py = [p[1] for p in rp]
    zs = clamp_grade(px, py, zs, GRADE_MAX)
    P = np.asarray(list(zip(px, py)), dtype=np.float64)
    Z = np.asarray(zs, dtype=np.float64)
    npr = len(P)
    sres = np.arange(npr) * PROFILE_STEP
    disp = np.zeros((npr, 2))
    for _ in range(6):
        P2 = P + disp
        push = np.zeros((npr, 2))
        for i0 in range(0, npr, 256):
            i1 = min(npr, i0 + 256)
            D = np.sqrt(((P2[i0:i1, None, :] - P2[None, :, :]) ** 2).sum(-1))
            far = (np.abs(sres[i0:i1, None] - sres[None, :]) > 40.0) & \
                  (np.abs(Z[i0:i1, None] - Z[None, :]) > 2.0)
            D = np.where(far, D, 1e18)
            j = D.argmin(axis=1)
            dm = D[np.arange(i1 - i0), j]
            dzp = np.abs(Z[i0:i1, None] - Z[None, :])[np.arange(i1 - i0), j]
            need = np.minimum(24.0 + 1.5 * dzp, 64.0)
            idx = np.where(dm < need)[0]
            if len(idx):
                vec = P2[i0 + idx] - P2[j[idx]]
                ln = np.maximum(np.sqrt((vec ** 2).sum(-1)), 1e-6)
                push[i0 + idx] += (((need[idx] - dm[idx]) / ln)[:, None] * vec)
        disp = disp + push
        mag = np.sqrt((disp ** 2).sum(-1))
        over = mag > 60.0
        if over.any():
            disp[over] *= (60.0 / mag[over])[:, None]
        disp[:, 0] = moving_avg(list(disp[:, 0]), 21)
        disp[:, 1] = moving_avg(list(disp[:, 1]), 21)
    px = list(P[:, 0] + disp[:, 0])
    py = list(P[:, 1] + disp[:, 1])
    rp = list(zip(px, py))
    print('perfil principal: %d pts, %.1f km tras auto-distancia (suavizado ma21 por iteracion)'
          % (len(rp), sum(math.hypot(rp[i+1][0]-rp[i][0], rp[i+1][1]-rp[i][1])
                          for i in range(len(rp)-1)) / 1000))
    zs = [dem_at(x, y) or 500.0 for x, y in rp]
    zs = moving_avg(zs, int(round(150.0 / PROFILE_STEP)))
    zs = clamp_grade(px, py, zs, GRADE_MAX)
    zs = fuse_shared_corridor(px, py, zs, sres)
    profiles.append({"cls": "main", "pts": rp, "z": zs, "half": ROAD_HALF,
                     "shoulder": 18.0})

    for r in town_roads + mountain_roads:
        rp = resample(r["pts"], PROFILE_STEP)
        if len(rp) < 2:
            continue
        zs = [dem_at(x, y) or 500.0 for x, y in rp]
        zs = moving_avg(zs, max(4, int(round(70.0 / PROFILE_STEP))))
        profiles.append({"cls": r["cls"], "pts": rp, "z": zs,
                         "half": ROAD_CLASSES.get(r["cls"], {"half": 3.0})["half"],
                         "shoulder": SHOULDER})

    # Cruces con la ruta principal (backlog #6): donde una via secundaria
    # se acerca al lecho principal, adopta su cota con rampa suave; los dos
    # lechos comparten corredor y desaparece el escalon que se veia como
    # "corte" de carretera. Rampa adaptativa: W = dz/12% (35..160 m).
    # (tras main_pr = profiles[0]; ver bloque mas abajo)
    best_d2 = np.full((HM_DIM, HM_DIM), 1e18, dtype=np.float32)
    best_z = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
    main_d2 = np.full((HM_DIM, HM_DIM), 1e18, dtype=np.float32)
    main_z = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
    node_x = wx0 + (np.arange(HM_DIM) + 0.5) * HM_PX
    node_y = wy0 + (np.arange(HM_DIM) + 0.5) * HM_PX
    main_pr = profiles[0]

    mx = np.asarray([p[0] for p in main_pr['pts']], dtype=np.float64)
    my = np.asarray([p[1] for p in main_pr['pts']], dtype=np.float64)
    mz = np.asarray(main_pr['z'], dtype=np.float64)
    n_ajust = 0
    for pr in profiles[1:]:
        sx = np.asarray([p[0] for p in pr['pts']], dtype=np.float64)
        sy = np.asarray([p[1] for p in pr['pts']], dtype=np.float64)
        sz = np.asarray(pr['z'], dtype=np.float64)
        if len(sx) < 2:
            continue
        dmin = np.empty(len(sx), dtype=np.float64)
        jmin = np.empty(len(sx), dtype=np.int64)
        for i0 in range(0, len(sx), 512):
            i1 = min(len(sx), i0 + 512)
            dd = (sx[i0:i1, None] - mx[None, :]) ** 2 + \
                 (sy[i0:i1, None] - my[None, :]) ** 2
            jmin[i0:i1] = dd.argmin(axis=1)
            dmin[i0:i1] = np.sqrt(dd[np.arange(i1 - i0), jmin[i0:i1]])
        zmain = mz[jmin]
        t = np.zeros(len(sx), dtype=np.float64)
        inner = dmin <= 20.0
        t[inner] = 1.0
        outer = ~inner
        W = np.clip(np.abs(zmain[outer] - sz[outer]) / 0.12, 35.0, 160.0)
        t[outer] = np.clip(1.0 - (dmin[outer] - 20.0) / W, 0.0, 1.0)
        t = list(t * t * (3.0 - 2.0 * t))
        t = moving_avg(t, 3)
        pr['z'] = [float(a * (1.0 - b) + c * b)
                   for a, b, c in zip(sz, t, zmain)]
        n_ajust += int((dmin < 24.0).sum())
    print('cruces: %d pts de vias secundarias ajustados a la cota del lecho principal'
          % n_ajust)

    dump_path = os.environ.get("JPN_DUMP_PROFILES")
    if dump_path:
        json.dump(profiles, open(dump_path, "w"), default=float)

    def carve(pr, td2, tz):
        bed = max(pr["half"], 6.0) if pr["cls"] == "main" else pr["half"] + 2.0
        corridor = bed + pr["shoulder"]
        rpx = (np.asarray([p[0] for p in pr["pts"]], dtype=np.float64) - wx0) / HM_PX - 0.5
        rpy = (np.asarray([p[1] for p in pr["pts"]], dtype=np.float64) - wy0) / HM_PX - 0.5
        rpz = np.asarray(pr["z"], dtype=np.float64)
        reach = corridor / HM_PX + 1.0
        is_main = pr is main_pr
        if is_main:
            twz = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
            tws = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
            tks = np.zeros((HM_DIM, HM_DIM), dtype=np.int32)
        for i in range(len(rpx) - 1):
            ax, ay, az = rpx[i], rpy[i], rpz[i]
            bx, by, bz = rpx[i + 1], rpy[i + 1], rpz[i + 1]
            ex, ey = bx - ax, by - ay
            seg2 = ex * ex + ey * ey
            if seg2 < 1e-12:
                continue
            ix0 = int(max(0, math.floor(min(ax, bx) - reach)))
            ix1 = int(min(HM_DIM - 1, math.ceil(max(ax, bx) + reach)))
            iy0 = int(max(0, math.floor(min(ay, by) - reach)))
            iy1 = int(min(HM_DIM - 1, math.ceil(max(ay, by) + reach)))
            if ix1 < ix0 or iy1 < iy0:
                continue
            sx = node_x[ix0:ix1 + 1]
            sy = node_y[iy0:iy1 + 1]
            SX, SY = np.meshgrid(sx, sy)
            t = ((SX - (wx0 + ax * HM_PX)) * (ex * HM_PX) +
                 (SY - (wy0 + ay * HM_PX)) * (ey * HM_PX)) / (seg2 * HM_PX * HM_PX)
            t = np.clip(t, 0.0, 1.0)
            pxw = wx0 + (ax + ex * t) * HM_PX
            pyw = wy0 + (ay + ey * t) * HM_PX
            d2 = (SX - pxw) ** 2 + (SY - pyw) ** 2
            zv = az + (bz - az) * t
            sub = td2[iy0:iy1 + 1, ix0:ix1 + 1]
            updz = tz[iy0:iy1 + 1, ix0:ix1 + 1]
            upd = d2 < sub
            sub[upd] = d2[upd]
            updz[upd] = zv[upd]
            if is_main:
                wseg = np.exp(-d2 / 18.0)
                twz[iy0:iy1 + 1, ix0:ix1 + 1] += wseg * zv
                tws[iy0:iy1 + 1, ix0:ix1 + 1] += wseg
                tks[iy0:iy1 + 1, ix0:ix1 + 1][upd] = i
        # mezcla solo entre segmentos lejanos en arco (ramas de una horquilla):
        # rampa continua en vez de acantilado de 1 celda por cambio de rama
        # mas cercana; los segmentos contiguos (curvas cerradas) no contaminan
        if is_main:
            fwz = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
            fws = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
            for i in range(len(rpx) - 1):
                ax, ay, az = rpx[i], rpy[i], rpz[i]
                bx, by, bz = rpx[i + 1], rpy[i + 1], rpz[i + 1]
                ex, ey = bx - ax, by - ay
                seg2 = ex * ex + ey * ey
                if seg2 < 1e-12:
                    continue
                ix0 = int(max(0, math.floor(min(ax, bx) - reach)))
                ix1 = int(min(HM_DIM - 1, math.ceil(max(ax, bx) + reach)))
                iy0 = int(max(0, math.floor(min(ay, by) - reach)))
                iy1 = int(min(HM_DIM - 1, math.ceil(max(ay, by) + reach)))
                if ix1 < ix0 or iy1 < iy0:
                    continue
                SX, SY = np.meshgrid(node_x[ix0:ix1 + 1], node_y[iy0:iy1 + 1])
                t = ((SX - (wx0 + ax * HM_PX)) * (ex * HM_PX) +
                     (SY - (wy0 + ay * HM_PX)) * (ey * HM_PX)) / (seg2 * HM_PX * HM_PX)
                t = np.clip(t, 0.0, 1.0)
                pxw = wx0 + (ax + ex * t) * HM_PX
                pyw = wy0 + (ay + ey * t) * HM_PX
                d2 = (SX - pxw) ** 2 + (SY - pyw) ** 2
                zv = az + (bz - az) * t
                far = np.abs(i - tks[iy0:iy1 + 1, ix0:ix1 + 1]) * PROFILE_STEP > 40.0
                w2 = np.where(far, np.exp(-d2 / 18.0), 0.0)
                fwz[iy0:iy1 + 1, ix0:ix1 + 1] += w2 * zv
                fws[iy0:iy1 + 1, ix0:ix1 + 1] += w2
            wnear = np.exp(-td2 / 18.0)
            den = wnear + fws
            ok = den > 1e-9
            tz[ok] = ((tz[ok] * wnear[ok] + fwz[ok]) / den[ok]).astype(tz.dtype)

    for pr in profiles:
        if pr is main_pr:
            continue
        carve(pr, best_d2, best_z)
    dnode = np.sqrt(np.maximum(best_d2, 0.0))
    weight = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
    for pr in profiles:
        if pr is main_pr:
            continue
        bed = pr["half"] + 2.0
        corridor = bed + pr["shoulder"]
        zone = dnode <= corridor
        u = np.clip((corridor - dnode[zone]) / pr["shoulder"], 0.0, 1.0)
        wgt = u * u * (3.0 - 2.0 * u)
        weight[zone] = np.maximum(weight[zone], wgt)
    hmap = hnat * (1.0 - weight) + best_z * weight
    carve(main_pr, main_d2, main_z)
    dm = np.sqrt(np.maximum(main_d2, 0.0))
    mbed = 17.0
    mcor = mbed + main_pr["shoulder"]
    mu = np.clip((mcor - dm) / main_pr["shoulder"], 0.0, 1.0)
    mw = mu * mu * (3.0 - 2.0 * mu)
    mw[dm <= mbed] = 1.0
    mzs = blur_f(main_z, 0.6)
    hmap = hmap * (1.0 - mw) + mzs * mw

    low = Image.fromarray(hmap).resize((24, 24), Image.BILINEAR)
    low = np.asarray(low.resize((HM_DIM, HM_DIM), Image.BILINEAR), dtype=np.float32)
    tw = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
    for (tcx, tcy, tr) in town_centers:
        dx = GX - tcx
        dy = GY - tcy
        dist = np.sqrt(dx * dx + dy * dy)
        t = np.clip(1.0 - dist / tr, 0.0, 1.0)
        tw = np.maximum(tw, (t * t * (3.0 - 2.0 * t)).astype(np.float32))
    hmap = hmap * (1.0 - tw * 0.85) + low * (tw * 0.85)

    town_files = sorted(glob.glob(os.path.join(DATA_DIR, "town*.osm")))
    root = ET.parse(town_files[0]).getroot() if town_files else ET.Element("osm")
    nodes = {}
    for el in root:
        if el.tag == "node":
            nodes[el.get("id")] = (float(el.get("lon")), float(el.get("lat")))
    osm_blds = []
    for el in root.findall("way"):
        tags = {t.get("k"): t.get("v") for t in el.findall("tag")}
        nds = [nd.get("ref") for nd in el.findall("nd")]
        if "building" not in tags or nds[0] != nds[-1]:
            continue
        pts = [lonlat_to_local(*nodes[r]) for r in nds[:-1] if r in nodes]
        pts = [(x, y) for x, y in pts if in_win(x, y, -1)]
        if len(pts) >= 3:
            osm_blds.append({"pts": pts, "h": 6.0})
    for pts, h in city_blds_raw:
        pts = [p for p in (lonlat_to_local(lo, la) for lo, la in pts) if in_win(*p, -1)]
        if len(pts) >= 3:
            osm_blds.append({"pts": pts, "h": h})

    proc_blds = []

    pad = Image.fromarray(hmap.copy())
    pdd = ImageDraw.Draw(pad)
    for bl in proc_blds:
        pts = [((x - wx0) / HM_PX, (y - wy0) / HM_PX) for x, y in bl["poly"]]
        zs = []
        for px2, py2 in pts:
            ix = min(HM_DIM - 1, max(0, int(px2)))
            iy = min(HM_DIM - 1, max(0, int(py2)))
            zs.append(float(hmap[iy, ix]))
        zv = sum(zs) / len(zs)
        pdd.polygon(pts, fill=zv)
    for bl in osm_blds:
        pts2 = [((x - wx0) / HM_PX, (y - wy0) / HM_PX) for x, y in bl["pts"]]
        zs = []
        for px2, py2 in pts2:
            ix = min(HM_DIM - 1, max(0, int(px2)))
            iy = min(HM_DIM - 1, max(0, int(py2)))
            zs.append(float(hmap[iy, ix]))
        zv = sum(zs) / len(zs)
        pdd.polygon(pts2, fill=zv)
    padarr = blur_f(np.asarray(pad, dtype=np.float32), 1.0)
    pmask = Image.new("F", (HM_DIM, HM_DIM), 0.0)
    pmd = ImageDraw.Draw(pmask)
    for bl in proc_blds:
        pts = [((x - wx0) / HM_PX, (y - wy0) / HM_PX) for x, y in bl["poly"]]
        pmd.polygon(pts, fill=1.0)
    for bl in osm_blds:
        pts2 = [((x - wx0) / HM_PX, (y - wy0) / HM_PX) for x, y in bl["pts"]]
        pmd.polygon(pts2, fill=1.0)
    pw = np.clip(blur_f(np.asarray(pmask, dtype=np.float32), 1.0) * 1.6, 0.0, 1.0)
    road_w = np.maximum(weight, mw)
    pw = pw * (1.0 - road_w)
    hmap = hmap * (1.0 - pw) + padarr * pw

    mpts = list(zip([p[0] for p in main_pr["pts"]],
                    [p[1] for p in main_pr["pts"]],
                    main_pr["z"]))
    route3 = resample3(mpts, 8.0)
    route = [(p[0], p[1]) for p in route3]

    PLAZA_R = 12.0
    plaza_cx, plaza_cy = route[-1]
    plaza_z = float(main_pr["z"][-1])

    hmin = float(hmap.min())
    hmax = float(hmap.max())
    u16 = np.round((hmap - hmin) / (hmax - hmin) * 65535.0).astype("<u2")
    if not os.environ.get("JPN_NO_MONO"):
        u16.tofile(os.path.join(OUT_DIR, "heightmap.u16"))
    hbmap = hmin + u16.astype(np.float32) / 65535.0 * (hmax - hmin)
    tiles = write_tiles(u16, hmap, wx0, wy0, WIN_SIZE, hmin, hmax, OUT_DIR)
    write_overview(u16, HM_DIM, wx0, wy0, WIN_SIZE, HM_PX, hmin, hmax, OUT_DIR)

    def bh_at(x, y):
        fx = (x - wx0) / HM_PX - 0.5
        fy = (y - wy0) / HM_PX - 0.5
        ix, iy = int(math.floor(fx)), int(math.floor(fy))
        if ix < 0 or iy < 0 or ix >= HM_DIM - 1 or iy >= HM_DIM - 1:
            return hmin
        tx, ty = fx - ix, fy - iy
        h00 = float(hbmap[iy, ix])
        h10 = float(hbmap[iy, ix + 1])
        h01 = float(hbmap[iy + 1, ix])
        h11 = float(hbmap[iy + 1, ix + 1])
        if tx + ty <= 1.0:
            return h00 + (h10 - h00) * tx + (h01 - h00) * ty
        return h11 + (h01 - h11) * (1.0 - tx) + (h10 - h11) * (1.0 - ty)

    rx = [p[0] for p in route]
    ryy = [p[1] for p in route]
    rz = [bh_at(x, y) for x, y in route]
    sarr = [0.0]
    for i in range(1, len(route)):
        sarr.append(sarr[-1] + math.hypot(route[i][0] - route[i - 1][0],
                                          route[i][1] - route[i - 1][1]))
    wall_s = None
    for i, (x, y) in enumerate(route):
        if math.hypot(x - foot[0], y - foot[1]) > WALL_TOWN_DIST:
            wall_s = sarr[i]
            break
    if wall_s is None:
        wall_s = sarr[-1]

    # --- rejilla espacial de TODAS las vias (bug backlog #1): en los cruces
    # las vallas de una via cortan la otra y trancan el paso. Se usa para
    # suprimir valla (visual + colision) a menos de RAIL_CLEAR_R de cualquier
    # OTRA via (perfil distinto).
    RAIL_CLEAR_R = 13.0
    RAIL_CELL = 16.0
    _gx, _gy, _gro = [], [], []
    for _k, _pr in enumerate(profiles):
        _pp = _pr["pts"]
        if len(_pp) < 2:
            continue
        _px = np.array([p[0] for p in _pp], dtype=np.float64)
        _py = np.array([p[1] for p in _pp], dtype=np.float64)
        _gx.append(_px)
        _gy.append(_py)
        _gro.append(np.full(len(_px), _k, dtype=np.int32))
        _seg = np.hypot(np.diff(_px), np.diff(_py))
        for _i in np.nonzero(_seg > 4.0)[0]:
            _m = max(2, int(_seg[_i] / 4.0))
            _t = np.arange(1, _m) / _m
            _gx.append(_px[_i] + (_px[_i + 1] - _px[_i]) * _t)
            _gy.append(_py[_i] + (_py[_i + 1] - _py[_i]) * _t)
            _gro.append(np.full(len(_t), _k, dtype=np.int32))
    gpx = np.concatenate(_gx)
    gpy = np.concatenate(_gy)
    gro = np.concatenate(_gro)
    gkey = ((np.floor(gpx / RAIL_CELL).astype(np.int64) + 2048) << 13) | \
           (np.floor(gpy / RAIL_CELL).astype(np.int64) + 2048)
    gorder = np.argsort(gkey)
    gkey_s = gkey[gorder]

    def near_other_road(x, y, road_id):
        kx = int(math.floor(x / RAIL_CELL)) + 2048
        kz = int(math.floor(y / RAIL_CELL)) + 2048
        r2 = RAIL_CLEAR_R * RAIL_CLEAR_R
        for dkx in (-1, 0, 1):
            for dkz in (-1, 0, 1):
                k = ((kx + dkx) << 13) | (kz + dkz)
                lo = np.searchsorted(gkey_s, k, 'left')
                hi = np.searchsorted(gkey_s, k, 'right')
                if hi <= lo:
                    continue
                idx = gorder[lo:hi]
                sel = gro[idx] != road_id
                if not sel.any():
                    continue
                dx = gpx[idx[sel]] - x
                dy = gpy[idx[sel]] - y
                if float((dx * dx + dy * dy).min()) < r2:
                    return True
        return False
    back = route[max(0, len(route) - 9)]
    gdx, gdz = back[0] - plaza_cx, back[1] - plaza_cy
    gln = math.hypot(gdx, gdz) or 1.0
    gdx, gdz = gdx / gln, gdz / gln

    with open(os.path.join(OUT_DIR, "roads.bin"), "wb") as f:
        f.write(len(route).to_bytes(4, "little"))
        for i in range(len(route)):
            f.write(np.float32(rx[i]).tobytes())
            f.write(np.float32(ryy[i]).tobytes())
            f.write(np.float32(rz[i]).tobytes())
            f.write(np.float32(sarr[i]).tobytes())
            wall = 1 if sarr[i] >= wall_s and \
                not near_other_road(route[i][0], route[i][1], 0) else 0
            f.write(bytes([wall]))

    def bh_rail(x, y):
        fx = (x - wx0) / HM_PX
        fy = (y - wy0) / HM_PX
        if fx < 1.0 or fy < 1.0 or fx > HM_DIM - 2 or fy > HM_DIM - 2:
            return None
        return bh_at(x, y)

    rails_roads = []
    for pr_idx, pr in enumerate(profiles):
        if pr_idx == 0:
            continue
        if pr["cls"] in TOWN_CLASSES:
            continue
        pts = pr["pts"]
        n = len(pts)
        if n < 2:
            continue
        half = pr["half"]
        zs = pr["z"]
        mask = [0] * n
        for j in range(n):
            x, y = pts[j]
            tx = pts[min(n - 1, j + 1)][0] - pts[max(0, j - 1)][0]
            ty = pts[min(n - 1, j + 1)][1] - pts[max(0, j - 1)][1]
            ln = math.hypot(tx, ty)
            if ln < 1e-6:
                continue
            nx, ny = -ty / ln, tx / ln
            z = zs[j]
            for side in (-1, 1):
                h1 = bh_rail(x + nx * (half + 9.0) * side, y + ny * (half + 9.0) * side)
                h2 = bh_rail(x + nx * (half + 16.0) * side, y + ny * (half + 16.0) * side)
                if h1 is None or h2 is None:
                    continue
                if z - h1 > 1.5 and z - h2 > 3.0:
                    mask[j] |= 1 if side < 0 else 2
        for j in range(1, n - 1):
            for b in (1, 2):
                bits = ((mask[j - 1] >> b) & 1) + ((mask[j] >> b) & 1) + \
                       ((mask[j + 1] >> b) & 1)
                if bits >= 2:
                    mask[j] |= (1 << b)
                else:
                    mask[j] &= ~(1 << b)
        for j in range(n):
            if mask[j] and near_other_road(pts[j][0], pts[j][1], pr_idx):
                mask[j] = 0
        if any(mask):
            rails_roads.append((half, pts, zs, mask))
    with open(os.path.join(OUT_DIR, "rails.bin"), "wb") as f:
        f.write(len(rails_roads).to_bytes(4, "little"))
        for half, pts, zs, mask in rails_roads:
            f.write(len(pts).to_bytes(4, "little"))
            f.write(np.float32(half).tobytes())
            for (x, y), z, m in zip(pts, zs, mask):
                f.write(np.float32(x).tobytes())
                f.write(np.float32(y).tobytes())
                f.write(np.float32(z).tobytes())
                f.write(bytes([m]))
    print('rails: %d vias de montana con parapeto (%d pts, %d con valla)'
          % (len(rails_roads), sum(len(r[1]) for r in rails_roads),
             sum(bin(m).count('1') for r in rails_roads for m in r[3])))

    all_blds = []
    for bl in osm_blds:
        base = min(bh_at(x, y) for x, y in bl["pts"])
        all_blds.append({"poly": bl["pts"], "h": bl["h"], "base": base})

    with open(os.path.join(OUT_DIR, "buildings.bin"), "wb") as f:
        f.write(len(all_blds).to_bytes(4, "little"))
        for b in all_blds:
            f.write(len(b["poly"]).to_bytes(4, "little"))
            f.write(np.float32(b["base"]).tobytes())
            f.write(np.float32(b["h"]).tobytes())
            for x, y in b["poly"]:
                f.write(np.float32(x).tobytes())
                f.write(np.float32(y).tobytes())

    import textures_lib
    textures_lib.make_ground().save(
        os.path.join(OUT_DIR, "ground.png"), optimize=True)
    textures_lib.make_road(os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..",
        "assets", "_incoming", "polyhaven", "asphalt_02_diff_1k.jpg")
    ).save(os.path.join(OUT_DIR, "road.png"), optimize=True)
    textures_lib.make_tree().save(
        os.path.join(OUT_DIR, "tree.png"), optimize=True)

    signs = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    sdr = ImageDraw.Draw(signs)
    sdr.ellipse([8, 8, 120, 120], fill=(238, 130, 36, 255))
    sdr.ellipse([14, 14, 114, 114], fill=(96, 116, 130, 255))
    sdr.ellipse([30, 30, 84, 84], fill=(150, 172, 184, 255))
    sdr.ellipse([38, 38, 62, 62], fill=(214, 228, 234, 255))
    sdr.rectangle([8, 136, 72, 200], fill=(32, 74, 135, 255))
    sdr.rectangle([10, 138, 70, 198], outline=(240, 240, 240, 255), width=3)
    sdr.line([(36, 192), (36, 164), (50, 164)], fill=(240, 240, 240, 255), width=9)
    sdr.polygon([(46, 154), (62, 164), (46, 174)], fill=(240, 240, 240, 255))
    sdr.rectangle([80, 136, 144, 200], fill=(32, 74, 135, 255))
    sdr.rectangle([82, 138, 142, 198], outline=(240, 240, 240, 255), width=3)
    sdr.line([(116, 192), (116, 164), (102, 164)], fill=(240, 240, 240, 255), width=9)
    sdr.polygon([(106, 154), (90, 164), (106, 174)], fill=(240, 240, 240, 255))
    sdr.rectangle([8, 208, 136, 240], fill=(232, 180, 32, 255))
    for k in range(4):
        x0 = 18 + k * 30
        sdr.line([(x0, 212), (x0 + 16, 224), (x0, 236)], fill=(30, 30, 30, 255), width=6)
    sgarr = np.asarray(signs).copy()
    sgarr[244:, 0:12] = (150, 150, 150, 255)
    sgarr[244:, 0:12, 3] = 255
    Image.fromarray(sgarr).save(os.path.join(OUT_DIR, "signs.png"), optimize=True)

    sx0, sy0 = route[0]
    ax, ay = route[min(6, len(route) - 1)]
    yaw = math.atan2(ax - sx0, ay - sy0)
    start_y = bh_at(sx0, sy0)

    hdr = "#ifndef JAPON_META_H\n#define JAPON_META_H\n\n"
    hdr += "#define JPN_WIN_X0 %.2ff\n" % wx0
    hdr += "#define JPN_WIN_Z0 %.2ff\n" % wy0
    hdr += "#define JPN_WIN_SIZE %.2ff\n" % WIN_SIZE
    hdr += "#define JPN_HM_DIM %d\n" % HM_DIM
    hdr += "#define JPN_HM_PX %.4ff\n" % HM_PX
    hdr += "#define JPN_HMIN %.3ff\n" % hmin
    hdr += "#define JPN_HMAX %.3ff\n" % hmax
    hdr += "#define JPN_START_X %.2ff\n" % sx0
    hdr += "#define JPN_START_Y %.2ff\n" % start_y
    hdr += "#define JPN_START_Z %.2ff\n" % sy0
    hdr += "#define JPN_START_YAW %.4ff\n" % yaw
    hdr += "#define JPN_ROAD_HALF %.2ff\n" % ROAD_HALF
    hdr += "#define JPN_WALL_MARGIN 1.15f\n"
    hdr += "#define JPN_TOWN_X %.2ff\n" % foot[0]
    hdr += "#define JPN_TOWN_Z %.2ff\n" % foot[1]
    hdr += "#define JPN_TOWN_R %.2ff\n" % TOWN_R
    hdr += "#define JPN_TOWN2_X %.2ff\n" % (TOWN2_X if TOWN2_R > 0.0 else -1e6)
    hdr += "#define JPN_TOWN2_Z %.2ff\n" % (TOWN2_Z if TOWN2_R > 0.0 else -1e6)
    hdr += "#define JPN_TOWN2_R %.2ff\n" % TOWN2_R
    hdr += "#define JPN_CHUNK_N %d\n" % int(WIN_SIZE // 256)
    hdr += "#define JPN_HASH_DIM %d\n" % (int(WIN_SIZE // 32) + 1)
    hdr += "#define JPN_PLAZA_X %.2ff\n" % plaza_cx
    hdr += "#define JPN_PLAZA_Z %.2ff\n" % plaza_cy
    hdr += "#define JPN_PLAZA_R %.2ff\n" % PLAZA_R
    hdr += "#define JPN_PLAZA_GX %.4ff\n" % gdx
    hdr += "#define JPN_PLAZA_GZ %.4ff\n" % gdz
    hdr += "\n#endif\n"
    open(os.path.join(OUT_DIR, "japon_meta.h"), "w").write(hdr)

    info = {
        "ventana_metros": WIN_SIZE, "heightmap": {"dim": HM_DIM, "px_m": HM_PX,
                                                  "hmin_m": hmin, "hmax_m": hmax},
        "chunks": {"n": int(WIN_SIZE // 256), "lado_m": 256},
        "mirador_cima": {"x": plaza_cx, "z": plaza_cy, "radio_m": PLAZA_R,
                         "cota_m": plaza_z, "gate_dir": [gdx, gdz]},
        "celdas_ciudad": {"edificios_osm": sum(1 for b in osm_blds if b["h"] != 6.0)},
        "origen_lonlat": list(local_to_lonlat(wx0, wy0)),
        "ruta_principal": {"puntos": len(route), "largo_m": sarr[-1],
                           "cota_pie_m": rz[0], "cota_cima_m": rz[-1],
                           "pendiente_media": (rz[-1] - rz[0]) / sarr[-1]},
        "carreteras_talladas": len(profiles) + 1,
        "edificios": {"osm": len(osm_blds), "procedurales": len(proc_blds),
                      "total": len(all_blds)},
        "muro_desde_m": wall_s,
        "tiles": {"n": len(tiles), "lado_m": TILE_SIZE, "dim_nodos": TILE_DIM,
                  "apron_nodos": 1, "overview_px_m": OVERVIEW_PX},
        "inicio": {"x": sx0, "z": sy0, "y": start_y, "yaw": yaw},
        "texturas": {"ground_tile_px": 512, "road_px": [256, 512],
                     "wall_px": 128, "tree_px": 256, "signs_px": 256,
                     "ground_town_px": 512,
                     "modo": "ground en tiling + vertex color por altitud/pendiente; variante urbana ground_town.png (seed 14) por chunk dentro de TOWN2_R"},
        "proyeccion": "x=(lon-139.06)*111320*cos(36.5deg), z=(36.58-lat)*111320",
    }
    json.dump(info, open(os.path.join(OUT_DIR, "meta.json"), "w"), indent=2, ensure_ascii=False)

    arr = u16.astype(np.float32) / 65535.0
    ls = np.gradient(arr, axis=0) * 3 + np.gradient(arr, axis=1) * 3
    shade = np.clip(0.55 + ls * 2.2, 0, 1)
    vis = (arr * shade * 255).astype(np.uint8)
    Image.fromarray(vis).save(os.path.join(OUT_DIR, "preview.png"))
    prev = Image.fromarray(vis).convert("RGB")
    pdw = ImageDraw.Draw(prev)
    for i in range(1, len(route)):
        pdw.line([((route[i - 1][0] - wx0) / HM_PX, (route[i - 1][1] - wy0) / HM_PX),
                  ((route[i][0] - wx0) / HM_PX, (route[i][1] - wy0) / HM_PX)],
                 fill=(220, 60, 50), width=2)
    prev.save(os.path.join(OUT_DIR, "preview.png"))

    print("ventana origen m: %.0f, %.0f | h %.0f-%.0f m" % (wx0, wy0, hmin, hmax))
    print("ruta: %d pts, %.1f km, %.0f -> %.0f m, muro desde %.0f m"
          % (len(route), sarr[-1] / 1000, rz[0], rz[-1], wall_s))
    print("carreteras talladas: %d | edificios: %d osm + %d proc"
          % (len(profiles) + 1, len(osm_blds), len(proc_blds)))
    print("tiles: %d de %d m (%d nodos + apron 1), overview a %.0f m"
          % (len(tiles), TILE_SIZE, TILE_DIM, OVERVIEW_PX))

if __name__ == "__main__":
    main()
