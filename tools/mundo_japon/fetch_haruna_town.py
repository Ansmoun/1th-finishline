#!/usr/bin/env python3
"""Edificios y vias de la ventana Haruna para el build (12.15).

Descarga por Overpass (mismos espejos que fetch_maebashi.py) y deja en
JPN_DATA_DIR:
- town_haruna.json: vias drivables + edificios del bbox de la cadena
  (haruna_chain.json) con margen 1.5 km.

build_japon.py los consume como town*.osm/glob de JSON? No: los town*.osm
son XML de Ogo/Maebashi; este archivo es JSON crudo y queda como DATO para
adaptar el cargador de edificios (pendiente de decision del admin).
Idempotente.

Uso: python3 fetch_haruna_town.py   (JPN_DATA_DIR)
"""
import json
import math
import os
import time
import urllib.request

DATA_DIR = os.environ.get("JPN_DATA_DIR", "/workspace/akagi-cache")
MIRRORS = [
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
    "https://overpass.private.coffee/api/interpreter",
]
MARGIN_M = 1500.0
MLON = 111320.0 * math.cos(math.radians(36.48))
MLAT = 111320.0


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


def main():
    ch = json.load(open(os.path.join(DATA_DIR, "haruna_chain.json")))
    pts = ch["main_chain"] + ch["onuma_chain"] + ch["return_chain"]
    lons = [p[0] for p in pts]
    lats = [p[1] for p in pts]
    mlon = MARGIN_M / MLON
    mlat = MARGIN_M / MLAT
    bbox = (min(lats) - mlat, min(lons) - mlon,
            max(lats) + mlat, max(lons) + mlon)
    b = "(%.5f,%.5f,%.5f,%.5f)" % (bbox[0], bbox[1], bbox[2], bbox[3])
    dst = os.path.join(DATA_DIR, "town_haruna.json")
    if os.path.exists(dst):
        j = json.load(open(dst))
        n = len(j.get("elements", []))
        print("%s ya existe (%d elementos), se reutiliza" % (dst, n))
        return
    q = ("[out:json][timeout:120];\n(\n"
         'way["highway"~"^(primary|secondary|tertiary|unclassified|residential|living_street|service)$"]%s;\n'
         'way["building"]%s;\n'
         ");\n(._;>;);\nout body;" % (b, b))
    data = None
    for url in MIRRORS:
        try:
            data = http_post(url, q)
            break
        except Exception as e:
            print("  espejo fallo: %s" % e)
    if data is None:
        raise SystemExit("todos los espejos de Overpass fallaron")
    j = json.loads(data)
    els = j.get("elements", [])
    nb = sum(1 for el in els if el.get("type") == "way" and "building" in el.get("tags", {}))
    nr = sum(1 for el in els if el.get("type") == "way" and "highway" in el.get("tags", {}))
    json.dump(j, open(dst, "w"))
    print("guardado %s: %d vias, %d edificios, %d elementos"
          % (dst, nr, nb, len(els)))


if __name__ == "__main__":
    main()
