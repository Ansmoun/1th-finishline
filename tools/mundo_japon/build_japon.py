#!/usr/bin/env python3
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

WIN_SIZE = 6656.0
HM_DIM = 832
HM_PX = 8.0
TEX_DIM = 2048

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
    cx = (min(xs) + max(xs)) / 2
    cy = (min(ys) + max(ys)) / 2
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
    profiles.append({"cls": "main", "pts": rp, "z": zs, "half": ROAD_HALF})

    for r in town_roads + mountain_roads:
        rp = resample(r["pts"], PROFILE_STEP)
        if len(rp) < 2:
            continue
        zs = [dem_at(x, y) or 500.0 for x, y in rp]
        zs = moving_avg(zs, max(4, int(round(70.0 / PROFILE_STEP))))
        profiles.append({"cls": r["cls"], "pts": rp, "z": zs,
                         "half": ROAD_CLASSES.get(r["cls"], {"half": 3.0})["half"]})

    pimg = Image.fromarray(hnat.copy())
    mimg = Image.new("F", (HM_DIM, HM_DIM), 0.0)
    pd = ImageDraw.Draw(pimg)
    md = ImageDraw.Draw(mimg)
    for pr in profiles:
        pts = [((p[0] - wx0) / HM_PX, (p[1] - wy0) / HM_PX) for p in pr["pts"]]
        wid = max(2, int(round(2 * (pr["half"] + SHOULDER) / HM_PX)))
        for i in range(len(pts) - 1):
            zv = (pr["z"][i] + pr["z"][i + 1]) * 0.5
            pd.line([pts[i], pts[i + 1]], fill=zv, width=wid)
            md.line([pts[i], pts[i + 1]], fill=1.0, width=wid)
    prow = blur_f(np.asarray(pimg, dtype=np.float32), 1.2)
    mask = blur_f(np.asarray(mimg, dtype=np.float32), 1.2)
    weight = np.clip(mask * 1.9, 0.0, 1.0)
    weight = weight * weight * (3.0 - 2.0 * weight)
    hmap = hnat * (1.0 - weight) + prow * weight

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
            osm_blds.append(pts)

    road_pts = []
    for pr in profiles:
        for p in pr["pts"]:
            road_pts.append((p[0], p[1], pr["half"]))

    def road_dist(x, y):
        best = 1e9
        for rx, ry, rh in road_pts:
            d = math.hypot(x - rx, y - ry) - rh
            if d < best:
                best = d
        return best

    proc_blds = []
    for pr in profiles:
        if pr["cls"] not in TOWN_CLASSES:
            continue
        rp = pr["pts"]
        gap = 13 if pr["cls"] != "service" else 22
        acc = 0
        i = 0
        while i < len(rp) - 1:
            i += max(1, int(round(gap / PROFILE_STEP)))
            if i >= len(rp):
                break
            if acc > 140:
                break
            x, y = rp[i]
            if math.hypot(x - foot[0], y - foot[1]) > TOWN_R:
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
    for pts in osm_blds:
        pts2 = [((x - wx0) / HM_PX, (y - wy0) / HM_PX) for x, y in pts]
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
    for pts in osm_blds:
        pts2 = [((x - wx0) / HM_PX, (y - wy0) / HM_PX) for x, y in pts]
        pmd.polygon(pts2, fill=1.0)
    pw = np.clip(blur_f(np.asarray(pmask, dtype=np.float32), 1.0) * 1.6, 0.0, 1.0)
    hmap = hmap * (1.0 - pw) + padarr * pw

    hmin = float(hmap.min())
    hmax = float(hmap.max())
    u16 = np.round((hmap - hmin) / (hmax - hmin) * 65535.0).astype("<u2")
    u16.tofile(os.path.join(OUT_DIR, "heightmap.u16"))

    main_pr = profiles[0]
    mpts = list(zip([p[0] for p in main_pr["pts"]],
                    [p[1] for p in main_pr["pts"]],
                    main_pr["z"]))
    route = resample([(p[0], p[1]) for p in mpts], 8.0)
    zsrc = mpts
    rz = []
    j = 0
    for x, y in route:
        while j < len(zsrc) - 2 and math.hypot(zsrc[j + 1][0] - x, zsrc[j + 1][1] - y) < \
                math.hypot(zsrc[j][0] - x, zsrc[j][1] - y):
            j += 1
        rz.append(zsrc[j][2])
    rx = [p[0] for p in route]
    ryy = [p[1] for p in route]
    rz = clamp_grade(rx, ryy, rz, GRADE_MAX)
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

    with open(os.path.join(OUT_DIR, "roads.bin"), "wb") as f:
        f.write(len(route).to_bytes(4, "little"))
        for i in range(len(route)):
            f.write(np.float32(rx[i]).tobytes())
            f.write(np.float32(ryy[i]).tobytes())
            f.write(np.float32(rz[i]).tobytes())
            f.write(np.float32(sarr[i]).tobytes())
            f.write(bytes([1 if sarr[i] >= wall_s else 0]))

    def bh_at(x, y):
        fx = (x - wx0) / HM_PX - 0.5
        fy = (y - wy0) / HM_PX - 0.5
        ix, iy = int(math.floor(fx)), int(math.floor(fy))
        if ix < 0 or iy < 0 or ix >= HM_DIM - 1 or iy >= HM_DIM - 1:
            return hmin
        tx, ty = fx - ix, fy - iy
        a = hmap[iy, ix] * (1 - tx) + hmap[iy, ix + 1] * tx
        b = hmap[iy + 1, ix] * (1 - tx) + hmap[iy + 1, ix + 1] * tx
        return float(a * (1 - ty) + b * ty)

    all_blds = []
    for pts in osm_blds:
        base = min(bh_at(x, y) for x, y in pts)
        all_blds.append({"poly": pts, "h": 6.0, "base": base})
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
    hdr += "\n#endif\n"
    open(os.path.join(OUT_DIR, "japon_meta.h"), "w").write(hdr)

    info = {
        "ventana_metros": 6144, "heightmap": {"dim": HM_DIM, "px_m": HM_PX,
                                              "hmin_m": hmin, "hmax_m": hmax},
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
