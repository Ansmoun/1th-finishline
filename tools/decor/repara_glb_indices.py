#!/usr/bin/env python3
"""Repara GLB horneados por obj2glb.py antes del fix de bufferViews de indices.

El conversor antiguo concatenaba todos los bloques de indices en UNA
bufferView pero asignaba a cada accessor una bufferView propia inexistente
(bv = 3, 4, 5...). cgltf (raylib) rechaza el archivo: "Failed to load glTF
data". La reparacion no toca el blob binario: reasigna los accessors de
indices (componentType 5125) a la unica bufferView de indices existente
(target 34963) con byteOffset acumulado.

Detecta el defecto y no reescribe archivos sanos. Uso:
    python3 repara_glb_indices.py archivo.glb [mas.glb...]
"""
import json
import struct
import sys


def repara(path):
    d = open(path, "rb").read()
    if d[:4] != b"glTF":
        print("%s: no es GLB, se ignora" % path)
        return False
    clen = struct.unpack("<I", d[12:16])[0]
    j = json.loads(d[20:20 + clen])
    off_bin = 20 + clen
    blob = d[off_bin + 8:off_bin + 8 + struct.unpack("<I", d[off_bin:off_bin + 4])[0]]
    views = j["bufferViews"]
    accessors = j["accessors"]

    roto = any(a.get("bufferView", -1) >= len(views)
               for a in accessors if "bufferView" in a)
    if not roto:
        print("%s: OK, no requiere reparacion" % path)
        return False

    idx_view = None
    for vi, v in enumerate(views):
        if v.get("target") == 34963:
            idx_view = vi
            break
    if idx_view is None:
        print("%s: sin bufferView de indices, no reparado" % path)
        return False

    # los accessors de indices del conversor son los SCALAR/u32 posteriores a
    # los tres de vertice (POSITION/NORMAL/TEXCOORD); reasignar en orden con
    # byteOffset acumulado dentro de la unica vista de indices
    cap = views[idx_view]["byteLength"]
    pos_bytes = 0
    for a in accessors:
        if a.get("componentType") != 5125 or a.get("type") != "SCALAR":
            continue
        if a.get("bufferView", idx_view) != idx_view and \
           a.get("bufferView", -1) < len(views) and \
           views[a["bufferView"]].get("target") != 34963:
            continue
        nb = a["count"] * 4
        if pos_bytes + nb > cap:
            print("%s: indices se salen de la vista, no reparado" % path)
            return False
        a["bufferView"] = idx_view
        a["byteOffset"] = pos_bytes
        pos_bytes += nb

    js = json.dumps(j, separators=(",", ":")).encode()
    js += b" " * ((4 - len(js) % 4) % 4)
    total = 12 + 8 + len(js) + 8 + len(blob)
    with open(path, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, total))
        f.write(struct.pack("<I4s", len(js), b"JSON"))
        f.write(js)
        f.write(struct.pack("<I4s", len(blob), b"BIN\0"))
        f.write(blob)
    print("%s: reparado (%d accessors de indices -> bufferView %d)"
          % (path, pos_bytes // 4, idx_view))
    return True


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    n = sum(repara(p) for p in sys.argv[1:])
    print("reparados: %d de %d" % (n, len(sys.argv) - 1))


if __name__ == "__main__":
    main()
