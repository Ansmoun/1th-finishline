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
TEX_DIM = 3072

ROAD_HALF = 4.0
SHOULDER = 9.0
CARVE_HALF = ROAD_HALF + SHOULDER
GRADE_MAX = 0.12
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

def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    rng = random.Random(20251204)

    meta = json.load(open(os.path.join(DATA_DIR, "mosaic_meta.json")))
    dem = np.load(os.path.join(DATA_DIR, "mosaic.npy"))
    W, H = meta["W"], meta["H"]
    lat0, lat1, lon0, lon1 = meta["LAT0"], meta["LAT1"], meta["LON0"], meta["LON1"]

    def dem_at(x, y):
        lon, lat = local_to_lonlat(x, y)
        fx = (lon - lon0) / (lon1 - lon0) * (W - 1)
        fy = (lat1 - lat) / (lat1 - lat0) * (H - 1)
        ix, iy = int(fx), int(fy)
        if ix < 0 or iy < 0 or ix >= W - 1 or iy >= H - 1:
            return None
        tx, ty = fx - ix, fy - iy
        a = dem[iy, ix] * (1 - tx) + dem[iy, ix + 1] * tx
        b = dem[iy + 1, ix] * (1 - tx) + dem[iy + 1, ix + 1] * tx
        v = a * (1 - ty) + b * ty
        return None if v <= -32760 else float(v)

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

    for f in ("town_raw.osm", "town2.osm"):
        root = ET.parse(os.path.join(DATA_DIR, f)).getroot()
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
            bx0 = min(bx0, x0)
            bx1 = max(bx1, x1)
            by0 = min(by0, y0)
            by1 = max(by1, y1)
            city_bounds = True
    print('DEBUG celdas ciudad: %d nodos, %d edificios' % (len(city_nodes), len(city_blds_raw)))
    MARGIN = 160.0
    side = int(math.ceil(max(bx1 - bx0 + 2 * MARGIN,
                             by1 - by0 + 2 * MARGIN, 9216.0) / 256.0)) * 256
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
            if math.hypot(x - foot[0], y - foot[1]) < TOWN_R * 1.6:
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
    fy = (lat1 - lat_g) / (lat1 - lat0) * (H - 1)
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

    PROFILE_STEP = 6.0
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
    disp[:, 0] = moving_avg(list(disp[:, 0]), 3)
    disp[:, 1] = moving_avg(list(disp[:, 1]), 3)
    px = list(P[:, 0] + disp[:, 0])
    py = list(P[:, 1] + disp[:, 1])
    rp = list(zip(px, py))
    zs = [dem_at(x, y) or 500.0 for x, y in rp]
    zs = moving_avg(zs, int(round(150.0 / PROFILE_STEP)))
    zs = clamp_grade(px, py, zs, GRADE_MAX)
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

    best_d2 = np.full((HM_DIM, HM_DIM), 1e18, dtype=np.float32)
    best_z = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
    main_d2 = np.full((HM_DIM, HM_DIM), 1e18, dtype=np.float32)
    main_z = np.zeros((HM_DIM, HM_DIM), dtype=np.float32)
    node_x = wx0 + (np.arange(HM_DIM) + 0.5) * HM_PX
    node_y = wy0 + (np.arange(HM_DIM) + 0.5) * HM_PX
    main_pr = profiles[0]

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
    dx = GX - foot[0]
    dy = GY - foot[1]
    dist = np.sqrt(dx * dx + dy * dy)
    tw = np.clip(1.0 - dist / TOWN_R, 0.0, 1.0)
    tw = tw * tw * (3.0 - 2.0 * tw)
    hmap = hmap * (1.0 - tw * 0.85) + low * (tw * 0.85)

    root = ET.parse(os.path.join(DATA_DIR, "town_raw.osm")).getroot()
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

    road_pts = []
    for pr in profiles:
        for p in pr["pts"]:
            road_pts.append((p[0], p[1], pr["half"]))
    RD_CELL = 16.0
    rd_hash = {}
    for rx, ry, rh in road_pts:
        rd_hash.setdefault((int(rx // RD_CELL), int(ry // RD_CELL)), []).append((rx, ry, rh))

    def road_dist(x, y):
        best = 1e9
        kx, ky = int(x // RD_CELL), int(y // RD_CELL)
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                for rx, ry, rh in rd_hash.get((kx + dx, ky + dy), ()):
                    d = math.hypot(x - rx, y - ry) - rh
                    if d < best:
                        best = d
        return best

    proc_blds = []
    PROC_CAP = 2400
    for pr in profiles:
        if pr["cls"] not in TOWN_CLASSES or len(proc_blds) >= PROC_CAP:
            continue
        rp = pr["pts"]
        zp = pr["z"]
        gap = 13 if pr["cls"] != "service" else 22
        acc = 0
        i = 0
        while i < len(rp) - 1:
            i += max(1, int(round(gap / PROFILE_STEP)))
            if i >= len(rp):
                break
            if acc > 140 or len(proc_blds) >= PROC_CAP:
                break
            x, y = rp[i]
            ia = max(0, i - 3)
            ib = min(len(zp) - 1, i + 3)
            dslope = PROFILE_STEP * (ib - ia)
            if dslope < 1e-6 or abs(zp[ib] - zp[ia]) / dslope > 0.22:
                continue
            ax, ay = rp[max(0, i - 4)]
            bx, by = rp[min(len(rp) - 1, i + 4)]
            tx, ty = bx - ax, by - ay
            ln = math.hypot(tx, ty)
            if ln < 1e-6:
                continue
            tx, ty = tx / ln, ty / ln
            for side in (-1, 1):
                if rng.random() > 0.62:
                    continue
                off = 11.0 + rng.random() * 5.0
                cx2 = x + (-ty) * off * side
                cy2 = y + tx * off * side
                if road_dist(cx2, cy2) < 6.0:
                    continue
                w = 6.5 + rng.random() * 4.5
                d = 5.5 + rng.random() * 4.0
                ang = math.atan2(ty, tx)
                ca, sa = math.cos(ang), math.sin(ang)
                corners = []
                ok = True
                for sx in (-1, 1):
                    for sy in (-1, 1):
                        lx = w / 2 * sx
                        ly = d / 2 * sy
                        corners.append((cx2 + ca * lx - sa * ly, cy2 + sa * lx + ca * ly))
                for cxx, cyy in corners:
                    if not (wx0 + 8 <= cxx <= wx0 + WIN_SIZE - 8 and
                            wy0 + 8 <= cyy <= wy0 + WIN_SIZE - 8):
                        ok = False
                        break
                if not ok:
                    continue
                overlap = False
                for b in proc_blds:
                    if math.hypot(b["cx"] - cx2, b["cy"] - cy2) < (b["r"] + max(w, d) * 0.75):
                        overlap = True
                        break
                if overlap:
                    continue
                levels = 1 if rng.random() < 0.55 else (2 if rng.random() < 0.85 else 3)
                proc_blds.append({
                    "cx": cx2, "cy": cy2, "r": max(w, d),
                    "poly": corners, "h": levels * (3.0 + rng.random() * 0.6),
                    "src": "proc",
                })
                acc += 1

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
    u16.tofile(os.path.join(OUT_DIR, "heightmap.u16"))
    hbmap = hmin + u16.astype(np.float32) / 65535.0 * (hmax - hmin)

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
            wall = 1 if sarr[i] >= wall_s else 0
            f.write(bytes([wall]))

    all_blds = []
    for bl in osm_blds:
        base = min(bh_at(x, y) for x, y in bl["pts"])
        all_blds.append({"poly": bl["pts"], "h": bl["h"], "base": base})
    for bl in proc_blds:
        all_blds.append({"poly": bl["poly"], "h": bl["h"], "base": bh_at(bl["cx"], bl["cy"])})

    with open(os.path.join(OUT_DIR, "buildings.bin"), "wb") as f:
        f.write(len(all_blds).to_bytes(4, "little"))
        for b in all_blds:
            f.write(len(b["poly"]).to_bytes(4, "little"))
            f.write(np.float32(b["base"]).tobytes())
            f.write(np.float32(b["h"]).tobytes())
            for x, y in b["poly"]:
                f.write(np.float32(x).tobytes())
                f.write(np.float32(y).tobytes())

    tex = Image.new("RGB", (TEX_DIM, TEX_DIM))
    tsc = TEX_DIM / WIN_SIZE
    gyv = np.clip((hmap - hmin) / max(hmax - hmin, 1.0), 0.0, 1.0)
    sy = np.gradient(hmap, HM_PX, axis=0)
    sx = np.gradient(hmap, HM_PX, axis=1)
    slope = np.sqrt(sx * sx + sy * sy)
    base = np.zeros((HM_DIM, HM_DIM, 3), dtype=np.float32)
    grass = np.array([84, 124, 66], dtype=np.float32)
    forest = np.array([48, 84, 48], dtype=np.float32)
    rock = np.array([118, 108, 96], dtype=np.float32)
    dry = np.array([126, 120, 86], dtype=np.float32)
    fg = np.clip((gyv - 0.35) / 0.30, 0.0, 1.0)[:, :, None]
    base[:] = grass * (1 - fg) + forest * fg
    fr = np.clip((slope - 0.45) / 0.35, 0.0, 1.0) * np.clip((gyv - 0.2) / 0.4, 0.0, 1.0)
    fr = fr[:, :, None]
    base[:] = base * (1 - fr) + rock * fr
    tw2 = tw[:, :, None]
    base[:] = base * (1 - tw2) + dry * tw2
    noise = (np.random.default_rng(7).random((HM_DIM, HM_DIM, 1)) - 0.5) * 22.0
    base = np.clip(base + noise, 0, 255).astype(np.uint8)
    tex = Image.fromarray(base).resize((TEX_DIM, TEX_DIM), Image.BILINEAR).convert("RGB")
    td = ImageDraw.Draw(tex)

    for bl in all_blds:
        pts = [((x - wx0) * tsc, (y - wy0) * tsc) for x, y in bl["poly"]]
        td.polygon(pts, fill=(70, 70, 72))

    for pr in profiles:
        wid = max(2, int(round(2 * max(pr["half"], 3.5) * 1.25 * tsc)))
        col = (58, 58, 61) if pr["cls"] == "main" else (62, 62, 65)
        pts = [((p[0] - wx0) * tsc, (p[1] - wy0) * tsc) for p in pr["pts"]]
        td.line(pts, fill=col, width=wid, joint="curve")

    dash = [(196, 178, 96), (208, 202, 160)]
    for pr in profiles:
        if pr["cls"] not in ("main", "tertiary", "primary"):
            continue
        pts = pr["pts"]
        i = 0
        while i < len(pts) - 1:
            a = pts[i]
            b = pts[i + 1]
            if (i // 2) % 2 == 0:
                pa = ((a[0] - wx0) * tsc, (a[1] - wy0) * tsc)
                pb = ((b[0] - wx0) * tsc, (b[1] - wy0) * tsc)
                td.line([pa, pb], fill=dash[0], width=max(1, int(round(0.5 * tsc))))
            i += 2

    tex.save(os.path.join(OUT_DIR, "ground.png"), optimize=True)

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
        "inicio": {"x": sx0, "z": sy0, "y": start_y, "yaw": yaw},
        "textura": {"dim": TEX_DIM, "px_m": WIN_SIZE / TEX_DIM},
        "proyeccion": "x=(lon-139.06)*111320*cos(36.5deg), z=(36.58-lat)*111320",
    }
    json.dump(info, open(os.path.join(OUT_DIR, "meta.json"), "w"), indent=2, ensure_ascii=False)

    arr = u16.astype(np.float32) / 65535.0
    ls = np.gradient(arr, axis=0) * 3 + np.gradient(arr, axis=1) * 3
    shade = np.clip(0.55 + ls * 2.2, 0, 1)
    vis = (arr * shade * 255).astype(np.uint8)
    Image.fromarray(vis).save(os.path.join(OUT_DIR, "preview.png"))
    timg = Image.open(os.path.join(OUT_DIR, "ground.png"))
    visimg = Image.fromarray(vis).resize((TEX_DIM, TEX_DIM), Image.BILINEAR)
    prev = Image.blend(timg.convert("L"), visimg, 0.45).convert("RGB")
    pdw = ImageDraw.Draw(prev)
    for i in range(1, len(route)):
        pdw.line([((route[i - 1][0] - wx0) * tsc, (route[i - 1][1] - wy0) * tsc),
                  ((route[i][0] - wx0) * tsc, (route[i][1] - wy0) * tsc)],
                 fill=(220, 60, 50), width=2)
    prev.save(os.path.join(OUT_DIR, "preview.png"))

    print("ventana origen m: %.0f, %.0f | h %.0f-%.0f m" % (wx0, wy0, hmin, hmax))
    print("ruta: %d pts, %.1f km, %.0f -> %.0f m, muro desde %.0f m"
          % (len(route), sarr[-1] / 1000, rz[0], rz[-1], wall_s))
    print("carreteras talladas: %d | edificios: %d osm + %d proc"
          % (len(profiles) + 1, len(osm_blds), len(proc_blds)))

if __name__ == "__main__":
    main()
