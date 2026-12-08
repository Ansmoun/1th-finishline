#!/usr/bin/env python3
"""Descarga idempotente de datos crudos para el build del mundo activo (Akagi).

Reconstruye el cache JPN_DATA_DIR tras perderse (sandbox efimero) pero con un
bbox ajustado a la ventana del mundo vigente (ruta 46.4 km + ciudad), no toda
Gunma: DEM z13 del bbox, vias OSM (mismas clases que fetch_gunma.py) y el
pueblo de Ogo como XML (town_raw.osm). La ciudad de Maebashi la baja
fetch_maebashi.py (celdas + conector). Idempotente.

Uso: python3 fetch_local.py [all|dem|roads|town]
"""
import json
import math
import os
import sys
import time
import urllib.parse
import urllib.request

CACHE = os.environ.get("JPN_DATA_DIR", "/workspace/akagi-cache")
Z = 13
# bbox de la ventana (ruta + celdas de ciudad Maebashi conn 36.374..36.502)
# con margen ~2 km
BBOX = (139.020, 36.355, 139.300, 36.650)
OVERPASS = [
    "https://maps.mail.ru/osm/tools/overpass/api/interpreter",
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
    "https://overpass.private.coffee/api/interpreter",
]


def http_get(url, tries=4, timeout=60):
    last = None
    for i in range(tries):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "1th-finishline/1.0"})
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return r.read()
        except Exception as e:  # noqa: BLE001
            last = e
            time.sleep(2.0 * (i + 1))
    raise RuntimeError("GET fallo %s: %s" % (url[:120], last))


def deg2num(lon, lat, z):
    lat_rad = math.radians(lat)
    n = 2.0 ** z
    x = int((lon + 180.0) / 360.0 * n)
    y = int((1.0 - math.log(math.tan(lat_rad) + 1.0 / math.cos(lat_rad)) / math.pi) / 2.0 * n)
    return x, y


def fetch_dem():
    dem_dir = os.path.join(CACHE, "dem")
    os.makedirs(dem_dir, exist_ok=True)
    x0, y0 = deg2num(BBOX[0], BBOX[3], Z)
    x1, y1 = deg2num(BBOX[2], BBOX[1], Z)
    need = [(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)]
    missing = [(x, y) for (x, y) in need
               if not os.path.exists(os.path.join(dem_dir, "z13_%d_%d.png" % (x, y)))]
    print("DEM z13: %d tiles, %d por descargar" % (len(need), len(missing)), flush=True)
    ok = fail = 0
    for k, (x, y) in enumerate(missing):
        url = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/%d/%d/%d.png" % (Z, x, y)
        dst = os.path.join(dem_dir, "z13_%d_%d.png" % (x, y))
        try:
            with open(dst, "wb") as f:
                f.write(http_get(url))
            ok += 1
        except Exception as e:  # noqa: BLE001
            print("  tile %d_%d: %s" % (x, y, e), flush=True)
            fail += 1
        if (k + 1) % 10 == 0:
            print("  %d/%d (ok=%d fail=%d)" % (k + 1, len(missing), ok, fail), flush=True)
    print("DEM terminado: ok=%d fail=%d" % (ok, fail), flush=True)


def overpass(query, out_name):
    dst = os.path.join(CACHE, out_name)
    if os.path.exists(dst) and os.path.getsize(dst) > 1000:
        print("%s ya existe (%d bytes)" % (out_name, os.path.getsize(dst)), flush=True)
        return dst
    q = query % (BBOX[1], BBOX[0], BBOX[3], BBOX[2])
    body = ("data=" + urllib.parse.quote(q)).encode()
    for attempt in range(6):
        base = OVERPASS[attempt % len(OVERPASS)]
        try:
            print("Overpass intento %d via %s ..." % (attempt + 1, base), flush=True)
            req = urllib.request.Request(base, data=body,
                                         headers={"User-Agent": "1th-finishline/1.0"})
            with urllib.request.urlopen(req, timeout=240) as r:
                data = r.read()
            if len(data) < 1000:
                raise RuntimeError("respuesta corta: %d bytes" % len(data))
            with open(dst, "wb") as f:
                f.write(data)
            print("%s guardado: %d bytes" % (out_name, len(data)), flush=True)
            return dst
        except Exception as e:  # noqa: BLE001
            print("  fallo: %s" % e, flush=True)
            time.sleep(20)
    raise RuntimeError("Overpass agotado para %s" % out_name)


def main():
    which = sys.argv[1] if len(sys.argv) > 1 else "all"
    os.makedirs(CACHE, exist_ok=True)
    if which in ("all", "dem"):
        fetch_dem()
    if which in ("all", "roads"):
        # mismas clases que fetch_gunma.py (build original)
        q = ('[out:json][timeout:180];(way["highway"~"^(primary|secondary|tertiary|trunk|'
             'unclassified|residential)$"](%f,%f,%f,%f););out geom;')
        overpass(q, "osm_roads_raw.json")
    if which in ("all", "town"):
        # pueblo de Ogo (pie de la subida, ~139.115, 36.494): vias + edificios XML
        q = ('[out:xml][timeout:180];(way["highway"](36.4800,139.1000,36.5080,139.1320);'
             'way["building"](36.4800,139.1000,36.5080,139.1320););out body;')
        overpass(q, "town_raw.osm")
    print("fetch_local OK", flush=True)


if __name__ == "__main__":
    main()
