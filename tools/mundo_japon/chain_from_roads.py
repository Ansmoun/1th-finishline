#!/usr/bin/env python3
"""Reconstruye la cadena de la ruta principal desde roads.bin vigente.

El cache de datos (JPN_DATA_DIR) es efimero; la cadena original del corredor
vive en un JSON fuera del repo. Este script la recupera EXACTA desde el
roads.bin generado (la ruta final del pipeline), convirtiendo metros locales a
lon/lat con la MISMA proyeccion del pipeline (x=(lon-139.06)*k, z=(36.58-lat)*k).
Realimentar esta cadena a build_japon.py reproduce la misma trazada: el
auto-distancia no desplaza (los pases ya estan separados) y la talla/tautologia
se recalculan desde el DEM.

Uso: python3 chain_from_roads.py [roads.bin] [salida.json]
Salida default: $JPN_CACHE_DIR/chain_from_roads.json
"""
import json
import math
import os
import struct
import sys

LON0, LAT1 = 139.06, 36.58
LAT_RAD = math.radians(36.5)
M_PER_DEG_LON = 111320.0 * math.cos(LAT_RAD)
M_PER_DEG_LAT = 111320.0
ROADS_VERSION = 2002


def local_to_lonlat(x, y):
    return LON0 + x / M_PER_DEG_LON, LAT1 - y / M_PER_DEG_LAT


def read_roads(path):
    d = open(path, "rb").read()
    n = struct.unpack_from("<I", d, 0)[0]
    # v1: 16 bytes (4f) + 1 de muro = 17; v2: 4f + 2 u8 + 2f = 26
    if len(d) >= 8 + n * 26:
        ver = struct.unpack_from("<I", d, 4)[0]
        off, rec = (8, 26) if ver >= ROADS_VERSION else (4, 17)
    else:
        off, rec = 4, 17
    pts = []
    for i in range(n):
        x, z, y, s = struct.unpack_from("<4f", d, off)
        off += rec
        pts.append((x, z))
    assert off <= len(d), "roads.bin truncado"
    return pts


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else "../../assets/mundo_japon/roads.bin"
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(
        os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache"),
        "chain_from_roads.json")
    pts = read_roads(src)
    chain = []
    for x, z in pts:
        lon, lat = local_to_lonlat(x, z)
        chain.append([round(lon, 7), round(lat, 7)])
    json.dump({"chains": [chain]}, open(out, "w"))
    largo = sum(math.hypot(pts[i + 1][0] - pts[i][0], pts[i + 1][1] - pts[i][1])
                for i in range(len(pts) - 1))
    print("cadena reconstruida: %d pts, %.1f km -> %s" % (len(chain), largo / 1000.0, out))


if __name__ == "__main__":
    main()
