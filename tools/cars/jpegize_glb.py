#!/usr/bin/env python3
"""Re-codifica a JPEG las texturas PNG de un GLB cuando su alfa no se usa.

QUEJAS 2026-12-12 (peso de assets): los PNG fotograficos del autor pesan
~1 MB por 1024px y el exportador de Blender los conserva (o los vuelve a
meter como PNG cuando la imagen tiene canal alfa). Operar sobre el GLB
final es determinista: PNG con alfa opaco (o sin canal alfa) -> JPEG q85
(por defecto; --q N baja la calidad para meter coches pesados en los 3 MB).

Uso: python3 tools/cars/jpegize_glb.py <archivo.glb> [salida.glb]
Imprime 'JPEGIZED <n> <antes>KB <despues>KB'. Exit 0 siempre que el GLB
siga parseando; sin conversiones deja el archivo intacto.
"""
import io
import json
import struct
import sys
import sys as _sys
QUAL = int(_sys.argv[_sys.argv.index("--q") + 1]) if "--q" in _sys.argv else 85

try:
    from PIL import Image
except ImportError:
    print("JPEGIZED 0 0 0 (sin PIL)")
    sys.exit(0)


def main():
    src = sys.argv[1]
    dst = sys.argv[2] if len(sys.argv) > 2 else src
    d = open(src, "rb").read()
    magic, ver, total = struct.unpack_from("<4sII", d, 0)
    assert magic == b"glTF", "no es un GLB"
    off = 12
    js = None
    binc = b""
    while off < len(d):
        ln, typ = struct.unpack_from("<I4s", d, off)
        off += 8
        chunk = d[off:off + ln]
        if typ.rstrip(b"\x00") == b"JSON":
            js = json.loads(chunk)
        elif typ.rstrip(b"\x00") == b"BIN":
            binc = chunk
        off += ln
    views = js.get("bufferViews", [])
    imgs = js.get("images", [])
    # una sola conversion por bufferView (imagenes duplicadas comparten)
    repl = {}
    n_conv = 0
    before = len(binc)
    for img in imgs:
        if img.get("mimeType") != "image/png" or "bufferView" not in img:
            continue
        bvi = img["bufferView"]
        if bvi in repl:
            continue
        bv = views[bvi]
        data = binc[bv.get("byteOffset", 0):
                    bv.get("byteOffset", 0) + bv["byteLength"]]
        try:
            im = Image.open(io.BytesIO(data))
        except Exception:
            continue
        if im.mode not in ("RGBA", "LA", "PA"):
            pass
        elif "A" in im.getbands():
            alpha = im.getchannel("A")
            lo, hi = alpha.getextrema()
            if lo < 250:
                continue
        out = io.BytesIO()
        im.convert("RGB").save(out, "JPEG", quality=QUAL)
        nb = out.getvalue()
        if len(nb) >= len(data):
            continue
        repl[bvi] = nb
        img["mimeType"] = "image/jpeg"
        n_conv += 1
    if n_conv == 0:
        print("JPEGIZED 0 %d %d" % (before // 1024, before // 1024))
        return
    # reconstruir el chunk BIN: offsets acumulados, alineacion 4 bytes
    new_bin = bytearray()
    new_views = []
    owner = {}
    for img in imgs:  # marca los bufferViews que son imagenes convertidas
        if "bufferView" in img:
            owner[img["bufferView"]] = True
    for i, bv in enumerate(views):
        pad = (-len(new_bin)) % 4
        new_bin += b"\x00" * pad
        if i in repl:
            data = repl[i]
        else:
            base = bv.get("byteOffset", 0)
            data = binc[base:base + bv["byteLength"]]
        nv = dict(bv)
        nv["byteOffset"] = len(new_bin)
        nv["byteLength"] = len(data)
        for k in ("byteStride", "target"):
            nv.pop(k, None) if k not in bv else None
        if "byteStride" in bv:
            nv["byteStride"] = bv["byteStride"]
        if "target" in bv:
            nv["target"] = bv["target"]
        new_views.append(nv)
        new_bin += data
    while len(new_bin) % 4:
        new_bin += b"\x00"
    js["bufferViews"] = new_views
    if js.get("buffers"):
        js["buffers"][0]["byteLength"] = len(new_bin)
    js_chunk = json.dumps(js, separators=(",", ":")).encode("utf-8")
    while len(js_chunk) % 4:
        js_chunk += b" "
    total = 12 + 8 + len(js_chunk) + 8 + len(new_bin)
    out = struct.pack("<4sII", b"glTF", 2, total)
    out += struct.pack("<I4s", len(js_chunk), b"JSON") + js_chunk
    out += struct.pack("<I4s", len(new_bin), b"BIN\x00") + bytes(new_bin)
    open(dst, "wb").write(out)
    print("JPEGIZED %d %d %d" % (n_conv, before // 1024, len(new_bin) // 1024))


if __name__ == "__main__":
    main()
