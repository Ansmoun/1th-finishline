#!/usr/bin/env python3
"""Reescala las texturas embebidas de los GLB a max 512x512 y re-encodea
a 512x512 en PNG (sin tocar geometria).
Uso: python3 tools/cars/reescala_texturas.py [directorio]"""
import json, struct, sys, os, io, glob
from PIL import Image

MAX_DIM = 512

def process_glb(path):
    data = open(path, 'rb').read()
    magic, ver, length = struct.unpack('<III', data[:12])
    assert magic == 0x46546C67
    jlen, jtype = struct.unpack('<II', data[12:20])
    j = json.loads(data[20:20+jlen])
    off = 20 + jlen
    clen, ctype = struct.unpack('<II', data[off:off+8])
    bin_data = data[off+8:off+8+clen]

    views = j.get('bufferViews', [])
    imgs = j.get('images', [])
    if not imgs or not views:
        return 0, 0

    new_blob = {}
    changed = 0
    for im in imgs:
        bvi = im.get('bufferView')
        if bvi is None or bvi in new_blob:
            continue
        v = views[bvi]
        raw = bin_data[v.get('byteOffset', 0):v.get('byteOffset', 0)+v['byteLength']]
        mime = im.get('mimeType', 'image/png')
        try:
            img = Image.open(io.BytesIO(raw))
            img.load()
        except Exception:
            continue
        w, h = img.size
        if max(w, h) > MAX_DIM:
            img = img.convert('RGBA') if img.mode not in ('RGB', 'RGBA') else img
            img.thumbnail((MAX_DIM, MAX_DIM), Image.LANCZOS)
        out = io.BytesIO()
        # PNG siempre: el raylib de referencia (fork RLSW) compila stb_image
        # con STBI_NO_JPEG y SUPPORT_FILEFORMAT_JPG=0; una textura image/jpeg
        # dentro de un GLB no carga (ver tools/chars/jpeg2png_glb.py).
        img.save(out, 'PNG', optimize=True)
        new_mime = 'image/png'
        if len(out.getvalue()) < v['byteLength']:
            new_blob[bvi] = (out.getvalue(), new_mime)
            im['mimeType'] = new_mime
            changed += 1

    if not changed:
        return 0, 0

    new_bin = bytearray()
    new_views = []
    for idx, v in enumerate(views):
        voff = v.get('byteOffset', 0)
        vlen = v['byteLength']
        if idx in new_blob:
            blob = new_blob[idx][0]
        else:
            blob = bin_data[voff:voff+vlen]
        new_off = len(new_bin)
        new_bin += blob
        pad = (-len(new_bin)) % 4
        new_bin += b'\x00' * pad
        nv = dict(v)
        nv['byteOffset'] = new_off
        nv['byteLength'] = len(blob)
        new_views.append(nv)

    j['bufferViews'] = new_views
    j['buffers'][0]['byteLength'] = len(new_bin)
    jbin = json.dumps(j, separators=(',', ':')).encode()
    jpad = (-len(jbin)) % 4
    jbin += b' ' * jpad
    bpad = (-len(new_bin)) % 4
    out_data = struct.pack('<III', 0x46546C67, 2,
                           12 + 8 + len(jbin) + 8 + len(new_bin))
    out_data += struct.pack('<II', len(jbin), 0x4E4F534A) + jbin
    out_data += struct.pack('<II', len(new_bin), 0x004E4942) + new_bin
    if len(out_data) < len(data):
        open(path, 'wb').write(out_data)
    return changed, len(data) - len(out_data)

def main():
    root = sys.argv[1] if len(sys.argv) > 1 else 'assets/decor'
    total_c = total_s = 0
    for p in sorted(glob.glob(root + '/**/*.glb', recursive=True)):
        before = os.path.getsize(p)
        c, s = process_glb(p)
        after = os.path.getsize(p)
        if c:
            total_c += c
            total_s += before - after
            print('%-55s %d texturas, %6.1f MB -> %6.1f MB'
                  % (p, c, before / 1048576, after / 1048576))
    print('TOTAL: %d texturas reescaladas, %.1f MB ahorrados'
          % (total_c, total_s / 1048576))

if __name__ == '__main__':
    main()
