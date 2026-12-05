#!/usr/bin/env python3
"""Diagnostico del "albedo plano" en coches VDrift: histograma de densidad
UV de la malla body (la de mas vertices) y media/desviacion por celda de
su atlas. Decidir entre repintar el atlas vs re-UV/re-exportar.

Uso: python3 tools/cars/uv_atlas_report.py assets/cars/r32.glb [mas.glb...]
Soporta GLB y .vrm gzip (los descomprime en memoria, no escribe nada).
"""
import io
import json
import struct
import sys
import gzip as gz

try:
    from PIL import Image
except ImportError:
    print("requiere Pillow (python3 -m pip install Pillow)", file=sys.stderr)
    sys.exit(2)


def read_glb(path):
    data = open(path, "rb").read()
    if data[:2] == b"\x1f\x8b":
        data = gz.decompress(data)
    if data[:4] != b"glTF":
        raise SystemExit("%s: no es GLB" % path)
    js_len = struct.unpack("<I", data[12:16])[0]
    js = json.loads(data[20:20 + js_len])
    off = 20 + js_len
    bin_chunk = b""
    while off < len(data):
        clen, ctype = struct.unpack("<II", data[off:off + 8])
        if ctype == 0x004E4942:
            bin_chunk = data[off + 8:off + 8 + clen]
        off += 8 + clen
    return js, bin_chunk


def body_mesh(js, bin_chunk):
    accs, bvs = js["accessors"], js["bufferViews"]
    best = None
    for mi, m in enumerate(js.get("meshes", [])):
        for p in m["primitives"]:
            uv_i = p["attributes"].get("TEXCOORD_0")
            pos_i = p["attributes"].get("POSITION")
            if uv_i is None or pos_i is None:
                continue
            n = accs[pos_i]["count"]
            if best is None or n > best[0]:
                best = (n, mi, uv_i)
    return best


def read_uvs(js, bin_chunk, uv_i, n):
    accs, bvs = js["accessors"], js["bufferViews"]
    bv = bvs[accs[uv_i]["bufferView"]]
    start = bv.get("byteOffset", 0) + accs[uv_i].get("byteOffset", 0)
    vals = struct.unpack_from("<%df" % (n * 2), bin_chunk, start)
    return vals[0::2], vals[1::2]


def atlas(js, bin_chunk):
    bvs = js["bufferViews"]
    best = None
    for im in js.get("images", []):
        bv = bvs[im["bufferView"]]
        if best is None or bv["byteLength"] > best[1]["byteLength"]:
            best = (im, bv)
    im, bv = best
    blob = bin_chunk[bv.get("byteOffset", 0):bv.get("byteOffset", 0) + bv["byteLength"]]
    return Image.open(io.BytesIO(blob)).convert("RGB")


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    for path in argv[1:]:
        js, bin_chunk = read_glb(path)
        b = body_mesh(js, bin_chunk)
        if not b:
            print("%s: sin malla con UVs" % path)
            continue
        n, mi, uv_i = b
        us, vs = read_uvs(js, bin_chunk, uv_i, n)
        print("%s: body mesh=%d verts=%d u=[%.2f,%.2f] v=[%.2f,%.2f]"
              % (path, mi, n, min(us), max(us), min(vs), max(vs)))
        hist = [[0] * 8 for _ in range(8)]
        for u, v in zip(us, vs):
            hist[min(7, max(0, int(v * 8)))][min(7, max(0, int(u * 8)))] += 1
        for row in hist:
            print("   uv-densidad:", "".join("%6d" % c for c in row))
        tex = atlas(js, bin_chunk)
        W, H = tex.size
        px = tex.load()
        print("   atlas %dx%d, media/var por celda:" % (W, H))
        for cy in range(8):
            row = []
            for cx in range(8):
                vals = []
                for yy in range(cy * H // 8, (cy + 1) * H // 8, 4):
                    for xx in range(cx * W // 8, (cx + 1) * W // 8, 4):
                        vals.append(sum(px[xx, yy]) / 3.0)
                mean = sum(vals) / len(vals)
                var = (sum((v - mean) ** 2 for v in vals) / len(vals)) ** 0.5
                row.append("%4.0f/%3.0f" % (mean, var))
            print("   ", " ".join(row))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
