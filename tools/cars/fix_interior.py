#!/usr/bin/env python3
"""Aclara los interiores oscuros de los GLB de assets/cars.

Con el cristal translucido (tools/cars/fix_glass.py) el interior quedo
visible a traves del cristal: los interiores con albedo medio < 55/255
(ae86 37, s2000 36) se ven como un pozo negro. Objetivo: media ~95/255,
el nivel que ya traen r32 (108) y rx7fd (106). Multiplicacion RGB lineal
por ganancia (conserva matiz y detalle), techo 2.6x para no quemar.

Seguridad: la textura solo se toca si esta usada EXCLUSIVAMENTE por
materiales de interior (verificado 2026-12-05: en los 14 GLB la textura
de interior no comparte indice con body/glass/ruedas). Idempotente: si
la media ya es >= INTERIOR_TARGET o la ganancia <= 1.05, no hace nada.
El PNG nuevo se anade al final del chunk BIN y la imagen del material
apunta a el; los bytes originales quedan intactos.

Uso: python3 tools/cars/fix_interior.py [assets/cars]
"""
import io
import json
import os
import struct
import sys

import numpy as np
from PIL import Image

INTERIOR_TARGET = 95.0
MAX_GAIN = 2.6
MIN_GAIN = 1.05


def pad4(n):
    return (4 - (n % 4)) % 4


def load(path):
    d = open(path, 'rb').read()
    magic, ver, tlen = struct.unpack('<III', d[:12])
    assert magic == 0x46546C67
    jlen, jtype = struct.unpack('<I4s', d[12:20])
    j = json.loads(d[20:20 + jlen])
    bin_off = 20 + jlen + pad4(jlen) + 8
    bin_len, = struct.unpack('<I', d[bin_off - 8:bin_off - 4])
    assert bin_off + bin_len == len(d), f'BIN inconsistente en {path}'
    return j, d, bin_off, bin_len


def save(path, j, d, bin_off, bin_len):
    jtxt = json.dumps(j, separators=(',', ':')).encode()
    jtxt += b' ' * pad4(len(jtxt))
    total = 12 + 8 + len(jtxt) + 8 + bin_len
    out = struct.pack('<III', 0x46546C67, 2, total)
    out += struct.pack('<I4s', len(jtxt), b'JSON') + jtxt
    out += struct.pack('<I4s', bin_len, b'BIN\0') + d[bin_off:bin_off + bin_len]
    assert len(out) == total
    open(path, 'wb').write(out)


def png_append(j, d, bin_off, bin_len, png_bytes):
    data = png_bytes + b'\0' * pad4(len(png_bytes))
    view_off = bin_len + pad4(bin_len)
    j['bufferViews'].append({'buffer': 0, 'byteOffset': view_off,
                             'byteLength': len(png_bytes)})
    j['images'].append({'bufferView': len(j['bufferViews']) - 1,
                        'mimeType': 'image/png'})
    gap = d[bin_off + bin_len:bin_off + view_off]
    newbin = d[bin_off:bin_off + bin_len] + gap + data
    j['buffers'][0]['byteLength'] = view_off + len(data)
    return len(j['images']) - 1, newbin


def tex_usage(j):
    """indice de textura -> lista de materiales que la usan."""
    use = {}
    for m in j.get('materials', []):
        ti = m.get('pbrMetallicRoughness', {}).get('baseColorTexture', {}) \
              .get('index')
        if ti is not None:
            use.setdefault(ti, []).append(m.get('name', '?'))
    return use


def fix(path):
    j, d, bin_off, bin_len = load(path)
    mats = j.get('materials', [])
    use = tex_usage(j)
    changed = 0
    seen_tex = set()
    for n in j.get('nodes', []):
        nm = (n.get('name') or '').lower()
        if 'inter' not in nm:
            continue
        mesh = n.get('mesh')
        if mesh is None:
            continue
        for prim in j['meshes'][mesh].get('primitives', []):
            mi = prim.get('material')
            if mi is None:
                continue
            pbr = mats[mi].setdefault('pbrMetallicRoughness', {})
            ti = pbr.get('baseColorTexture', {}).get('index')
            if ti is None or ti in seen_tex:
                continue
            seen_tex.add(ti)
            users = use.get(ti, [])
            if any('inter' not in (u or '').lower() for u in users):
                continue
            src = j['textures'][ti].get('source')
            im = j['images'][src]
            bv = j['bufferViews'][im['bufferView']]
            raw = d[bin_off + bv.get('byteOffset', 0):
                    bin_off + bv.get('byteOffset', 0) + bv['byteLength']]
            t = Image.open(io.BytesIO(raw)).convert('RGB')
            a = np.asarray(t, dtype=np.float32)
            mean = float(a.mean())
            if mean >= INTERIOR_TARGET:
                continue
            gain = min(INTERIOR_TARGET / max(mean, 1.0), MAX_GAIN)
            if gain <= MIN_GAIN:
                continue
            out = np.clip(a * gain, 0.0, 255.0).astype(np.uint8)
            pio = io.BytesIO()
            Image.fromarray(out, 'RGB').save(pio, 'PNG')
            new_img, nb = png_append(j, d, bin_off, bin_len, pio.getvalue())
            d = d[:bin_off] + nb
            bin_len = len(nb)
            j['textures'][ti]['source'] = new_img
            changed += 1
            print('  %s: mean %.0f -> %.0f (ganancia %.2fx, %dx%d)'
                  % (n.get('name'), mean,
                     float(np.asarray(Image.open(io.BytesIO(pio.getvalue()))
                                      .convert('RGB'), dtype=np.float32).mean()),
                     gain, t.size[0], t.size[1]))
    if changed:
        save(path, j, d, bin_off, bin_len)
    return '%d textura(s) aclarada(s)' % changed


def main():
    base = sys.argv[1] if len(sys.argv) > 1 else 'assets/cars'
    for f in sorted(os.listdir(base)):
        if not f.endswith('.glb'):
            continue
        p = os.path.join(base, f)
        try:
            print(f'{f}: {fix(p)}')
        except Exception as e:
            print(f'{f}: ERROR {e}')


if __name__ == '__main__':
    main()
