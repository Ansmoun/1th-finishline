#!/usr/bin/env python3
"""Reconstruye corredor_chain.json desde el roads.bin del build vigente.

El caché de datos crudos (akagi_line.json, extract_corredor, extract_bucle)
es efímero y se perdió con la sesión anterior; el PLAN HORIZONTAL de la ruta
sin embargo está intacto en assets/mundo_japon/roads.bin (x,z float32 a 8 m,
con la auto-distancia y el resample ya aplicados). Este script lo convierte a
lon/lat con la proyección inversa del pipeline y lo deja en el esquema
JPN_CHAIN que build_japon.py espera (una sola cadena = bucle completo).

El resultado reproduce el trazado vigente; build_japon re-deriva las cotas
desde el DEM (tautología por construcción), así que la única diferencia
frente a la build anterior posible es de resample (input ya a 8 m vs 6 m).

Uso: python3 extract_chain_desde_roads.py [assets/mundo_japon] [salida.json]
"""
import json
import math
import struct
import sys

LON0, LAT1 = 139.06, 36.58
M_PER_DEG_LON = 111320.0 * math.cos(math.radians(36.5))
M_PER_DEG_LAT = 111320.0


def local_to_lonlat(x, y):
    return LON0 + x / M_PER_DEG_LON, LAT1 - y / M_PER_DEG_LAT


def read_roads(path):
    with open(path, "rb") as f:
        n, = struct.unpack("<I", f.read(4))
        recs = []
        for _ in range(n):
            x, z, y, s = struct.unpack("<4f", f.read(16))
            wall, = struct.unpack("<B", f.read(1))
            recs.append((x, z, y, s, wall))
    return recs


def main():
    assets = sys.argv[1] if len(sys.argv) > 1 else "assets/mundo_japon"
    out = sys.argv[2] if len(sys.argv) > 2 else "corredor_chain.json"
    recs = read_roads(assets + "/roads.bin")
    xs = [r[0] for r in recs]
    zs = [r[1] for r in recs]
    ys = [r[2] for r in recs]
    print("ruta: %d pts, %.1f m, cotas %.1f-%.1f m" %
          (len(recs), recs[-1][3], min(ys), max(ys)))
    chain = []
    for x, z in zip(xs, zs):
        lon, lat = local_to_lonlat(x, z)
        chain.append([round(lon, 7), round(lat, 7)])
    cierre = math.hypot(xs[0] - xs[-1], zs[0] - zs[-1])
    dcota = abs(ys[0] - ys[-1])
    print("cierre del bucle: %.2f m en planta, %.2f m de cota" % (cierre, dcota))
    json.dump({"chains": [chain]}, open(out, "w"))
    print("escrito %s (%d pts)" % (out, len(chain)))


if __name__ == "__main__":
    main()
