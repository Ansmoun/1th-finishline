#!/usr/bin/env python3
"""Compone laminas de contacto desde tiles de lamina_asset.py (PIL).

Uso:
  python3 tools/lamina_compose.py <tiles_dir> <out_dir> <lista_ids...>

Cada id genera <out_dir>/lamina_<id>.png (2x2 o 1x3 segun tiles presentes).
Con --sheet OUT genera ademas una hoja de contacto con el primer tile de
cada id en una rejilla etiquetada.
"""
import os
import sys

from PIL import Image, ImageDraw

tiles_dir = sys.argv[1]
out_dir = sys.argv[2]
args = [a for a in sys.argv[3:] if not a.startswith("--")]
sheet_out = None
if "--sheet" in sys.argv:
    sheet_out = sys.argv[sys.argv.index("--sheet") + 1]

os.makedirs(out_dir, exist_ok=True)
ORDER = ["34f", "side", "34r", "hi"]
first_tiles = {}

for aid in args:
    tiles = []
    for v in ORDER:
        p = os.path.join(tiles_dir, "%s_%s.png" % (aid, v))
        if os.path.exists(p):
            tiles.append(Image.open(p).convert("RGB"))
    if not tiles:
        print("SIN_TILES", aid)
        continue
    first_tiles[aid] = tiles[0]
    n = len(tiles)
    cols = 2 if n >= 2 else 1
    rows = (n + 1) // 2 if n > 1 else 1
    w, h = tiles[0].size
    PAD = 6
    LABEL_H = 24
    W = cols * w + (cols + 1) * PAD
    H = rows * h + (rows + 1) * PAD + LABEL_H
    sheet = Image.new("RGB", (W, H), (24, 24, 28))
    d = ImageDraw.Draw(sheet)
    for i, t in enumerate(tiles):
        x = PAD + (i % cols) * (w + PAD)
        y = PAD + (i // cols) * (h + PAD)
        sheet.paste(t, (x, y))
    d.text((PAD + 2, H - LABEL_H + 5), aid, fill=(235, 235, 235))
    out = os.path.join(out_dir, "lamina_%s.png" % aid)
    sheet.save(out)
    print("LAMINA_OK", out)

if sheet_out:
    ids = list(first_tiles.keys())
    cols = 6
    rows = (len(ids) + cols - 1) // cols
    tw, th = 320, 200
    PAD = 6
    LABEL_H = 18
    W = cols * (tw + PAD) + PAD
    H = rows * (th + LABEL_H + PAD) + PAD
    sheet = Image.new("RGB", (W, H), (18, 18, 22))
    d = ImageDraw.Draw(sheet)
    for i, aid in enumerate(ids):
        t = first_tiles[aid].resize((tw, th))
        x = PAD + (i % cols) * (tw + PAD)
        y = PAD + (i // cols) * (th + LABEL_H + PAD)
        sheet.paste(t, (x, y))
        d.text((x + 2, y + th + 3), aid, fill=(225, 225, 225))
    sheet.save(sheet_out)
    print("SHEET_OK", sheet_out, len(ids), "assets")
