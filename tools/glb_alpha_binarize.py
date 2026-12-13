#!/usr/bin/env python3
"""Binariza el canal alfa de las texturas PNG embebidas en un GLB, sin
regenerar la geometria (los accessors/indices quedan intactos; leccion
del Hito 6: regenerar el GLB de una pista aprobada puede desalinear
rails/mascaras).

Problema que resuelve: rlsw mezcla alfa parcial (1..254) como
transparencia, y en software el orden de dibujado no basta: la falda
translucida de copas/vallas produce "aura" (inframundo teñido). Con el
cutoff 0.5 la falda desaparece. Es la misma binarizacion que acc2glb.py
aplica al convertir, hecha in-place sobre GLBs ya aprobados.

Los PNG re-codificados se reinsertan en el chunk BIN: si caben en su
hueco se rellenan con ceros (bufferView.byteLength se actualiza); si no,
se anexan al final del BIN alineado a 4 y el bufferView se reubica.

Uso: python3 tools/glb_alpha_binarize.py ENTRADA.glb SALIDA.glb
Salida: por imagen, pixeles de alfa parcial antes -> despues.
"""
import io
import json
import struct
import sys

import numpy as np
from PIL import Image


def read_glb(path):
    d = open(path, "rb").read()
    assert d[:4] == b"glTF", path
    total = struct.unpack_from("<I", d, 8)[0]
    off, chunks = 12, []
    while off < total:
        clen, ctype = struct.unpack_from("<I4s", d, off)
        chunks.append((ctype.rstrip(b"\x00"), d[off + 8:off + 8 + clen]))
        off += 8 + clen
    return chunks


def write_glb(path, js, bin_data):
    js_bytes = json.dumps(js, separators=(",", ":"),
                          ensure_ascii=False).encode("utf8")
    pad = (4 - len(js_bytes) % 4) % 4
    js_bytes += b" " * pad
    bin_pad = (4 - len(bin_data) % 4) % 4
    bin_data += b"\x00" * bin_pad
    out = b"glTF" + struct.pack("<II", 2, 12 + 8 + len(js_bytes) +
                                8 + len(bin_data))
    out += struct.pack("<I4s", len(js_bytes), b"JSON") + js_bytes
    out += struct.pack("<I4s", len(bin_data), b"BIN\x00") + bin_data
    open(path, "wb").write(out)


def compactar(js, bin_data):
    """Reempaqueta el BIN en orden de bufferViews quitando huecos y vistas
    vacias (dedupe). CRITICO: cada byteOffset nuevo debe ser multiplo de 4:
    raylib (rmodels.c LOAD_ATTRIBUTE) divide offset/sizeof(componente) con
    division entera; un offset no alineado se trunca y los vertices se leen
    desplazados (verificado 2026-12-13: wheel_dump count=0 con basura en
    bounding boxes)."""
    plan = []
    cursor = 0
    for bv in js.get("bufferViews", []):
        ln = bv.get("byteLength", 0)
        if ln <= 0:
            plan.append((bv, cursor, 0))
            continue
        cursor += (-cursor) % 4
        off = bv.get("byteOffset", 0)
        if off + ln > len(bin_data):
            return bin_data, 0
        plan.append((bv, cursor, ln))
        cursor += ln
    while cursor % 4:
        cursor += 1
    if cursor >= len(bin_data):
        return bin_data, 0
    nuevo = bytearray(cursor)
    for bv, off, ln in plan:
        if ln <= 0:
            bv["byteOffset"] = off
            continue
        old = bv.get("byteOffset", 0)
        nuevo[off:off + ln] = bin_data[old:old + ln]
        bv["byteOffset"] = off
    return nuevo, len(bin_data) - len(nuevo)


def main():
    src, dst = sys.argv[1], sys.argv[2]
    chunks = read_glb(src)
    js = json.loads(chunks[0][1])
    bin_data = bytearray(chunks[1][1]) if len(chunks) > 1 else bytearray()
    fixed = 0
    for im in js.get("images", []):
        if "bufferView" not in im:
            continue
        bv = js["bufferViews"][im["bufferView"]]
        off, ln = bv.get("byteOffset", 0), bv["byteLength"]
        try:
            img = Image.open(io.BytesIO(bytes(bin_data[off:off + ln])))
        except Exception:
            continue
        if img.mode not in ("RGBA", "LA"):
            continue
        a = np.array(img.convert("RGBA"))[..., 3]
        partial = int(((a > 0) & (a < 255)).sum())
        if (a >= 255).all():
            continue
        if img.mode == "P" or img.mode == "L":
            continue
        rgba = np.array(img.convert("RGBA"))
        if partial > 0:
            rgba[..., 3] = np.where(rgba[..., 3] >= 128, 255, 0)
        binaria = not ((rgba[..., 3] > 0) & (rgba[..., 3] < 255)).any()
        buf = io.BytesIO()
        Image.fromarray(rgba, "RGBA").save(buf, "PNG", optimize=True)
        new = buf.getvalue()
        # NOTA: NO paletizar (PNG modo P con tRNS): stb lo decodifica pero
        # el render por software (rlsw) hace SEGFAULT al subir esa textura
        # (verificado 2026-12-13: ae86/evorally/celica wheel_dump 139).
        name = im.get("name", im.get("uri", "?"))
        if len(new) <= ln:
            bin_data[off:off + ln] = new + b"\x00" * (ln - len(new))
            bv["byteLength"] = len(new)
        else:
            while len(bin_data) % 4:
                bin_data.append(0)
            noff = len(bin_data)
            bin_data += new
            bv["byteOffset"] = noff
            bv["byteLength"] = len(new)
        fixed += 1
        print(f"  {name}: alfa parcial {partial} -> 0 ({len(new)} bytes)")
    dedup = 0
    vistos = {}
    for im in js.get("images", []):
        if "bufferView" not in im:
            continue
        bv = js["bufferViews"][im["bufferView"]]
        off, ln = bv.get("byteOffset", 0), bv["byteLength"]
        datos = bytes(bin_data[off:off + ln])
        if datos in vistos:
            if im["bufferView"] != vistos[datos]:
                im["bufferView"] = vistos[datos]
                bv["byteLength"] = 0
                dedup += 1
        else:
            vistos[datos] = im["bufferView"]
    if dedup:
        print(f"  {dedup} imagenes duplicadas -> bufferView compartido")
    bin_data, ahorrados = compactar(js, bin_data)
    if ahorrados:
        print(f"  BIN compactado: {ahorrados} bytes liberados")
    if js.get("buffers"):
        js["buffers"][0]["byteLength"] = len(bin_data)
    write_glb(dst, js, bytes(bin_data))

    chk = json.loads(read_glb(dst)[0][1])
    assert len(chk.get("images", [])) == len(js.get("images", []))
    print(f"{dst}: {fixed} imagenes binarizadas; JSON re-parseado OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
