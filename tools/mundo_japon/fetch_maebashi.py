#!/usr/bin/env python3
"""Fase A del backlog 6: celdas de ciudad de Maebashi + vias conectoras.

Descarga por Overpass (espejos de fetch_gunma.py) y deja en DATA_DIR:
- city_cell_XX.json: reticula 2x2 sobre Maebashi centro (highway + building).
- city_cell_conn.json: caja conectora Maebashi <-> pie de Akagi (solo clases
  principales, sin edificios) para que exista carretera real de enlace.

Los JSON crudos se quedan en cache (JPN_DATA_DIR), nunca en el repo.
"""
import glob
import json
import math
import os
import sys
import time
import urllib.request
import urllib.parse

DATA_DIR = os.environ.get("JPN_DATA_DIR", "/workspace/akagi-cache")

MIRRORS = [
    "https://maps.mail.ru/osm/tools/overpass/api/interpreter",
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
    "https://overpass.private.coffee/api/interpreter",
]

ROAD_CLS = "primary|secondary|tertiary|unclassified|residential|living_street|service"
CONN_CLS = "primary|secondary|tertiary|unclassified"


def http_post(url, body, tries=3, timeout=90):
    last = None
    for i in range(tries):
        try:
            req = urllib.request.Request(url, data=body.encode("utf-8"),
                                         headers={"User-Agent": "1th-finishline/1.0"})
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return r.read()
        except Exception as e:
            last = e
            print("  reintento %d (%s)" % (i + 1, e))
            time.sleep(2.0 * (i + 1))
    raise RuntimeError("POST fallo %s: %s" % (url[:80], last))


def fetch_cell(name, bbox, cls_regex, with_buildings):
    path = os.path.join(DATA_DIR, name)
    if os.path.exists(path):
        print("%s ya existe (%d bytes), se reutiliza" % (name, os.path.getsize(path)))
        return
    b = "(%.5f,%.5f,%.5f,%.5f)" % bbox
    parts = ['way["highway"~"^(%s)$"]%s;' % (cls_regex, b)]
    if with_buildings:
        parts.append('way["building"]%s;' % b)
    q = "[out:json][timeout:%d];\n(%s\n);\n(._;>;);\nout body;" % (
        60, "\n".join(parts))
    for url in MIRRORS:
        try:
            data = http_post(url, q)
            break
        except RuntimeError as e:
            print("  espejo fallo: %s" % e)
            data = None
    if data is None:
        raise RuntimeError("todos los espejos fallaron para %s" % name)
    js = json.loads(data)
    with open(path, "wb") as f:
        f.write(data)
    ways = sum(1 for el in js.get("elements", []) if el.get("type") == "way")
    nodes = sum(1 for el in js.get("elements", []) if el.get("type") == "node")
    print("%s: %d vias, %d nodos (%d bytes)" % (name, ways, nodes, len(data)))


def ensure_bounds():
    """Overpass no emite 'bounds' a nivel de respuesta: lo calculamos de los
    nodos y lo inyectamos (el loader de build_japon.py lo necesita para
    expandir la ventana y ubicar el centro urbano)."""
    for path in sorted(glob.glob(os.path.join(DATA_DIR, "city_cell*.json"))):
        js = json.load(open(path))
        if js.get("bounds"):
            continue
        minlon = minlat = 1e9
        maxlon = maxlat = -1e9
        for el in js.get("elements", []):
            if el.get("type") == "node":
                la, lo = el["lat"], el["lon"]
                minlat = min(minlat, la)
                maxlat = max(maxlat, la)
                minlon = min(minlon, lo)
                maxlon = max(maxlon, lo)
        if minlon > 1e8:
            continue
        js["bounds"] = {"minlon": minlon, "maxlon": maxlon,
                        "minlat": minlat, "maxlat": maxlat}
        with open(path, "w") as f:
            json.dump(js, f)
        print("bounds inyectados en %s: lat %.4f..%.4f lon %.4f..%.4f"
              % (os.path.basename(path), minlat, maxlat, minlon, maxlon))


def main():
    os.makedirs(DATA_DIR, exist_ok=True)

    # Maebashi centro: 2x2 celdas (~1.7 x 2.0 km cada una)
    lat_hi, lat_lo = 36.4060, 36.3740
    lon_w, lon_e = 139.0380, 139.0880
    lat_mid = 0.5 * (lat_hi + lat_lo)
    lon_mid = 0.5 * (lon_w + lon_e)
    idx = 0
    for (la0, la1) in [(lat_mid, lat_hi), (lat_lo, lat_mid)]:
        for (lo0, lo1) in [(lon_w, lon_mid), (lon_mid, lon_e)]:
            fetch_cell("city_cell_%02d.json" % idx, (la0, lo0, la1, lo1),
                       ROAD_CLS, True)
            idx += 1

    # conector Maebashi -> pie de Akagi (Ogo): caja alargada N-S
    fetch_cell("city_cell_conn.json", (36.3740, 139.0350, 36.5020, 139.1250),
               CONN_CLS, False)

    ensure_bounds()

    total = 0
    for cf in sorted(glob.glob(os.path.join(DATA_DIR, "city_cell*.json"))):
        js = json.load(open(cf))
        n = sum(1 for el in js.get("elements", []) if el.get("type") == "way")
        total += n
    print("TOTAL vias en celdas de ciudad: %d" % total)
    return 0


if __name__ == "__main__":
    sys.exit(main())
