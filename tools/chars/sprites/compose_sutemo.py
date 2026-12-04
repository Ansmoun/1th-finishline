#!/usr/bin/env python3
"""Compose Sutemo paperdoll combos manually from PSD layers (z-order safe).

Usage: compose_sutemo.py <psd> <spec>... where spec = key=value pairs:
  hair_style=..., color=..., outfit=..., expression=..., out=...,
  accessories=black_glasses,choker (optional)
"""
import sys
from psd_tools import PSDImage

def low(s):
    return s.strip().lower()

def main():
    psd_path = sys.argv[1]
    opts = dict(a.split("=", 1) for a in sys.argv[2:])
    psd = PSDImage.open(psd_path)
    W, H = psd.size
    canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))

    hair_style = opts.get("hair_style", "").lower()
    hair_front = opts.get("hair_style_front", hair_style).lower()
    hair_behind = opts.get("hair_style_behind", hair_style).lower()
    color = opts["color"].lower()
    outfit = opts["outfit"].lower()
    expr = opts["expression"].lower()
    accs = set(opts.get("accessories", "").split(",")) - {""}

    def include(top_name, layer_path, layer):
        names = [low(n) for n in layer_path] + [low(layer.name)]
        if top_name == "hair behind":
            style_i = 1 if names[0] == top_name else 0
            if len(names) - style_i >= 2:
                return names[style_i] == hair_behind and names[style_i + 1] == color
            return names[style_i] == hair_behind
        if top_name in ("hairfront", "hair front"):
            style_i = 1 if names[0] in ("hairfront", "hair front") else 0
            if len(names) - style_i >= 2:
                return names[style_i] == hair_front and names[style_i + 1] == color
            return names[style_i] == hair_front
        if top_name in ("costume", "outfit"):
            return names[-1] == outfit
        if top_name == "expression":
            return names[-1] == expr
        if top_name in ("accessories", "glasses"):
            return names[-1] in accs
        if top_name == "blush":
            return False
        return True

    def walk(layer, top_name, path):
        if layer.is_group():
            for c in layer:
                walk(c, top_name, path + [c.name])
        else:
            if layer.kind != "pixel" or layer.size[0] <= 0:
                return
            if not include(top_name, path, layer):
                return
            img = layer.topil()
            if img is None:
                img = layer.composite(force=True)
            canvas.alpha_composite(img.convert("RGBA"), (layer.offset[0], layer.offset[1]))

    for layer in psd:
        name = low(layer.name)
        if name in ("paper", "layer 1"):
            continue
        walk(layer, name, [layer.name])

    bbox = canvas.getbbox()
    canvas = canvas.crop(bbox)
    canvas.save(opts["out"])
    print(opts["out"], canvas.size)

from PIL import Image
if __name__ == "__main__":
    main()
