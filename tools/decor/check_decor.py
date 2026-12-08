#!/usr/bin/env python3
"""Validador de GLBs de decoracion (assets/decor): estructura glTF 2.0
correcta, conteo de tris por mesh, bbox por accessor POSITION, convencion
Y-up y apoyo en y=0 (tolerancia). Exit 1 si algo falla.

Uso: python3 check_decor.py <dir|archivo.glb> [tris_max_por_objeto]
"""
import json
import os
import struct
import sys


def check(path, tris_max):
    problems = []
    data = open(path, "rb").read()
    if data[:4] != b"glTF":
        return ["no es GLB (magic)"]
    ver, total = struct.unpack("<II", data[4:12])
    if ver != 2:
        return ["version %d != 2" % ver]
    jlen, jtype = struct.unpack("<I4s", data[12:20])
    if jtype != b"JSON":
        return ["primer chunk no es JSON"]
    gltf = json.loads(data[20:20 + jlen].decode())
    bin_len = 0
    off = 20 + jlen
    if off + 8 <= len(data):
        blen, btype = struct.unpack("<I4s", data[off:off + 8])
        if btype == b"BIN\0":
            bin_len = blen
    bufs = gltf.get("buffers", [])
    if bufs and bufs[0].get("byteLength", 0) > bin_len and bin_len:
        problems.append("buffer declara %d bytes > BIN real %d"
                        % (bufs[0]["byteLength"], bin_len))
    accs = gltf.get("accessors", [])
    tris = 0
    ymin, ymax = 1e9, -1e9
    npr = 0
    for m in gltf.get("meshes", []):
        for p in m.get("primitives", []):
            npr += 1
            if p.get("mode", 4) != 4:
                problems.append("prim con mode %s != 4 (TRIANGLES)" % p.get("mode"))
            ia = p.get("indices")
            if ia is None:
                problems.append("prim sin indices (no indexado)")
            else:
                tris += accs[ia]["count"] // 3
                if accs[ia]["componentType"] not in (5121, 5123, 5125):
                    problems.append("indices componentType %s raro"
                                    % accs[ia]["componentType"])
            pa = p.get("attributes", {}).get("POSITION")
            if pa is None:
                problems.append("prim sin POSITION")
            elif "min" not in accs[pa] or "max" not in accs[pa]:
                problems.append("POSITION sin min/max (obligatorio)")
            else:
                ymin = min(ymin, accs[pa]["min"][1])
                ymax = max(ymax, accs[pa]["max"][1])
    if tris == 0:
        problems.append("0 tris")
    if tris > tris_max:
        problems.append("%d tris > presupuesto %d" % (tris, tris_max))
    if ymin > 0.05:
        problems.append("no apoya en y=0 (min y=%.3f)" % ymin)
    return problems, tris, (ymin, ymax), npr


def main():
    tris_max = int(sys.argv[2]) if len(sys.argv) > 2 else 3000
    tgt = sys.argv[1]
    files = []
    if os.path.isdir(tgt):
        files = [os.path.join(tgt, f) for f in sorted(os.listdir(tgt))
                 if f.lower().endswith(".glb")]
    else:
        files = [tgt]
    bad = 0
    tot_tris = 0
    for f in files:
        r = check(f, tris_max)
        if len(r) == 1:
            print("%-28s FAIL: %s" % (os.path.basename(f), r[0]))
            bad += 1
            continue
        problems, tris, (ymin, ymax), npr = r
        tot_tris += tris
        tag = "OK  " if not problems else "WARN"
        if problems:
            bad += 1
        print("%-28s %s tris=%-5d prims=%d y=[%.2f, %.2f]%s"
              % (os.path.basename(f), tag, tris, npr, ymin, ymax,
                 ("  " + "; ".join(problems)) if problems else ""))
    print("TOTAL: %d objetos, %d tris, %d con problemas"
          % (len(files), tot_tris, bad))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
