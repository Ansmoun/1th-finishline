#!/usr/bin/env python3
"""A4 (#31): catalogo integrado de vinilos para la tienda del garage.

PNG procedurales 512x256 con alpha, obra propia (CC0), regenerables:
  python3 tools/gen_vinilos.py

El nombre codifica la categoria de la galeria: <categoria>_<var>.png
(llama, tribal, franjas, sol, racing).
"""
import math
import os
import struct
import zlib

W, H = 512, 256
OUT = os.path.join(os.path.dirname(__file__), "..", "assets", "vinilos")


def canvas():
    return [[(0, 0, 0, 0) for _ in range(W)] for _ in range(H)]


def put(px, x, y, c):
    if 0 <= x < W and 0 <= y < H:
        r, g, b, a = px[y][x]
        cr, cg, cb, ca = c
        na = ca / 255.0
        px[y][x] = (int(r * (1 - na) + cr * na), int(g * (1 - na) + cg * na),
                    int(b * (1 - na) + cb * na), min(255, max(a, ca)))


def fill_circle(px, cx, cy, rad, c):
    for y in range(int(cy - rad), int(cy + rad) + 1):
        for x in range(int(cx - rad), int(cx + rad) + 1):
            d2 = (x - cx) ** 2 + (y - cy) ** 2
            if d2 <= rad * rad:
                put(px, x, y, c)


def thick_line(px, x0, y0, x1, y1, w, c):
    n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
    for i in range(n + 1):
        t = i / n
        x = x0 + (x1 - x0) * t
        y = y0 + (y1 - y0) * t
        fill_circle(px, x, y, w / 2, c)


def flame(px, base_x, top_y, h, w, c, seed=1.0):
    rnd = seed
    for i in range(46):
        t = i / 46.0
        y = top_y + h * t
        sway = math.sin(t * 9.0 + seed) * (w * 0.45) * (1.0 - t * 0.35)
        ww = w * (0.18 + 0.82 * math.sin(t * math.pi) ** 0.7)
        for dx in range(-int(ww), int(ww) + 1, 2):
            jitter = math.sin((i * 2654435761 + seed * 97) % 65536) * (ww * 0.10)
            put(px, int(base_x + sway + jitter + dx), int(y), c)


def save(name, px):
    os.makedirs(OUT, exist_ok=True)
    raw = b""
    for y in range(H):
        raw += b"\x00"
        for x in range(W):
            r, g, b, a = px[y][x]
            raw += struct.pack("BBBB", r, g, b, a)
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(raw, 9))
           + chunk(b"IEND", b""))
    path = os.path.join(OUT, name)
    with open(path, "wb") as f:
        f.write(png)
    print("generado", os.path.normpath(path))


def vin_llama():
    px = canvas()
    c = (235, 60, 20, 255)
    c2 = (250, 160, 30, 235)
    for k in range(3):
        x = 110 + k * 150
        flame(px, x, 30, H - 70, 70, c, seed=k * 2.1 + 1)
        flame(px, x, 55, H - 130, 34, c2, seed=k * 3.7 + 9)
    save("llama_doble.png", px)


def vin_tribal():
    px = canvas()
    c = (20, 20, 28, 255)
    for k in range(5):
        y0 = 40 + k * 40
        x = 20
        while x < W - 30:
            thick_line(px, x, y0 + math.sin(x * 0.045 + k) * 22,
                       x + 26, y0 + math.sin((x + 26) * 0.045 + k) * 22, 9, c)
            x += 26
    save("tribal_ondas.png", px)


def vin_franjas():
    px = canvas()
    a = (245, 245, 248, 255)
    b = (200, 30, 40, 255)
    for i in range(6):
        x0 = 40 + i * 74
        c = a if i % 2 == 0 else b
        for w in range(26):
            for y in range(H):
                put(px, x0 + w, y, c)
    save("franjas_seis.png", px)


def vin_sol():
    px = canvas()
    c = (215, 40, 50, 255)
    cx, cy, r = W // 2, H // 2, 96
    fill_circle(px, cx, cy, r, c)
    for k in range(16):
        ang = k * math.pi / 8
        thick_line(px, cx + math.cos(ang) * (r + 6), cy + math.sin(ang) * (r + 6),
                   cx + math.cos(ang) * (r + 38), cy + math.sin(ang) * (r + 38), 8, c)
    save("sol_naciente.png", px)


def vin_racing():
    px = canvas()
    c = (16, 16, 20, 255)
    w = 66
    x0 = 96
    for y in range(H):
        off = int(14 * math.sin(y * 0.02))
        for k in range(w):
            put(px, x0 + off + k, y, c)
            put(px, x0 + off + k + w + 26, y, c)
    save("racing_doble.png", px)


def vin_kamon():
    px = canvas()
    c = (245, 240, 230, 255)
    cx, cy = W // 2, H // 2
    fill_circle(px, cx, cy, 100, (c[0], c[1], c[2], 0))
    for k in range(3):
        r = 100 - k * 26
        for ang in range(0, 360, 2):
            a = math.radians(ang)
            for rr in range(r - 5, r):
                put(px, int(cx + math.cos(a) * rr), int(cy + math.sin(a) * rr), c)
    for k in range(8):
        a = math.radians(k * 45)
        x, y = cx + math.cos(a) * 60, cy + math.sin(a) * 60
        fill_circle(px, x, y, 14, c)
    save("kamon_circulos.png", px)


def vin_rayo():
    px = canvas()
    c = (255, 210, 40, 255)
    pts = [(300, 10), (200, 110), (260, 120), (170, 246)]
    for i in range(len(pts) - 1):
        thick_line(px, *pts[i], *pts[i + 1], 26, c)
    save("rayo_golpe.png", px)


if __name__ == "__main__":
    vin_llama()
    vin_tribal()
    vin_franjas()
    vin_sol()
    vin_racing()
    vin_kamon()
    vin_rayo()
