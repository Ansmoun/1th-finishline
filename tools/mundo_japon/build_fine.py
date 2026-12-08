#!/usr/bin/env python3
"""Capa fina de 4 m para el mundo japon (backlog 1 del handover 9b).

Construye assets/mundo_japon/fine.bin: una reticula (s,t) a lo largo de la
ruta tallada (s = arco desde roads.bin, paso 4 m; t = lateral -96..+96 m,
paso 4 m) con DELTAS i16 (escala 0.01 m) que el C suma a la altura base:

    h = base_final(x, z) + delta(s, t)

El delta = w * (DEM z15 - base_final_C). w vale 0 dentro del corredor
tallado de CUALQUIER via (protege la tautologia lecho==fisica bit a bit),
rampa hasta 1 fuera, y vuelve a 0 en los bordes del strip y en los extremos
de la ruta. El lookup C es mundo->(s,t) via RoadQuery (hash CSR existente).

Uso:
  1) build_japon.py con JPN_DUMP_PROFILES (profiles de todas las vias talladas)
  2) python3 build_fine.py   (descarga z15, llama base_dump, escribe fine.bin)
"""
import json
import math
import os
import struct
import subprocess
import sys
import urllib.request

import numpy as np
from scipy.spatial import cKDTree
from PIL import Image

DATA_DIR = os.environ.get("JPN_DATA_DIR", "/workspace/akagi-cache")
ASSET_DIR = os.environ.get("JPN_ASSET_DIR", "assets/mundo_japon")
T15_DIR = os.path.join(DATA_DIR, "dem15")

DS = 4.0
T0, T1, DT = -96.0, 96.0, 4.0
PROTECT_MARGIN = 4.0
PROTECT_RAMP = 14.0
T_FULL, T_ZERO = 60.0, 24.0
EDGE_RAMP = 8.0
END_RAMP = 64.0
DELTA_SCALE = 0.01
DELTA_CLIP = 10.0


def read_roads(path):
    with open(path, "rb") as f:
        n, version = struct.unpack("<II", f.read(8))
        assert version == 2002, "roads.bin v2 esperado (rec 26 bytes, s en metros)"
        recs = []
        for _ in range(n):
            x, z, y, s = struct.unpack("<4f", f.read(16))
            wall, flags = struct.unpack("<2B", f.read(2))
            f.read(8)
            recs.append((x, z, y, s, wall))
    return recs


def fetch_z15(bbox_lonlat):
    lon0, lat0, lon1, lat1 = bbox_lonlat

    def lonlat_to_tile(lon, lat, z=15):
        n = 2 ** z
        xt = (lon + 180.0) / 360.0 * n
        ym = math.log(math.tan(math.pi / 4.0 + math.radians(lat) / 2.0))
        yt = (1.0 - ym / math.pi) / 2.0 * n
        return xt, yt

    x0t, y0t = lonlat_to_tile(lon0, lat1)
    x1t, y1t = lonlat_to_tile(lon1, lat0)
    tx0, tx1 = int(x0t), int(x1t)
    ty0, ty1 = int(y0t), int(y1t)
    os.makedirs(T15_DIR, exist_ok=True)
    tiles = {}
    for ty in range(ty0, ty1 + 1):
        for tx in range(tx0, tx1 + 1):
            p = os.path.join(T15_DIR, "%d_%d.png" % (tx, ty))
            if not os.path.exists(p):
                url = ("https://s3.amazonaws.com/elevation-tiles-prod/"
                       "terrarium/15/%d/%d.png" % (tx, ty))
                req = urllib.request.Request(url, headers={"User-Agent": "1th-finishline"})
                with urllib.request.urlopen(req, timeout=30) as r:
                    data = r.read()
                with open(p, "wb") as f:
                    f.write(data)
            tiles[(tx, ty)] = np.array(Image.open(p)).astype(np.float32)
    n = 2 ** 15
    tile_span = 360.0 / n

    def sample(lon, lat):
        xt, yt = lonlat_to_tile(lon, lat)
        tx, ty = int(xt), int(yt)
        t = tiles.get((tx, ty))
        if t is None:
            return 0.0
        h = t.shape[0]
        fx = (xt - tx) * h
        fy = (yt - ty) * h
        ix, iy = int(fx), int(fy)
        if ix >= h - 1:
            ix = h - 2
        if iy >= h - 1:
            iy = h - 2
        if ix < 0:
            ix = 0
        if iy < 0:
            iy = 0
        dxp, dyp = fx - ix, fy - iy
        a = t[iy, ix, 0] * 256 + t[iy, ix, 1] + t[iy, ix, 2] / 256 - 32768
        b = t[iy, ix + 1, 0] * 256 + t[iy, ix + 1, 1] + t[iy, ix + 1, 2] / 256 - 32768
        c = t[iy + 1, ix, 0] * 256 + t[iy + 1, ix, 1] + t[iy + 1, ix, 2] / 256 - 32768
        d = t[iy + 1, ix + 1, 0] * 256 + t[iy + 1, ix + 1, 1] + t[iy + 1, ix + 1, 2] / 256 - 32768
        top = a * (1 - dxp) + b * dxp
        bot = c * (1 - dxp) + d * dxp
        return float(top * (1 - dyp) + bot * dyp)

    return sample, (tx1 - tx0 + 1) * (ty1 - ty0 + 1)


def main():
    recs = read_roads(os.path.join(ASSET_DIR, "roads.bin"))
    xs = np.array([r[0] for r in recs])
    zs = np.array([r[1] for r in recs])
    ss = np.array([r[3] for r in recs])
    s_len = float(ss[-1])
    print("ruta: %d pts, %.1f m" % (len(recs), s_len))

    LON0, LAT1 = 139.06, 36.58
    m_per_deg_lon = 111320.0 * math.cos(math.radians(36.5))

    def local_to_lonlat(x, y):
        return LON0 + x / m_per_deg_lon, LAT1 - y / 111320.0

    pad = abs(T1) + 30.0
    lons, lats = [], []
    for x, z in ((xs.min() - pad, zs.min() - pad), (xs.max() + pad, zs.max() + pad)):
        lo, la = local_to_lonlat(x, z)
        lons.append(lo)
        lats.append(la)
    bbox = (min(lons), min(lats), max(lons), max(lats))
    sample_z15, ntiles = fetch_z15(bbox)
    print("z15: %d tiles descargados/cacheados" % ntiles)

    prof_path = os.environ.get(
        "JPN_PROFILES", os.path.join(DATA_DIR, "profiles_dump_corredor.json"))
    profs = json.load(open(prof_path))
    pts_all = []
    rad_all = []
    for pr in profs:
        p = pr["pts"]
        if len(p) < 2:
            continue
        for i in range(len(p)):
            pts_all.append(p[i])
            if pr["cls"] == "main":
                rad_all.append(6.0 + 18.0)
            else:
                rad_all.append(pr.get("half", 3.0) + 2.0 + pr.get("shoulder", 9.0))
    tree = cKDTree(np.array(pts_all))
    rads = np.array(rad_all)
    print("proteccion: %d pts tallados, radio %0.1f-%0.1f m"
          % (len(pts_all), rads.min(), rads.max()))

    nt = int(round((T1 - T0) / DT)) + 1
    ns = int(math.ceil(s_len / DS)) + 1
    ts = T0 + DT * np.arange(nt)
    ss_g = np.minimum(DS * np.arange(ns), s_len)

    def pos_at(sv):
        i = np.searchsorted(ss, sv, side="right") - 1
        i = np.clip(i, 0, len(ss) - 2)
        t = (sv - ss[i]) / np.maximum(ss[i + 1] - ss[i], 1e-9)
        x = xs[i] + (xs[i + 1] - xs[i]) * t
        z = zs[i] + (zs[i + 1] - zs[i]) * t
        return x, z

    px, pz = pos_at(ss_g)
    dsv = np.maximum(DS, 1e-6)
    ax, az = pos_at(np.clip(ss_g - dsv, 0, s_len))
    bx, bz = pos_at(np.clip(ss_g + dsv, 0, s_len))
    dx = bx - ax
    dz = bz - az
    ln = np.hypot(dx, dz)
    dx, dz = dx / np.maximum(ln, 1e-9), dz / np.maximum(ln, 1e-9)

    WX = px[:, None] + dx[:, None] * ts[None, :]
    WZ = pz[:, None] + dz[:, None] * ts[None, :]
    npts = WX.size
    print("strip: %d x %d = %d nodos" % (ns, nt, npts))

    flat_x = WX.ravel()
    flat_z = WZ.ravel()

    d15 = np.empty(npts, dtype=np.float64)
    step = 40000
    for i0 in range(0, npts, step):
        for k in range(i0, min(i0 + step, npts)):
            lon, lat = local_to_lonlat(flat_x[k], flat_z[k])
            d15[k] = sample_z15(lon, lat)
    print("z15 muestreado: alt %0.1f-%0.1f m" % (d15.min(), d15.max()))

    inter = np.empty(2 * npts, dtype="<f4")
    inter[0::2] = flat_x
    inter[1::2] = flat_z
    with open("/tmp/fine_pts.bin", "wb") as f:
        f.write(struct.pack("<I", npts))
        f.write(inter.tobytes())
    base_dump = os.environ.get("JPN_BASE_DUMP", "/tmp/base_dump")
    base_world = os.environ.get("JPN_BASE_WORLD", "assets/mundo_japon")
    subprocess.run([base_dump, "/tmp/fine_pts.bin", "/tmp/fine_base.bin",
                    base_world], check=True)
    base = np.fromfile("/tmp/fine_base.bin", dtype="<f4").astype(np.float64)
    print("base C: alt %0.1f-%0.1f m" % (base.min(), base.max()))
    np.save("/tmp/fine_dbg.npy", np.stack([flat_x, flat_z, d15, base]))

    bad = np.abs(d15 - base) > 120.0
    print("voids z15 vs base (>120 m): %d de %d" % (int(bad.sum()), npts))
    if bad.any():
        Dm = np.where(bad, np.nan, d15 - base).reshape(ns, nt)
        for _ in range(24):
            if not np.isnan(Dm).any():
                break
            pad_ = np.pad(Dm, 1, mode="edge")
            stack = np.stack([pad_[:-2, 1:-1], pad_[2:, 1:-1],
                              pad_[1:-1, :-2], pad_[1:-1, 2:]])
            with np.errstate(invalid="ignore"):
                nb = np.nanmean(stack, axis=0)
            fill = np.isnan(Dm) & ~np.isnan(nb)
            Dm[fill] = nb[fill]
        Dm = np.nan_to_num(Dm, nan=0.0)
        D = Dm
    else:
        D = (d15 - base).reshape(ns, nt)

    dd, idx = tree.query(np.stack([flat_x, flat_z], axis=1), workers=-1)
    rad_at = rads[idx]
    lo_p, hi_p = rad_at + PROTECT_MARGIN, rad_at + PROTECT_MARGIN + PROTECT_RAMP
    w_prot = np.clip((dd - lo_p) / (hi_p - lo_p), 0.0, 1.0)
    w_prot = w_prot * w_prot * (3.0 - 2.0 * w_prot)

    at = np.abs(ts)[None, :].repeat(ns, axis=0).ravel()
    w_t = np.clip((at - T_ZERO) / (T_FULL - T_ZERO), 0.0, 1.0)
    w_t = w_t * w_t * (3.0 - 2.0 * w_t)
    w_edge = np.clip((T1 - at) / EDGE_RAMP, 0.0, 1.0)
    w_t *= w_edge

    srow = ss_g[:, None].repeat(nt, axis=1).ravel()
    w_end = np.clip(np.minimum(srow, s_len - srow) / END_RAMP, 0.0, 1.0)
    w_end = np.where(s_len - srow < 0, 0.0, w_end)

    for _ in range(2):
        Ds = D.copy()
        Ds[1:-1] = 0.25 * D[:-2] + 0.5 * D[1:-1] + 0.25 * D[2:]
        D = Ds
    w_all = (w_prot * w_t * w_end).reshape(ns, nt)
    delta = np.clip(w_all * D, -DELTA_CLIP, DELTA_CLIP)
    for _ in range(12):
        p = np.pad(delta, 1, mode="edge")
        a0 = 0.25 * p[:-2, 1:-1] + 0.5 * p[1:-1, 1:-1] + 0.25 * p[2:, 1:-1]
        p1 = np.pad(a0, 1, mode="edge")
        a1 = 0.25 * p1[1:-1, :-2] + 0.5 * p1[1:-1, 1:-1] + 0.25 * p1[1:-1, 2:]
        delta = np.where(w_all > 0.0, a1, 0.0)

    zeros = np.abs(delta[:, (np.abs(ts) < T_ZERO - 1.0)]).max() if nt > 0 else 0.0
    print("delta: max |d| %.2f m, media %.3f m, >0: %.1f%%, corredor (<%0.0f m): %.4f m"
          % (np.abs(delta).max(), delta.mean(), 100.0 * (np.abs(delta) > 0.01).mean(),
             T_ZERO, zeros))
    assert zeros < 1e-6, "delta no nulo dentro del corredor protegido"
    sl_s = np.abs(np.diff(delta, axis=0)).max() / DS
    sl_t = np.abs(np.diff(delta, axis=1)).max() / DT
    print("pendiente del delta: %.3f m/m en s, %.3f m/m en t" % (sl_s, sl_t))

    q = np.round(delta / DELTA_SCALE).astype("<i2")
    out = os.path.join(ASSET_DIR, "fine.bin")
    with open(out, "wb") as f:
        f.write(struct.pack("<IIIIffff", 0x314E4946, ns, nt, 0,
                            DS, T0, DT, DELTA_SCALE))
        f.write(q.tobytes())
    print("escrito %s (%.1f KB)" % (out, os.path.getsize(out) / 1024.0))

    nz = np.abs(delta) > 0.05
    if nz.any():
        img = np.zeros((ns, nt, 3), dtype=np.uint8)
        img[..., 0] = np.clip(128 + delta * 8, 0, 255)
        img[..., 1] = np.clip(128 + delta * 8, 0, 255)
        img[..., 2] = np.clip(128 + delta * 8, 0, 255)
        img[nz] = (255, 80, 60)
        Image.fromarray(img.transpose(1, 0, 2)).save(os.path.join(DATA_DIR, "fine_preview.png"))
        print("preview: %s/fine_preview.png" % DATA_DIR)


if __name__ == "__main__":
    main()
