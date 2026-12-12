#!/usr/bin/env python3
"""Sonda CI: alfa parcial (1..254) en las texturas RGBA embebidas en los
GLBs de assets/. rlsw mezcla el alfa parcial como transparencia y en
software el orden de dibujado no siempre basta (leccion del Hito 6 con
la "aura" de las copas): toda textura nueva con alfa parcial relevante
es un bug de conversion (acc2glb.py y car_pipeline.py deben binarizar
con cutoff 0.5). Los GLBs aprobados con alfa parcial INTENCIONAL
(alphaMode MASK, p. ej. r34_toon.glb) van en la whitelist.

Uso: python3 tools/glb_alfa_scan.py [UMBL_PX]
     (los nombres de archivo en WHITELIST se saltan)
Salida: linea por GLB fuera de umbral; exit 1 si hay alguno.
"""
import glob
import io
import json
import struct
import sys

from PIL import Image
import numpy as np

UMBRAL_DEFECTO = 1000  # pixeles de alfa parcial por GLB

# GLBs con alfa parcial legitima (alphaMode MASK declarado en el material):
WHITELIST = {
    "r34_toon.glb",  # light_front MASK, 51.548 px (veredicto admin pendiente)
}


def chunks(path):
    d = open(path, "rb").read()
    total = struct.unpack_from("<I", d, 8)[0]
    off, out = 12, []
    while off < total:
        clen, ctype = struct.unpack_from("<I4s", d, off)
        out.append((ctype.rstrip(b"\x00"), d[off + 8:off + 8 + clen]))
        off += 8 + clen
    return out


def parcial_px(path):
    ch = chunks(path)
    js = json.loads(ch[0][1])
    binc = ch[1][1] if len(ch) > 1 else b""
    part = 0
    for im in js.get("images", []):
        if "bufferView" not in im:
            continue
        bv = js["bufferViews"][im["bufferView"]]
        data = binc[bv.get("byteOffset", 0):
                    bv.get("byteOffset", 0) + bv["byteLength"]]
        try:
            img = Image.open(io.BytesIO(data))
        except Exception:
            continue
        if img.mode not in ("RGBA", "LA"):
            continue
        a = np.array(img.convert("RGBA"))[..., 3]
        part += int(((a > 0) & (a < 255)).sum())
    return part


def main():
    umbral = int(sys.argv[1]) if len(sys.argv) > 1 else UMBRAL_DEFECTO
    fails = 0
    for p in sorted(glob.glob("assets/**/*.glb", recursive=True)):
        if p.split("/")[-1] in WHITELIST:
            continue
        n = parcial_px(p)
        if n > umbral:
            print(f"FAIL {p}: {n} px de alfa parcial (umbral {umbral})")
            fails += 1
    print(f"glb_alfa_scan: {fails} GLBs fuera de umbral")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
