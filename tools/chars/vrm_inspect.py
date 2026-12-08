#!/usr/bin/env python3
"""vrm_inspect.py - inventario de modelos VRM (tools/chars de ALFA).

Parser GLB minimo: detecta gzip (los .vrm de VRoid Hub llegan envueltos),
lee el chunk JSON y extrae meta (titulo/autor/licencia), meshes, verts,
tris, huesos, morph targets, blendshapes VRM y springs.

Uso:
  python3 tools/chars/vrm_inspect.py                # tabla de assets/characters/
  python3 tools/chars/vrm_inspect.py <archivo.vrm>  # detalle de uno
"""
import gzip
import json
import os
import struct
import sys

GLB_MAGIC = 0x46546C67  # 'glTF'


def read_glb(path):
    with open(path, "rb") as f:
        data = f.read()
    was_gzip = data[:2] == b"\x1f\x8b"
    if was_gzip:
        data = gzip.decompress(data)
    if len(data) < 20 or struct.unpack_from("<I", data, 0)[0] != GLB_MAGIC:
        raise ValueError("no es un GLB valido: %s" % path)
    length = struct.unpack_from("<I", data, 8)[0]
    off = 12
    js = None
    while off < length:
        clen, ctype = struct.unpack_from("<I4s", data, off)
        off += 8
        chunk = data[off:off + clen]
        off += clen
        if ctype == b"JSON":
            js = json.loads(chunk.decode("utf-8"))
    return js, was_gzip


def inspect(path):
    js, was_gzip = read_glb(path)
    meta = (js.get("extensions") or {}).get("VRM", {}).get("meta", {})
    vrm1 = (js.get("extensions") or {}).get("VRMC_vrm")
    meshes = js.get("meshes", [])
    accs = js.get("accessories", js.get("accessors", []))
    verts = 0
    tris = 0
    for m in meshes:
        for p in m.get("primitives", []):
            pos = p.get("attributes", {}).get("POSITION")
            if pos is not None:
                verts += accs[pos].get("count", 0)
            mode = p.get("mode", 4)
            idx = p.get("indices")
            ic = accs[idx].get("count", 0) if idx is not None else 0
            if mode == 4:
                tris += ic // 3
            elif mode in (5, 6):
                tris += max(0, ic - 2)
    nodes = js.get("nodes", [])
    skins = js.get("skins", [])
    bones = len(skins[0].get("joints", [])) if skins else 0
    # morph targets viven en primitives[].targets; nombres en mesh.extras.targetNames
    morphs = 0
    for m in meshes:
        for p in m.get("primitives", []):
            morphs = max(morphs, len(p.get("targets", [])))
    bs = (js.get("extensions") or {}).get("VRM", {}).get(
        "blendShapeMaster", {}).get("blendShapeGroups", [])
    springs = js.get("extensions", {}).get("VRM", {}).get(
        "secondaryAnimation", {})
    spring_bones = 0
    for g in springs.get("boneGroups", []):
        spring_bones += len(g.get("bones", []))
    size = os.path.getsize(path)
    return {
        "file": os.path.basename(path),
        "gzip": was_gzip,
        "title": meta.get("title") or (vrm1 or {}).get("meta", {}).get("name", "(sin metadatos)"),
        "author": meta.get("author") or ", ".join((vrm1 or {}).get("meta", {}).get("authors", [])) or "-",
        "license": meta.get("licenseUrl") or meta.get("licenseName") or (vrm1 or {}).get("meta", {}).get("licenseUrl", "Other"),
        "allowed_user": meta.get("allowedUserName", "-"),
        "commercial": meta.get("commercialUssageName", "-"),
        "meshes": len(meshes),
        "verts": verts,
        "tris": tris,
        "bones": bones,
        "morphs": morphs,
        "blendshapes": len(bs),
        "spring_bones": spring_bones,
        "size_mb": size / (1024 * 1024),
    }


def main():
    base = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "characters")
    paths = sys.argv[1:]
    if not paths:
        if not os.path.isdir(base):
            print("no existe %s" % base, file=sys.stderr)
            sys.exit(1)
        paths = [os.path.join(base, f) for f in sorted(os.listdir(base))
                 if f.endswith(".vrm")]
    rows = []
    for p in paths:
        try:
            rows.append(inspect(p))
        except Exception as e:
            rows.append({"file": os.path.basename(p), "error": str(e)})
    hdr = ["file", "title", "author", "meshes", "verts", "tris", "bones",
           "morphs", "blendshapes", "spring_bones", "gzip", "size_mb"]
    print("\t".join(hdr))
    for r in rows:
        if "error" in r:
            print("%s\tERROR: %s" % (r["file"], r["error"]))
            continue
        print("\t".join(str(r.get(h, "-")) for h in hdr))


if __name__ == "__main__":
    main()
