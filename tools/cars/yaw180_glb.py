#!/usr/bin/env python3
"""Rota un GLB 180 grados en yaw (eje Z) para corregir coches con el morro
invertido (el motor espera morro en -Z, model.c:1733).

Compone Rz(180) en los nodos raiz de cada escena:
  - nodo con matrix: M' = Rz180 * M
  - nodo con rotacion quaternion r: r' = qz180 * r, t' = Rz180 * t
Uso: python3 tools/cars/yaw180_glb.py <in.glb> <out.glb>
"""
import json
import struct
import sys

QZ180 = (0.0, 0.0, 1.0, 0.0)  # (x, y, z, w): 180 grados sobre Z


def quat_mul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def rot_vec(v):
    return (-v[0], v[1], -v[2])


def fix_nodes(nodes):
    roots = set(range(len(nodes)))
    for n in nodes:
        for c in n.get("children", []):
            roots.discard(c)
    RZ = [-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1]
    for i in roots:
        n = nodes[i]
        if "matrix" not in n and "rotation" not in n and "translation" not in n:
            n["matrix"] = list(RZ)
        elif "matrix" in n:
            m = n["matrix"]  # column-major: [m00,m10,m20,m03, m01,m11,m21,m13, ...]
            m00, m10, m20, tx = m[0], m[1], m[2], m[3]
            m01, m11, m21, ty = m[4], m[5], m[6], m[7]
            m02, m12, m22, tz = m[8], m[9], m[10], m[11]
            n["matrix"] = [-m00, m10, -m20, -tx,
                           -m01, m11, -m21, -ty,
                           -m02, m12, -m22, -tz,
                           m[12], m[13], m[14], m[15]]
        else:
            if "rotation" in n:
                n["rotation"] = list(quat_mul(QZ180, tuple(n["rotation"])))
            if "translation" in n:
                n["translation"] = list(rot_vec(n["translation"]))


def main():
    src, dst = sys.argv[1], sys.argv[2]
    with open(src, "rb") as f:
        data = f.read()
    magic, ver, length = struct.unpack_from("<III", data, 0)
    assert magic == 0x46546C67, "no es GLB"
    off = 12
    clen, ctype = struct.unpack_from("<II", data, off)
    assert ctype == 0x4E4F534A, "primer chunk no es JSON"
    js = json.loads(data[off + 8:off + 8 + clen])
    fix_nodes(js["nodes"])
    out_json = json.dumps(js, separators=(",", ":")).encode()
    pad = (4 - len(out_json) % 4) % 4
    out_json += b" " * pad
    rest = data[off + 8 + clen:]
    out = struct.pack("<III", magic, ver, 12 + 8 + len(out_json) + len(rest))
    out += struct.pack("<II", len(out_json), 0x4E4F534A) + out_json + rest
    with open(dst, "wb") as f:
        f.write(out)
    print("OK yaw180 %s -> %s (%d bytes)" % (src, dst, len(out)))


if __name__ == "__main__":
    main()
