#!/usr/bin/env python3
"""Construye mosaic.npy + mosaic_meta.json desde los tiles DEM z13 del cache
(descargados por fetch_gunma.py). Formato identico al que lee build_japon.py:
array float32 de elevaciones en metros (decode Terrarium R*256+G+B/256-32768)
y meta con W/H/LAT0/LAT1/LON0/LON1.

Uso: build_mosaic.py [lon0 lat0 lon1 lat1]   (default: bbox completo de Gunma)
Salida en JPN_CACHE_DIR (default /workspace/akagi-cache). Idempotente.
"""
import json
import math
import os
import sys

import numpy as np
from PIL import Image

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
Z = 13
GUNMA = (138.24, 36.06, 139.55, 36.95)


def deg2num(lon, lat, z):
    lat_rad = math.radians(lat)
    n = 2.0 ** z
    x = int((lon + 180.0) / 360.0 * n)
    y = int((1.0 - math.log(math.tan(lat_rad) + 1.0 / math.cos(lat_rad)) / math.pi) / 2.0 * n)
    return x, y


def num2deg(x, y, z):
    n = 2.0 ** z
    lon = x / n * 360.0 - 180.0
    lat = math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * y / n))))
    return lon, lat


def main():
    bbox = GUNMA
    if len(sys.argv) >= 5:
        bbox = tuple(float(v) for v in sys.argv[1:5])
    lon0, lat0, lon1, lat1 = bbox
    x0, y0 = deg2num(lon0, lat1, Z)
    x1, y1 = deg2num(lon1, lat0, Z)
    px0, py0 = deg2num(lon0, lat1, Z)[0] * 256, 0
    tex0, tey0 = num2deg(x0, y0, Z)
    tex1, tey1 = num2deg(x1 + 1, y1 + 1, Z)
    W = (x1 - x0 + 1) * 256
    H = (y1 - y0 + 1) * 256
    print("mosaico z13: %dx%d px (%d tiles) bbox %s" % (W, H, (x1 - x0 + 1) * (y1 - y0 + 1), bbox))
    mosaic = np.full((H, W), -32768.0, dtype=np.float32)
    missing = 0
    for ty in range(y0, y1 + 1):
        for tx in range(x0, x1 + 1):
            p = os.path.join(CACHE, "dem", "z13_%d_%d.png" % (tx, ty))
            if not os.path.exists(p):
                missing += 1
                continue
            img = np.asarray(Image.open(p).convert("RGB"), dtype=np.float32)
            elev = img[:, :, 0] * 256.0 + img[:, :, 1] + img[:, :, 2] / 256.0 - 32768.0
            dy = (ty - y0) * 256
            dx = (tx - x0) * 256
            mosaic[dy:dy + 256, dx:dx + 256] = elev
        print("  fila %d/%d" % (ty - y0 + 1, y1 - y0 + 1), flush=True)
    print("tiles ausentes: %d" % missing)
    np.save(os.path.join(CACHE, "mosaic.npy"), mosaic)
    meta = {"W": W, "H": H, "LAT0": tey1, "LAT1": tey0, "LON0": tex0, "LON1": tex1,
            "z": Z, "tiles_ausentes": missing}
    json.dump(meta, open(os.path.join(CACHE, "mosaic_meta.json"), "w"), indent=2)
    valid = mosaic[mosaic > -32760]
    print("mosaic.npy: %s | elev %.0f..%.0f m | meta %s"
          % (mosaic.shape, valid.min(), valid.max(), meta))


if __name__ == "__main__":
    main()
