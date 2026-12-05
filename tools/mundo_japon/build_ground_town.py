#!/usr/bin/env python3
"""Textura urbana tileable para la zona de ciudad (backlog 6 / T5).

Genera assets/mundo_japon/ground_town.png (512x512): detalle de suelo urbano
(hormigon/asfalto desgastado) en gris neutro, para que el vertex color de
GroundColorH siga mandando el tono. Losas de 4 m con juntas de dilatacion,
grietas finas y manchas de desgaste. Tileable por construccion (todo el
ruido es envolvente y las juntas caen en multiplos de 128 px).

SEED 14 (nueva, documentada en MUNDO_ABIERTO 12.12): NO toca las seeds
11/12/13 de las texturas existentes; ground.png y compania quedan byte a
byte identicos.

Uso: python3 build_ground_town.py   (JPN_OUT_DIR para el destino)
"""
import math
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build_japon import tile_noise

OUT_DIR = os.environ.get("JPN_OUT_DIR", "assets/mundo_japon")
SIZE = 512
LOSA = 128
OFF = 64  # reticula desplazada: ninguna junta cae en el borde del tile


def main():
    rng = np.random.default_rng(14)
    v = 178.0 + tile_noise(SIZE, rng,
                           [(8, 14.0), (32, 12.0), (128, 10.0), (256, 7.0)])

    yy, xx = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32)
    joint = np.zeros((SIZE, SIZE), dtype=np.float32)
    for k in range(OFF, SIZE + OFF, LOSA):
        joint = np.maximum(joint, np.exp(-((np.minimum(
            (xx - k) % SIZE, (k - xx) % SIZE)) / 1.6) ** 2))
        joint = np.maximum(joint, np.exp(-((np.minimum(
            (yy - k) % SIZE, (k - yy) % SIZE)) / 1.6) ** 2))
    v -= joint * 34.0

    tint = np.array([float(rng.uniform(-9.0, 9.0)) for _ in range(16)],
                    dtype=np.float32).reshape(4, 4)
    cix = ((((xx - OFF) % SIZE) / LOSA).astype(int) % 4).astype(int)
    ciy = ((((yy - OFF) % SIZE) / LOSA).astype(int) % 4).astype(int)
    v += tint[ciy, cix]

    for _ in range(6):
        cx, cy = int(rng.integers(0, SIZE)), int(rng.integers(0, SIZE))
        ang = float(rng.uniform(0.0, 2.0 * math.pi))
        segs = int(rng.integers(3, 7))
        px, py = float(cx), float(cy)
        for _s in range(segs):
            ln = float(rng.uniform(18.0, 60.0))
            ang += float(rng.uniform(-0.7, 0.7))
            nx, ny = px + math.cos(ang) * ln, py + math.sin(ang) * ln
            steps = int(ln)
            for t in range(steps):
                qx = int(round(px + (nx - px) * t / steps)) % SIZE
                qy = int(round(py + (ny - py) * t / steps)) % SIZE
                for dy in (-1, 0):
                    for dx in (-1, 0):
                        v[(qy + dy) % SIZE, (qx + dx) % SIZE] -= 26.0
            px, py = nx, ny

    for _ in range(26):
        gx, gy = int(rng.integers(0, SIZE)), int(rng.integers(0, SIZE))
        r = int(rng.integers(4, 14))
        gv = float(rng.uniform(-26.0, -6.0))
        for dy in range(-r, r + 1):
            for dx in range(-r, r + 1):
                d2 = (dx * dx + dy * dy) / float(r * r)
                if d2 <= 1.0:
                    v[(gy + dy) % SIZE, (gx + dx) % SIZE] += gv * (1.0 - d2)

    img = np.zeros((SIZE, SIZE, 3), dtype=np.float32)
    img[:, :, 0] = v
    img[:, :, 1] = v
    img[:, :, 2] = v + 1.5
    out = os.path.join(OUT_DIR, "ground_town.png")
    Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).save(
        out, optimize=True)
    print("escrito %s (512x512, seed 14, losas %d px = 4 m)" % (out, LOSA))


if __name__ == "__main__":
    main()
