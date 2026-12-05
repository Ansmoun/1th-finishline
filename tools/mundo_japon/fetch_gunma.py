#!/usr/bin/env python3
"""Descarga idempotente de datos de toda Gunma (DEM Terrarium z13 + Overpass OSM).

Cache en disco (JPN_CACHE_DIR, por defecto /workspace/akagi-cache). Reintentos
con backoff; Overpass rota entre instancias. Escribe en el cache:
  dem/z13_{x}_{y}.png      tiles Terrarium crudos
  osm_roads_raw.json       vias de la prefectura
  gunma_buildings.json     edificios de la prefectura
  gunma_counts.json        log de conteos (n tiles, km de vias, n edificios)

El mosaico DEM (mosaic.npy + mosaic_meta.json) lo recorta build_japon.py; aqui
solo dejamos los tiles crudos + un mosaic.npy regional si se pide --mosaic.
"""
import json
import math
import os
import sys
import time
import urllib.request
import xml.etree.ElementTree as ET

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
BBOX = (138.24, 36.06, 139.55, 36.95)  # lon0, lat0, lon1, lat1 (Gunma)
Z = 13
OVERPASS = [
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
    print("DEM z13: %d tiles necesarios, %d por descargar" % (len(need), len(missing)), flush=True)
    ok = fail = 0
    for k, (x, y) in enumerate(missing):
        url = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/%d/%d/%d.png" % (Z, x, y)
        dst = os.path.join(dem_dir, "z13_%d_%d.png" % (x, y))
        try:
            data = http_get(url)
            with open(dst, "wb") as f:
                f.write(data)
            ok += 1
        except Exception as e:  # noqa: BLE001
            print("  tile %d_%d: %s" % (x, y, e), flush=True)
            fail += 1
        if (k + 1) % 10 == 0:
            print("  %d/%d (ok=%d fail=%d)" % (k + 1, len(missing), ok, fail), flush=True)
    print("DEM terminado: ok=%d fail=%d total=%d" % (ok, fail, len(need)), flush=True)
    return len(need), fail


ROAD_Q = '[out:json][timeout:180];(way["highway"~"^(primary|secondary|tertiary|trunk|unclassified|residential)$"](%f,%f,%f,%f););out geom;'
BLD_Q = '[out:xml][timeout:180];(way["building"](%f,%f,%f,%f););out body;'


def overpass(query, out_name):
    dst = os.path.join(CACHE, out_name)
    if os.path.exists(dst) and os.path.getsize(dst) > 1000:
        print("%s ya existe (%d bytes), no re-descarga" % (out_name, os.path.getsize(dst)))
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
    counts = {}
    cpath = os.path.join(CACHE, "gunma_counts.json")
    if os.path.exists(cpath):
        counts = json.load(open(cpath))
    if which in ("all", "dem"):
        n, fail = fetch_dem()
        counts["dem_tiles"] = n
        counts["dem_fallos"] = fail
    if which in ("all", "roads"):
        p = overpass(ROAD_Q, "osm_roads_raw.json")
        d = json.load(open(p))
        km = 0.0
        nways = 0
        for el in d.get("elements", []):
            g = el.get("geometry") or []
            for a, b in zip(g, g[1:]):
                km += math.hypot((b["lon"] - a["lon"]) * 111320.0 * math.cos(math.radians(36.5)),
                                 (b["lat"] - a["lat"]) * 111320.0) / 1000.0
            nways += 1
        counts["osm_vias"] = nways
        counts["osm_vias_km"] = round(km, 1)
    if which in ("all", "buildings"):
        p = overpass(BLD_Q, "gunma_buildings.osm")
        root = ET.parse(p).getroot()
        nb = sum(1 for el in root.iter("way")
                 if any(t.get("k") == "building" for t in el.findall("tag")))
        counts["osm_edificios"] = nb
    json.dump(counts, open(cpath, "w"), indent=2)
    print("CONTEOS: %s" % json.dumps(counts), flush=True)


if __name__ == "__main__":
    import urllib.parse
    main()
