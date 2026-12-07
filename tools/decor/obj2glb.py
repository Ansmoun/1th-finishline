#!/usr/bin/env python3
"""Convierte OBJ+MTL (triangulos/poligonos por fan, materiales de color Kd
o textura map_Kd PNG embebida) a GLB 2.0 binario con un prim por material:
baseColorFactor = Kd, o baseColorTexture si el material tiene map_Kd.

Pensado para los packs CC0 que llegan sin GLB (Quaternius via OpenGameArt).
Sin dependencias externas (struct + math). El GLB sale con un solo nodo y
una sola escena; la convencion es Y-up como el OBJ de origen.

Uso: python3 obj2glb.py in.obj out.glb [--scale s] [--zup]
"""
import json
import math
import os
import struct
import sys


def parse_mtl(path):
    kd = {}
    tex = {}
    cur = None
    if not os.path.exists(path):
        return kd, tex
    for line in open(path, encoding="utf-8", errors="replace"):
        t = line.split()
        if not t:
            continue
        if t[0] == "newmtl":
            cur = t[1]
        elif t[0] == "Kd" and cur:
            kd[cur] = [float(x) for x in t[1:4]]
        elif t[0] == "map_Kd" and cur and len(t) > 1:
            tex[cur] = os.path.join(os.path.dirname(path), t[-1])
    return kd, tex


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    opts = {a: True for a in sys.argv[1:] if a.startswith("--")}
    scale = 1.0
    for i, a in enumerate(sys.argv[1:]):
        if a == "--scale" and i + 2 < len(sys.argv):
            scale = float(sys.argv[i + 2])
    if len(args) < 2:
        raise SystemExit(__doc__)
    src, dst = args[0], args[1]

    verts, norms, uvs = [], [], []
    groups = []          # (material, [(i3, i3, i3) indices])
    cur_mtl = "default"
    mtllib = None
    for line in open(src, encoding="utf-8", errors="replace"):
        t = line.split()
        if not t or t[0] == "#":
            continue
        if t[0] == "mtllib":
            mtllib = os.path.join(os.path.dirname(src), t[1])
        elif t[0] == "usemtl":
            cur_mtl = t[1]
        elif t[0] == "v":
            x, y, z = float(t[1]), float(t[2]), float(t[3])
            if "--zup" in opts:
                x, y, z = x, z, -y
            verts.append((x * scale, y * scale, z * scale))
        elif t[0] == "vn":
            norms.append((float(t[1]), float(t[2]), float(t[3])))
        elif t[0] == "vt":
            uvs.append((float(t[1]), 1.0 - float(t[2])))
        elif t[0] == "f":
            idx = []
            for tok in t[1:]:
                p = tok.split("/")
                vi = int(p[0]) - 1
                ti = int(p[1]) - 1 if len(p) > 1 and p[1] else -1
                ni = int(p[2]) - 1 if len(p) > 2 and p[2] else -1
                idx.append((vi, ti, ni))
            for k in range(1, len(idx) - 1):
                tri = (idx[0], idx[k], idx[k + 1])
                if groups and groups[-1][0] == cur_mtl:
                    groups[-1][1].append(tri)
                else:
                    groups.append((cur_mtl, [tri]))

    kd, tex = parse_mtl(mtllib) if mtllib else ({}, {})

    out_v, out_n, out_t = [], [], []
    materials, meshes = [], []
    offsets = [0]
    for mtl, tris in groups:
        base = len(out_v)
        for tri in tris:
            for (vi, ti, ni) in tri:
                out_v.append(verts[vi])
                out_n.append(norms[ni] if 0 <= ni < len(norms) else (0.0, 1.0, 0.0))
                out_t.append(uvs[ti] if 0 <= ti < len(uvs) else (0.0, 0.0))
        count = len(tris) * 3
        meshes.append({
            "primitives": [{
                "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
                "indices": len(meshes) + 3,
                "material": len(materials),
                "mode": 4,
            }]
        })
        # los accessors se numeran al final; guardamos (base, count) por prim
        meshes[-1]["primitives"][0]["_base"] = base
        k = kd.get(mtl, [0.7, 0.7, 0.7])
        mat = {
            "pbrMetallicRoughness": {
                "baseColorFactor": [k[0], k[1], k[2], 1.0],
                "metallicFactor": 0.0,
                "roughnessFactor": 1.0,
            },
            "name": mtl,
        }
        if mtl in tex:
            mat["_texfile"] = tex[mtl]
        materials.append(mat)
        offsets.append(base + count)

    # recalcular accessors/indices reales
    acc_pos = {"bufferView": 0, "componentType": 5126, "count": len(out_v),
               "type": "VEC3",
               "min": [min(v[i] for v in out_v) for i in range(3)],
               "max": [max(v[i] for v in out_v) for i in range(3)]}
    acc_nor = {"bufferView": 1, "componentType": 5126, "count": len(out_n),
               "type": "VEC3"}
    acc_uvs = {"bufferView": 2, "componentType": 5126, "count": len(out_t),
               "type": "VEC2"}
    index_chunks = []
    acc_idx = []
    for mi, m in enumerate(meshes):
        base = m["primitives"][0].pop("_base")
        # los vertices se emitieron por grupo en orden; el index es secuencial
        idx_list = list(range(base, offsets[mi + 1]))
        idx_bytes = b"".join(struct.pack("<I", i) for i in idx_list)
        # un bufferView propio por mesh: cgltf no permite dos accessors con
        # byteOffset 0 sobre la misma vista ni vistas inexistentes
        acc_idx.append({"bufferView": 3 + mi, "componentType": 5125,
                        "count": len(idx_list), "type": "SCALAR"})
        index_chunks.append(idx_bytes)
        m["primitives"][0]["indices"] = 3 + mi

    bin_pos = b"".join(struct.pack("<fff", *v) for v in out_v)
    bin_nor = b"".join(struct.pack("<fff", *n) for n in out_n)
    bin_uvs = b"".join(struct.pack("<ff", *t) for t in out_t)

    def pad(b):
        return b + b"\0" * ((4 - len(b) % 4) % 4)

    blob = b""
    views = []
    for data in (bin_pos, bin_nor, bin_uvs):
        views.append({"buffer": 0, "byteOffset": len(blob),
                      "byteLength": len(data), "target": 34962})
        blob += pad(data)
    for data in index_chunks:
        views.append({"buffer": 0, "byteOffset": len(blob),
                      "byteLength": len(data), "target": 34963})
        blob += pad(data)

    # texturas embebidas: una bufferView (sin target) + image + texture
    # por PNG unico referenciado desde map_Kd
    tex_files = []
    for m in materials:
        f = m.pop("_texfile", None)
        if f and f not in tex_files:
            tex_files.append(f)
    images, textures = [], []
    tex_index = {}
    for f in tex_files:
        if os.path.exists(f):
            img = open(f, "rb").read()
            views.append({"buffer": 0, "byteOffset": len(blob),
                          "byteLength": len(img)})
            blob += pad(img)
            tex_index[f] = len(textures)
            images.append({"bufferView": len(views) - 1,
                           "mimeType": "image/png"})
            textures.append({"sampler": 0, "source": len(images) - 1})
    for m, (mtl, _) in zip(materials, groups):
        f = tex.get(mtl)
        if f and f in tex_index:
            m["pbrMetallicRoughness"]["baseColorTexture"] = {
                "index": tex_index[f]}
            m["pbrMetallicRoughness"]["baseColorFactor"] = [1.0, 1.0, 1.0, 1.0]

    gltf = {
        "asset": {"version": "2.0", "generator": "obj2glb.py (1th-finishline)"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0, "name": os.path.splitext(os.path.basename(src))[0]}],
        "meshes": [{"primitives": m["primitives"]} for m in meshes],
        "materials": materials,
        "accessors": [acc_pos, acc_nor, acc_uvs] + acc_idx,
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob)}],
    }
    if images:
        gltf["images"] = images
        gltf["textures"] = textures
        gltf["samplers"] = [{"magFilter": 9729, "minFilter": 9987,
                             "wrapS": 33071, "wrapT": 33071}]
    js = json.dumps(gltf, separators=(",", ":")).encode()
    js += b" " * ((4 - len(js) % 4) % 4)
    total = 12 + 8 + len(js) + 8 + len(blob)
    with open(dst, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, total))
        f.write(struct.pack("<I4s", len(js), b"JSON"))
        f.write(js)
        f.write(struct.pack("<I4s", len(blob), b"BIN\0"))
        f.write(blob)
    print("%s -> %s (%d verts, %d tris, %d materiales, %.1f KB)"
          % (os.path.basename(src), os.path.basename(dst), len(out_v),
             len(out_v) // 3, len(materials), total / 1024.0))


if __name__ == "__main__":
    main()
