#!/usr/bin/env python3
"""jpeg2png_glb: re-encodea a PNG las texturas JPEG embebidas en .glb y .vrm.

Necesario porque el raylib de referencia (fork RLSW) compila stb_image con
STBI_NO_JPEG y SUPPORT_FILEFORMAT_JPG=0: cualquier textura image/jpeg dentro
de un GLB no carga (LoadImageFromMemory -> "Data format not supported") y el
modelo se renderiza sin texturas. Ver ia-read/PATCH-raylib-jpeg.md para la
alternativa (habilitar JPEG en raylib) y la bitacora del diagnostico.

Los .vrm se procesan con su envoltorio gzip intacto.
Uso: python3 tools/chars/jpeg2png_glb.py [directorio...]"""
import json, struct, sys, os, io, glob, gzip
from PIL import Image

import os
FORCE = bool(os.environ.get("JPEG2PNG_FORCE"))


def convert_jpegs(data):
    magic, ver, length = struct.unpack('<III', data[:12])
    if magic != 0x46546C67:
        raise ValueError('no GLB')
    jlen, _ = struct.unpack('<II', data[12:20])
    j = json.loads(data[20:20 + jlen])
    off = 20 + jlen
    clen, _ = struct.unpack('<II', data[off:off + 8])
    bin_data = data[off + 8:off + 8 + clen]

    views = j.get('bufferViews', [])
    imgs = j.get('images', [])
    if not imgs or not views:
        return None, 0

    new_blob = {}
    changed = 0
    for im in imgs:
        if im.get('mimeType') != 'image/jpeg':
            continue
        bvi = im.get('bufferView')
        if bvi is None or bvi in new_blob:
            continue
        v = views[bvi]
        raw = bin_data[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']]
        try:
            img = Image.open(io.BytesIO(raw))
            img.load()
        except Exception:
            continue
        out = io.BytesIO()
        img.save(out, 'PNG', optimize=True)
        if len(out.getvalue()) >= v['byteLength'] and not FORCE:
            continue
        new_blob[bvi] = out.getvalue()
        im['mimeType'] = 'image/png'
        changed += 1

    if not changed:
        return None, 0

    new_bin = bytearray()
    new_views = []
    for idx, v in enumerate(views):
        voff = v.get('byteOffset', 0)
        vlen = v['byteLength']
        blob = new_blob[idx] if idx in new_blob else bin_data[voff:voff + vlen]
        nv = dict(v)
        nv['byteOffset'] = len(new_bin)
        nv['byteLength'] = len(blob)
        new_bin += blob
        new_bin += b'\x00' * ((-len(new_bin)) % 4)
        new_views.append(nv)

    j['bufferViews'] = new_views
    j['buffers'][0]['byteLength'] = len(new_bin)
    jbin = json.dumps(j, separators=(',', ':')).encode()
    jbin += b' ' * ((-len(jbin)) % 4)
    new_bin += b'\x00' * ((-len(new_bin)) % 4)
    out_data = struct.pack('<III', 0x46546C67, 2,
                           12 + 8 + len(jbin) + 8 + len(new_bin))
    out_data += struct.pack('<II', len(jbin), 0x4E4F534A) + jbin
    out_data += struct.pack('<II', len(new_bin), 0x004E4942) + new_bin
    return out_data, changed


def process(path):
    orig = open(path, 'rb').read()
    gz = orig[:2] == b'\x1f\x8b'
    raw = gzip.decompress(orig) if gz else orig
    out_data, changed = convert_jpegs(raw)
    if out_data is None:
        return 0, 0
    new_file = gzip.compress(out_data, 9) if gz else out_data
    if len(new_file) >= len(orig) and not FORCE:
        return changed, 0
    open(path, 'wb').write(new_file)
    return changed, len(orig) - len(new_file)


def main():
    roots = sys.argv[1:] or ['assets']
    total_c = total_s = 0
    for root in roots:
        for p in sorted(glob.glob(root + '/**/*.glb', recursive=True)) + \
                 sorted(glob.glob(root + '/**/*.vrm', recursive=True)):
            before = os.path.getsize(p)
            c, s = process(p)
            after = os.path.getsize(p)
            if c:
                total_c += c
                total_s += s
                print('%-60s %d JPEG->PNG  %6.1fK -> %6.1fK'
                      % (p, c, before / 1024, after / 1024))
    print('TOTAL: %d texturas convertidas, %.1f MB' % (total_c, total_s / 1048576))


if __name__ == '__main__':
    main()
