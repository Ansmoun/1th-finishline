#!/usr/bin/env python3
"""Convierte glTF 2.0 (.gltf con .bin externo, o .glb con imagenes externas)
a GLB 2.0 autocontenido: el buffer BIN se incrusta como chunk BIN y las
imagenes externas se embeden como bufferViews con mimeType.

Pensado para los packs CC0 que traen .gltf+bin+png (KayKit) o .glb con
textura externa (Kenney). Sin dependencias (json+struct+base64).

Uso: python3 gltf2glb.py in.gltf|in.glb out.glb
"""
import base64
import json
import os
import struct
import sys


def read_source(g, src, base):
    if "uri" not in src:
        return None
    uri = src["uri"]
    if uri.startswith("data:"):
        return base64.b64decode(uri.split(",", 1)[1])
    return open(os.path.join(base, uri), "rb").read()


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    src, dst = sys.argv[1], sys.argv[2]
    base = os.path.dirname(os.path.abspath(src))

    if src.lower().endswith(".glb"):
        raw = open(src, "rb").read()
        jl = struct.unpack("<I", raw[12:16])[0]
        g = json.loads(raw[20:20 + jl])
        pos = 20 + jl
        binchunk = b""
        while pos + 8 <= len(raw):
            cl, ct = struct.unpack("<I4s", raw[pos:pos + 8])
            if ct == b"BIN\0":
                binchunk = raw[pos + 8:pos + 8 + cl]
            pos += 8 + cl
    else:
        g = json.load(open(src, encoding="utf-8", errors="replace"))
        buffers = g.get("buffers", [])
        if buffers and "uri" in buffers[0]:
            u = buffers[0]["uri"]
            binchunk = (base64.b64decode(u.split(",", 1)[1])
                        if u.startswith("data:")
                        else open(os.path.join(base, u), "rb").read())

    images = g.get("images", [])
    img_refs = []
    blob = binchunk + b"\0" * ((4 - len(binchunk) % 4) % 4)
    for img in images:
        data = read_source(g, img, base)
        if data is None:
            img_refs.append(None)
            continue
        view = {"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)}
        blob += data + b"\0" * ((4 - len(data) % 4) % 4)
        g.setdefault("bufferViews", []).append(view)
        mime = "image/png" if data[1:4] == b"PNG" else "image/jpeg"
        img_refs.append({"bufferView": len(g["bufferViews"]) - 1,
                         "mimeType": mime})
    if img_refs:
        for img, ref in zip(images, img_refs):
            if ref:
                img.clear()
                img.update(ref)
        g.setdefault("samplers", [{"magFilter": 9729, "minFilter": 9987,
                                   "wrapS": 10497, "wrapT": 10497}])
    # un solo buffer: el chunk BIN
    g["buffers"] = [{"byteLength": len(blob)}]
    for b in g.get("bufferViews", []):
        b["buffer"] = 0

    js = json.dumps(g, separators=(",", ":")).encode()
    js += b" " * ((4 - len(js) % 4) % 4)
    total = 12 + 8 + len(js) + 8 + len(blob)
    with open(dst, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, total))
        f.write(struct.pack("<I4s", len(js), b"JSON"))
        f.write(js)
        f.write(struct.pack("<I4s", len(blob), b"BIN\0"))
        f.write(blob)
    print("%s -> %s (%d imagenes embebidas, %.1f KB)"
          % (os.path.basename(src), os.path.basename(dst), len(img_refs),
             total / 1024.0))


if __name__ == "__main__":
    main()
