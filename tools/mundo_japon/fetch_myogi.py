#!/usr/bin/env python3
"""Descarga idempotente de DEM Terrarium z15 para la ventana de Haruna.

Lee JPN_CACHE_DIR/myogi_chain.json (extract_haruna.py), toma el bbox de las
tres patas con margen de 2.5 km y baja a CACHE/dem15/{x}_{y}.png solo los
tiles que faltan (mismo nombre que usa build_mosaic para Akagi).

Uso: python3 fetch_haruna.py   (JPN_CACHE_DIR, JPN_HAR_THREADS = hilos, 8)
"""
import json
import math
import os
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
THREADS = int(os.environ.get("JPN_HAR_THREADS", "8"))
MARGIN_M = 2500.0
MLON = 111320.0 * math.cos(math.radians(36.48))
MLAT = 111320.0
Z = 15


def main():
    ch = json.load(open(os.path.join(CACHE, "myogi_chain.json")))
    pts = [p for c in ("main_chain", "onuma_chain") for p in ch.get(c, [])]
    lons = [p[0] for p in pts]
    lats = [p[1] for p in pts]
    cx = (min(lons) + max(lons)) / 2.0
    cy = (min(lats) + max(lats)) / 2.0
    # el window del build es CUADRADO: cubrir el cuadrado centrado que contiene
    # el bbox de la ruta, con margen
    half = max(max(lons) - min(lons), max(lats) - min(lats)) / 2.0 + MARGIN_M / MLON
    lon0, lon1 = cx - half, cx + half
    lat0, lat1 = cy - half * MLON / MLAT, cy + half * MLON / MLAT

    def tile(lon, lat):
        tx = (lon + 180.0) / 360.0
        ty = (1.0 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2.0
        return int(tx * (1 << Z)), int(ty * (1 << Z))

    x0, y1 = tile(lon0, lat0)
    x1, y0 = tile(lon1, lat1)
    need = [(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)]
    dem15 = os.path.join(CACHE, "dem15")
    os.makedirs(dem15, exist_ok=True)
    missing = [(x, y) for x, y in need
               if not os.path.exists(os.path.join(dem15, "%d_%d.png" % (x, y)))]
    print("ventana Myogi: lon %.4f..%.4f lat %.4f..%.4f -> tiles z15 %d x %d = %d, faltan %d"
          % (lon0, lon1, lat0, lat1, x1 - x0 + 1, y1 - y0 + 1, len(need), len(missing)))
    if not missing:
        print("nada por descargar")
        return

    def get(t):
        x, y = t
        url = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/%d/%d/%d.png" % (Z, x, y)
        dst = os.path.join(dem15, "%d_%d.png" % (x, y))
        for intento in range(2):
            try:
                urllib.request.urlretrieve(url, dst + ".tmp")
                os.replace(dst + ".tmp", dst)
                return True
            except Exception as e:
                if intento == 1:
                    print("FALLO %d/%d: %s" % (x, y, e), flush=True)
        return False

    ok = 0
    with ThreadPoolExecutor(max_workers=THREADS) as ex:
        for r in ex.map(get, missing):
            ok += 1 if r else 0
    print("descargados %d/%d" % (ok, len(missing)))
    bad = len(missing) - ok
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
