"""Empaqueta coches VDrift para el loader nativo (plan A, backlog coches).

Por coche de juego -> assets/cars/vd/<id>/ con:
- los .joe ORIGINALES byte a byte (body/glass/interior/oem_wheel),
- body.png horneado (albedo = paint*(1-a) + rgb*a, overlays brake/reverse),
- interior.png / oem_wheel.png tal cual,
- smoked.png (vidrio ahumado opaco),
- manifest.txt (texto clave=valor, lo parsea src/model_vd.c).

Sin conversion de mallas: UVs pasan intactas y el muestreo es el de VDrift
(textura wrap REPEAT). El loader C hace la transformada de coordenadas
(x, z, -y) y espeja el rin izquierdo con winding invertido, igual que el
GLB de referencia para que car.c no cambie.

Uso: python3 tools/cars/pack_vd_cars.py [srcdir=/tmp/vd-data]
"""
import os
import struct
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DEFAULT = os.path.join(HERE, "..", "..", "assets", "cars", "vd")

VD_PAINT = {
    'TL2': (205, 45, 45),
    'XS': (55, 55, 150),
    'M3': (60, 75, 140),
    'NS': (170, 170, 178),
    'M7': (40, 70, 150),
}

GAMES = [
    ('ae86', 'TL2'), ('s2000', 'XS'), ('e30m3', 'M3'),
    ('r32', 'NS'), ('rx7fd', 'M7'),
]


def bake_body_albedo(path, paint, overlays):
    im = Image.open(path).convert('RGBA')
    arr = np.asarray(im).astype(np.float32)
    a = arr[..., 3:4] / 255.0
    pr, pg, pb = paint
    out = arr[..., :3] * a + np.array([pr, pg, pb], dtype=np.float32) * (1.0 - a)
    for ov_path in overlays:
        if not os.path.exists(ov_path):
            continue
        ov = np.asarray(Image.open(ov_path).convert('RGB')).astype(np.float32)
        h = min(out.shape[0], ov.shape[0])
        w = min(out.shape[1], ov.shape[1])
        ov = ov[:h, :w]
        bright = ov.sum(axis=2, keepdims=True) > 90.0
        out[:h, :w] = np.where(bright, ov, out[:h, :w])
    return Image.fromarray(np.uint8(np.clip(out, 0, 255)))


def tiresize(cardir, code):
    ts = {}
    cur = None
    for line in open(os.path.join(cardir, code + '.car'), errors='ignore'):
        ls = line.strip()
        if ls.startswith('[') and ls.endswith(']'):
            sec = ls[1:-1]
            cur = sec.split('.')[1] if sec.startswith('wheel.') and \
                sec.endswith('.tire') else None
        elif '=' in ls and cur:
            k, v = [s.strip() for s in ls.split('=', 1)]
            if k == 'size':
                try:
                    ts[cur] = [float(t) for t in v.split(',')[:3]]
                except ValueError:
                    pass
    return ts


def wheel_scale(sz):
    """Igual que convert.py: la malla cabe en cubo unitario, eje en X."""
    if not sz or len(sz) != 3:
        return (1.0, 1.0)
    d = sz[2] * 0.0254 + 2.0 * (sz[0] * sz[1] / 100.0) / 1000.0
    w = sz[0] / 1000.0
    return (w, d)


def smoked_png():
    im = Image.new('RGBA', (4, 4), (28, 32, 40, 255))
    return im


def pack(srcdir, outdir):
    for game, code in GAMES:
        cardir = os.path.join(srcdir, 'cars', code)
        d = os.path.join(outdir, game)
        os.makedirs(d, exist_ok=True)
        ts = tiresize(cardir, code)
        sz = ts.get('fl') or ts.get('rr')
        sc_w, sc_d = wheel_scale(sz)
        bake_body_albedo(
            os.path.join(cardir, 'body00.png'), VD_PAINT[code],
            [os.path.join(cardir, 'brake.png'),
             os.path.join(cardir, 'reverse.png')]
        ).save(os.path.join(d, 'body.png'), optimize=True)
        for fn in ('interior.png', 'oem_wheel.png'):
            p = os.path.join(cardir, fn)
            if os.path.exists(p):
                Image.open(p).convert('RGB').save(os.path.join(d, fn),
                                                  optimize=True)
        smoked_png().save(os.path.join(d, 'smoked.png'))
        parts = [('body.joe', 'body.png', 'body')]
        parts.append(('glass.joe', 'smoked.png', 'glass'))
        if os.path.exists(os.path.join(cardir, 'interior.joe')):
            parts.append(('interior.joe', 'interior.png', 'interior'))
        lines = ['version=1', f'gameid={game}']
        for joe, tex, role in parts:
            with open(os.path.join(cardir, joe), 'rb') as f:
                data = f.read()
            with open(os.path.join(d, joe), 'wb') as f:
                f.write(data)
            lines.append(f'part={joe}|{tex}|role={role}')
        wheel_src = cardir if os.path.exists(
            os.path.join(cardir, 'oem_wheel.joe')) else \
            os.path.join(srcdir, 'cars', 'TL2')
        with open(os.path.join(wheel_src, 'oem_wheel.joe'), 'rb') as f:
            data = f.read()
        with open(os.path.join(d, 'oem_wheel.joe'), 'wb') as f:
            f.write(data)
        wtex = 'oem_wheel.png' if os.path.exists(
            os.path.join(wheel_src, 'oem_wheel.png')) else None
        if wtex and not os.path.exists(os.path.join(d, wtex)):
            Image.open(os.path.join(wheel_src, wtex)).convert('RGB').save(
                os.path.join(d, wtex), optimize=True)
        lines.append(f'part=oem_wheel.joe|{wtex}|role=wheel'
                     f'|wheelscale={sc_w:.6f},{sc_d:.6f}|mirror=yes')
        with open(os.path.join(d, 'manifest.txt'), 'w') as f:
            f.write('\n'.join(lines) + '\n')
        print(f'{game} <- {code}: {len(parts) + 1} partes, '
              f'rueda x({sc_w:.3f},{sc_d:.3f}) '
              f'{"propia" if wheel_src == cardir else "de TL2"}')


if __name__ == '__main__':
    src = sys.argv[1] if len(sys.argv) > 1 else '/tmp/vd-data'
    pack(src, OUT_DEFAULT)
