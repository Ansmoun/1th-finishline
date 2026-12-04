#!/usr/bin/env python3
"""Extract Sutemo VN sprite PSDs into per-part PNGs (paperdoll structure).

Usage: extract_sutemo.py <psd> <outdir>
Groups -> folders; hair style groups -> subfolder; color/style layers -> files.
"""
import os
import sys
import re
from psd_tools import PSDImage

def slug(s):
    s = s.strip().lower()
    s = re.sub(r"[^a-z0-9]+", "_", s)
    return s.strip("_")

def walk(layer, path, out):
    if layer.is_group():
        for child in layer:
            walk(child, path + [slug(layer.name)], out)
    else:
        if layer.kind != "pixel" or layer.bbox[2] <= layer.bbox[0]:
            return
        name = layer.name.strip()
        rel = "/".join(path + [slug(name)]) + ".png"
        dest = os.path.join(out, rel)
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        img = layer.topil()
        if img is None:
            img = layer.composite(force=True)
        if img is None:
            return
        img.convert("RGBA").save(dest)

def main():
    psd_path, outdir = sys.argv[1], sys.argv[2]
    psd = PSDImage.open(psd_path)
    os.makedirs(outdir, exist_ok=True)
    n = 0
    for layer in psd:
        if layer.name.strip().lower() == "paper":
            continue
        before = sum(len(f) for _, _, f in os.walk(outdir))
        walk(layer, [], outdir)
        after = sum(len(f) for _, _, f in os.walk(outdir))
        n += after - before
    print(f"{n} layers -> {outdir}")

if __name__ == "__main__":
    main()
