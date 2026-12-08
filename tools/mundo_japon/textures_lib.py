"""Texturas del corredor (ground/road/tree) — lib compartida.

Fuente de verdad para build_japon.py y regen_textures.py (via rapida para
iterar texturas sin reconstruir el mundo entero). Semillas fijas: los PNG
son reproducibles byte a byte.
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR_DEFAULT = os.path.join(HERE, "..", "..", "assets", "mundo_japon")


def _blur_wrap(up, k):
    ker = np.exp(-0.5 * (np.arange(-k, k + 1) / (k / 2.0)) ** 2)
    ker /= ker.sum()
    pad = k
    up = np.pad(up, ((pad, pad), (0, 0)), mode='wrap')
    up = np.apply_along_axis(
        lambda c: np.convolve(c, ker, 'valid'), 0, up)
    up = np.pad(up, ((0, 0), (pad, pad)), mode='wrap')
    up = np.apply_along_axis(
        lambda c: np.convolve(c, ker, 'valid'), 1, up)
    return up


def tile_noise(size, rng, octaves):
    acc = np.zeros((size, size), dtype=np.float32)
    for cells, amp in octaves:
        g = (rng.random((cells, cells)) * 255.0).astype(np.uint8)
        up = np.repeat(np.repeat(g, size // cells, axis=0),
                       size // cells, axis=1).astype(np.float32)
        acc += (_blur_wrap(up, max(1, size // cells // 3)) / 255.0 - 0.5) \
            * 2.0 * amp
    return acc


def make_ground(size=512, seed=11):
    """Pasto de montana tileable con manchas secas, musgo y speckle."""
    rng = np.random.default_rng(seed)
    n = tile_noise(size, rng, [(8, 20.0), (32, 18.0), (128, 15.0)])
    n += (rng.random((size, size)) - 0.5) * 26.0
    base = np.zeros((size, size, 3), dtype=np.float32)
    base[:, :, 0] = 148.0 + n * 1.05
    base[:, :, 1] = 170.0 + n * 1.30
    base[:, :, 2] = 116.0 + n * 0.95
    dry = tile_noise(size, rng, [(8, 1.0)])
    dw = np.clip((dry - 0.16) * 4.0, 0.0, 1.0)
    base[:, :, 0] += dw * 46.0
    base[:, :, 1] += dw * 22.0
    base[:, :, 2] -= dw * 8.0
    moss = tile_noise(size, rng, [(8, 1.0)])
    mw = np.clip((moss - 0.30) * 5.0, 0.0, 1.0)
    base[:, :, 0] -= mw * 36.0
    base[:, :, 1] += mw * 12.0
    base[:, :, 2] += mw * 12.0
    for _ in range(300):
        gx = int(rng.integers(0, size))
        gy = int(rng.integers(0, size))
        gr = int(rng.integers(1, 4))
        gv = float(rng.uniform(-30.0, 34.0))
        for dy in range(-gr, gr + 1):
            for dx in range(-gr, gr + 1):
                base[(gy + dy) % size, (gx + dx) % size] += \
                    gv * (1.0 - 0.22 * (abs(dy) + abs(dx)))
    blade = rng.random((size, size))
    bx, by = np.meshgrid(np.arange(size), np.arange(size))
    blade_dir = (np.sin(bx * 0.9 + by * 0.3) + np.cos(by * 0.7)) * 0.5
    speck = (blade > 0.80).astype(np.float32) * (10.0 + 8.0 * blade_dir) - \
            (blade < 0.05).astype(np.float32) * (10.0 + 6.0 * blade_dir)
    base[:, :, 1] += speck
    base[:, :, 0] += speck * 0.55
    base = np.clip(base, 0, 255).astype(np.uint8)
    return Image.fromarray(base)


def make_road(asphalt_path, w=256, h=512, seed=12):
    """Asfalto tileable (PolyHaven) + marcas viales pintadas y desgaste."""
    rng = np.random.default_rng(seed)
    src = Image.open(asphalt_path).convert("L").resize((w, h), Image.LANCZOS)
    g = np.asarray(src, dtype=np.float32)
    lo, hi = np.percentile(g, 3.0), np.percentile(g, 97.0)
    g = (g - lo) / max(1e-3, hi - lo)
    g = 62.0 + g * 46.0
    uu = np.linspace(0.0, 1.0, w)[None, :]
    vv = np.linspace(0.0, 1.0, h)[:, None]
    wear = tile_noise(h, rng, [(4, 1.0)])[:, :w] * 0.5 + \
        (np.roll(tile_noise(h, rng, [(4, 1.0)]), h // 2, axis=0))[:, :w] * 0.5
    g -= np.exp(-((uu - 0.30) / 0.10) ** 2) * 7.0 * (0.6 + 0.4 * wear)
    g -= np.exp(-((uu - 0.70) / 0.10) ** 2) * 7.0 * (0.6 + 0.4 * wear)
    road = np.zeros((h, w, 3), dtype=np.float32)
    road[:, :, 0] = g
    road[:, :, 1] = g + 1.0
    road[:, :, 2] = g + 3.5
    rng2 = np.random.default_rng(seed + 100)
    dash_w = tile_noise(h, rng2, [(8, 1.0)])[:, :w]
    center = (np.abs(uu - 0.5) < 0.014) & \
             (((vv * 1.0) % 1.0) < 0.45) & (dash_w > -0.45)
    edge = ((np.abs(uu - 0.075) < 0.011) | (np.abs(uu - 0.925) < 0.011)) & \
           (rng2.random((h, w)) > 0.06)
    road[center] = (212.0, 200.0, 150.0)
    road[edge] = (204.0, 202.0, 196.0)
    for _ in range(24):
        px = int(rng2.integers(0, w))
        py = int(rng2.integers(0, h))
        pr = int(rng2.integers(2, 9))
        pv = float(rng2.uniform(-12.0, 10.0))
        ygrid, xgrid = np.ogrid[-pr:pr + 1, -pr:pr + 1]
        msk = xgrid * xgrid + ygrid * ygrid <= pr * pr
        yy = (py + np.arange(-pr, pr + 1)) % h
        xx = (px + np.arange(-pr, pr + 1)) % w
        road[np.ix_(yy, xx)][msk] += pv
    road = np.clip(road, 0, 255).astype(np.uint8)
    return Image.fromarray(road)


def make_wall(size=512, seed=13):
    """Guardarrail galvanizado tileable (backlog #4 residual, wall.png).

    Mapeo en juego: v=0 (fila superior) = base de la banda (junto al
    suelo), v=1 = borde superior; u repite cada 2 m de pista. Perfil de
    viga W con dos costillas, pernos en u=0.25/0.75, chorreado de
    laminado vertical y oxido sutil en la base.
    """
    rng = np.random.default_rng(seed)
    yy, xx = np.meshgrid(np.linspace(0.0, 1.0, size),
                         np.linspace(0.0, 1.0, size, endpoint=False),
                         indexing='ij')
    fine = tile_noise(size, rng, [(16, 1.0)])
    streak_cells = 64
    k = max(1, size // streak_cells // 3)
    ker = np.exp(-0.5 * (np.arange(-k, k + 1) / (k / 2.0)) ** 2)
    ker /= ker.sum()
    g = np.repeat(rng.random((streak_cells,)), size // streak_cells)
    streak = np.convolve(np.pad(g, k, mode='wrap'), ker, 'valid')
    streak = (streak / 255.0 - 0.5) * 2.0 * 9.0
    m = np.zeros((size, size), dtype=np.float32)
    m += 170.0
    m += streak[None, :]
    m += fine * 0.16
    for v_rib in (0.33, 0.66):
        m += 16.0 * np.exp(-((yy - v_rib) / 0.016) ** 2)
        m -= 20.0 * np.exp(-((yy - v_rib - 0.030) / 0.014) ** 2)
        m -= 20.0 * np.exp(-((yy - v_rib + 0.030) / 0.014) ** 2)
    m += 20.0 * np.exp(-((yy - 0.975) / 0.012) ** 2)
    m -= 26.0 * np.exp(-((yy - 0.028) / 0.020) ** 2)
    for bx in (0.25, 0.75):
        for by in (0.33, 0.66):
            d = np.sqrt(((xx - bx) * 2.6) ** 2 + ((yy - by) * 1.0) ** 2)
            m -= 44.0 * np.exp(-(d / 0.028) ** 2)
            m += 18.0 * np.exp(-(((d - 0.030) / 0.016) ** 2))
    rust_m = tile_noise(size, np.random.default_rng(seed + 7),
                        [(8, 1.0)])
    rust_w = np.clip((rust_m - 0.34) * 5.0, 0.0, 1.0) \
        * np.clip(1.0 - yy / 0.34, 0.0, 1.0)
    base = np.zeros((size, size, 3), dtype=np.float32)
    base[:, :, 0] = m * 0.985
    base[:, :, 1] = m * 1.0
    base[:, :, 2] = m * 1.045
    base[:, :, 0] += rust_w * 34.0
    base[:, :, 1] -= rust_w * 12.0
    base[:, :, 2] -= rust_w * 42.0
    drip = (rng.random((size, 1)) > 0.985).astype(np.float32)
    drip = np.repeat(drip, size, axis=1) * np.clip(1.0 - yy / 0.45, 0, 1)
    base[:, :, 0] -= drip * 40.0
    base[:, :, 1] -= drip * 40.0
    base[:, :, 2] -= drip * 44.0
    base = np.clip(base, 0, 255).astype(np.uint8)
    return Image.fromarray(base)


def make_tree(size=256, seed=15):
    """Billboard de sugi/matsu japonés: copa estratificada, ramas visibles,
    tronco gris-pardo, alpha suave. Estilo estilizado vivo, no foto."""
    S = 4
    W = size * S
    img = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    dr = ImageDraw.Draw(img)
    rng = np.random.default_rng(seed)
    cx = W * 0.5
    base_y = W * 0.985
    top_y = W * 0.045
    trunk_w = W * 0.030
    tx = cx
    tpts = []
    for i in range(11):
        t = i / 10.0
        y = base_y - (base_y - top_y - W * 0.16) * t
        x = cx + math.sin(t * 2.4) * W * 0.012 + (t * t) * W * 0.010
        tpts.append((x, y))
    tw = trunk_w
    for i in range(len(tpts) - 1):
        (x0, y0), (x1, y1) = tpts[i], tpts[i + 1]
        w0 = tw * (1.0 - 0.72 * (i / (len(tpts) - 1)))
        w1 = tw * (1.0 - 0.72 * ((i + 1) / (len(tpts) - 1)))
        dr.polygon([(x0 - w0, y0), (x0 + w0, y0), (x1 + w1, y1),
                    (x1 - w1, y1)], fill=(86, 70, 56, 255))
    def fol(x, y, r, light):
        dr.ellipse([x - r, y - r * 0.82, x + r, y + r * 0.82],
                   fill=(int(20 + 34 * light), int(44 + 40 * light),
                         int(22 + 22 * light), 255))
        hl = max(0.0, min(1.0, light))
        dr.ellipse([x - r * 0.55, y - r * 0.62, x + r * 0.72, y + r * 0.18],
                   fill=(int(34 + 58 * hl), int(64 + 72 * hl),
                         int(28 + 36 * hl), 255))
    n_layers = 9
    for li in range(n_layers):
        t = li / (n_layers - 1.0)
        y = base_y - (base_y - top_y) * (0.16 + 0.80 * t)
        half = W * (0.40 - 0.30 * t) * (1.0 + 0.06 * math.sin(li * 2.1))
        cnt = max(3, int(10 - 6 * t))
        clusters = []
        for c in range(cnt):
            fx = cx + (c / max(1, cnt - 1) - 0.5) * 2.0 * half * \
                (0.55 + 0.45 * rng.random())
            fx += (rng.random() - 0.5) * W * 0.03
            fy = y + (rng.random() - 0.5) * W * 0.045
            r = W * (0.045 + 0.035 * rng.random()) * (1.0 + 0.5 * (1.0 - t))
            light = 0.85 * (1.0 - t) + \
                0.38 * ((fx - cx) / (half + 1.0) + 0.5) + 0.10 * rng.random()
            clusters.append((fx, fy, r, max(0.0, min(1.0, light))))
        for fx, fy, r, light in clusters:
            dr.ellipse([fx - r, fy - r * 0.82, fx + r, fy + r * 0.82],
                       fill=(int(18 + 30 * light), int(38 + 36 * light),
                            int(20 + 20 * light), 255))
        for fx, fy, r, light in clusters:
            fol(fx, fy + r * 0.12, r * 0.78, min(1.0, light + 0.10))
        tipx = cx + (rng.random() - 0.5) * W * 0.05
        fol(tipx, y - W * 0.018, W * 0.052 * (1.0 - 0.4 * t),
            min(1.0, 0.85 + 0.3 * (1.0 - t)))
        if li in (2, 4, 6):
            side = 1.0 if li % 4 == 0 else -1.0
            bx = cx + side * half * 0.98
            dr.line([(cx, y), (bx, y + W * 0.012)],
                    fill=(66, 52, 42, 255), width=int(W * 0.009))
    img = img.resize((size, size), Image.LANCZOS)
    a = np.asarray(img, dtype=np.float32)
    alpha = a[:, :, 3]
    alpha = np.clip((alpha - 90.0) / (200.0 - 90.0), 0.0, 1.0) * 255.0
    a[:, :, 3] = alpha
    return Image.fromarray(a.astype(np.uint8))



def _veg_conifer(dr, S, rng):
    """Sugi/matsu: copa estratificada osca, tronco fino."""
    W = 256 * S
    cx = W * 0.5
    base_y, top_y = W * 0.98, W * 0.05
    for i in range(12):
        t = i / 11.0
        y = base_y - (base_y - top_y) * (0.18 + 0.80 * t)
        half = W * (0.34 - 0.26 * t) * (1.0 + 0.05 * math.sin(i * 2.3))
        cnt = max(3, int(9 - 5 * t))
        for c in range(cnt):
            fx = cx + (c / max(1, cnt - 1) - 0.5) * 2.0 * half * (0.6 + 0.4 * rng.random())
            fx += (rng.random() - 0.5) * W * 0.03
            fy = y + (rng.random() - 0.5) * W * 0.05
            r = W * (0.045 + 0.030 * (1.0 - t)) * (0.7 + 0.6 * rng.random())
            light = 0.55 + 0.45 * (1.0 - t)
            dr.ellipse([fx - r, fy - r * 0.85, fx + r, fy + r * 0.85],
                       fill=(int(18 + 30 * light), int(40 + 38 * light),
                             int(20 + 20 * light), 255))
    tw = W * 0.024
    for i in range(8):
        t0 = i / 8.0
        t1 = (i + 1) / 8.0
        y0 = base_y - (base_y - top_y - W * 0.5) * t0
        y1 = base_y - (base_y - top_y - W * 0.5) * t1
        w0 = tw * (1.0 - 0.55 * t0)
        w1 = tw * (1.0 - 0.55 * t1)
        dr.polygon([(cx - w0, y0), (cx + w0, y0), (cx + w1, y1), (cx - w1, y1)],
                   fill=(88, 72, 58, 255))


def _veg_broadleaf(dr, S, rng):
    """Frondoso (keyaki/cerco): copa redondeada ancha, verde mas calido."""
    W = 256 * S
    cx = W * 0.5
    base_y, top_y = W * 0.98, W * 0.16
    for i in range(8):
        t0 = i / 8.0
        t1 = (i + 1) / 8.0
        y0 = base_y - (base_y - top_y - W * 0.42) * t0
        y1 = base_y - (base_y - top_y - W * 0.42) * t1
        w0 = W * 0.035 * (1.0 - 0.6 * t0)
        w1 = W * 0.035 * (1.0 - 0.6 * t1)
        dr.polygon([(cx - w0, y0), (cx + w0, y0), (cx + w1, y1), (cx - w1, y1)],
                   fill=(92, 76, 60, 255))
    for i in range(26):
        ang = rng.random() * 2.0 * math.pi
        rr = rng.random() * W * 0.30
        fx = cx + math.cos(ang) * rr
        fy = W * 0.46 + math.sin(ang) * rr * 0.78
        r = W * (0.055 + 0.05 * rng.random())
        light = 0.35 + 0.65 * (1.0 - max(0.0, (fy / W - 0.18)) )
        dr.ellipse([fx - r, fy - r * 0.9, fx + r, fy + r * 0.9],
                   fill=(int(40 + 52 * light), int(72 + 66 * light),
                         int(30 + 34 * light), 255))


def _veg_bush(dr, S, rng):
    """Arbusto bajo y ancho (sasa/akebia), sin tronco."""
    W = 256 * S
    cx = W * 0.5
    base_y = W * 0.97
    for i in range(20):
        fx = cx + (rng.random() - 0.5) * W * 0.72
        fy = base_y - rng.random() * W * 0.30
        r = W * (0.06 + 0.07 * rng.random())
        light = 0.45 + 0.55 * (1.0 - fy / base_y)
        dr.ellipse([fx - r, fy - r * 0.75, fx + r, fy + r * 0.75],
                   fill=(int(46 + 50 * light), int(84 + 60 * light),
                         int(34 + 30 * light), 255))
    dr.rectangle([cx - W * 0.36, base_y - W * 0.06, cx + W * 0.36, base_y],
                 fill=(0, 0, 0, 0))


def _veg_bamboo(dr, S, rng):
    """Grove de bambu: culmos finos verticales con hojas altas."""
    W = 256 * S
    base_y = W * 0.98
    for b in range(7):
        bx = W * (0.30 + 0.40 * rng.random())
        top = W * (0.10 + 0.25 * rng.random())
        drift = (rng.random() - 0.5) * W * 0.10
        bw = W * (0.008 + 0.006 * rng.random())
        dr.polygon([(bx - bw, base_y), (bx + bw, base_y),
                    (bx + bw + drift, top), (bx - bw + drift, top)],
                   fill=(96, 128, 74, 255))
        for k in range(9):
            hy = top + (base_y - top) * (0.08 + 0.9 * rng.random())
            hx = bx + drift * ((base_y - hy) / (base_y - top))
            la = (rng.random() - 0.5) * W * 0.16
            dr.line([hx, hy, hx + la, hy - W * 0.02], fill=(70, 110, 58, 255),
                    width=max(2, int(W * 0.006)))
            dr.line([hx, hy, hx - la, hy - W * 0.01], fill=(84, 122, 62, 255),
                    width=max(2, int(W * 0.006)))


def make_veg(size=512, seed=21):
    """Atlas 2x2 de vegetacion (512): sugi | frondoso / arbusto | bambu.
    Cada cuadrante es un billboard completo (UV por cuadrante en japon.c)."""
    half = size // 2
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    rng = np.random.default_rng(seed)
    for q, fn in enumerate((_veg_conifer, _veg_broadleaf, _veg_bush,
                            _veg_bamboo)):
        qi = (q % 2) * half
        qj = (q // 2) * half
        sub = Image.new("RGBA", (half, half), (0, 0, 0, 0))
        dr = ImageDraw.Draw(sub)
        fn(dr, 1, rng)
        img.paste(sub, (qi, qj))
    a = np.asarray(img, dtype=np.float32)
    alpha = a[:, :, 3]
    alpha = np.clip((alpha - 90.0) / (200.0 - 90.0), 0.0, 1.0) * 255.0
    a[:, :, 3] = alpha
    return Image.fromarray(a.astype(np.uint8))



def write_all(out_dir=OUT_DIR_DEFAULT, asphalt_path=None):
    os.makedirs(out_dir, exist_ok=True)
    if asphalt_path is None:
        cand = os.path.join(out_dir, "..", "_incoming", "polyhaven",
                            "asphalt_02_diff_1k.jpg")
        asphalt_path = os.path.normpath(cand)
    make_ground().save(os.path.join(out_dir, "ground.png"), optimize=True)
    make_road(asphalt_path).save(os.path.join(out_dir, "road.png"),
                                 optimize=True)
    make_tree().save(os.path.join(out_dir, "tree.png"), optimize=True)
    make_veg().save(os.path.join(out_dir, "veg.png"), optimize=True)


if __name__ == "__main__":
    write_all()
    print("texturas regeneradas en", OUT_DIR_DEFAULT)
