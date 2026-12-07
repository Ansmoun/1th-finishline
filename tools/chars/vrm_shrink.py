#!/usr/bin/env python3
# vrm_shrink - aligera los .vrm de assets/characters/ en sitio.
#
# Solo toca TEXTURAS: las imagenes >= --max (default 2048) se reescalan a
# --max px (LANCZOS) y se re-codifican PNG con paleta si el cuantizado no
# degrada (distancia media < umbral); las totalmente opacas pasan de RGBA a
# RGB. Mallas, esqueleto, skinning, materiales y jerarquia quedan bit a bit
# identicos (solo cambian los bufferViews de imagenes por el re-layout).
# El GLB se re-empaqueta y re-comprime gzip -9 (el loader ya lo acepta).
#
# Uso: python3 tools/chars/vrm_shrink.py [--max 1024] [--in DIR] [--dry]
import argparse, gzip, io, json, os, struct, sys

import numpy as np
from PIL import Image

GLB_MAGIC = 0x46546C67
CHUNK_JSON = 0x4E4F534A
CHUNK_BIN = 0x004E4942


def read_glb(data):
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'glTF':
        raise ValueError('no GLB')
    total = struct.unpack('<I', data[8:12])[0]
    off, js, binc = 12, None, b''
    while off < total:
        clen, ctype = struct.unpack_from('<II', data, off)
        ch = data[off + 8:off + 8 + clen]
        if ctype == CHUNK_JSON:
            js = json.loads(ch.decode('utf-8'))
        elif ctype == CHUNK_BIN:
            binc = ch
        off += 8 + clen
    return js, binc


def shrink_image(raw, maxpx, pal_dmax=2.0):
    im = Image.open(io.BytesIO(raw))
    fmt = im.format or 'PNG'
    if fmt not in ('PNG',):
        return raw, 'no-png'
    w, h = im.size
    if im.mode == 'RGBA':
        a = np.asarray(im)[:, :, 3]
        if a.min() == 255:
            im = im.convert('RGB')
    if max(w, h) > maxpx:
        s = maxpx / max(w, h)
        im = im.resize((max(1, int(w * s)), max(1, int(h * s))), Image.LANCZOS)
    out = io.BytesIO()
    im.save(out, 'PNG', optimize=True)
    if im.mode in ('RGB', 'RGBA') and max(im.size) <= 1024:
        q = im.quantize(colors=256, method=Image.FASTOCTREE, dither=Image.FLOYDSTEINBERG)
        arr0 = np.asarray(im.convert('RGB')).astype(np.int16)
        arrq = np.asarray(q.convert('RGB')).astype(np.int16)
        dmax = np.abs(arr0 - arrq).mean()
        if dmax < pal_dmax:
            buf2 = io.BytesIO()
            q.save(buf2, 'PNG', optimize=True)
            if len(buf2.getvalue()) < len(out.getvalue()):
                out = buf2
    new = out.getvalue()
    if len(new) >= len(raw):
        return raw, 'sin-ganancia'
    return new, f'{im.size[0]}x{im.size[1]} {"pal" if im.mode not in ("RGB","RGBA") else im.mode}'


def rebuild(js, binc, new_images):
    """Re-layout del buffer: las vistas de imagen cambian de tamano/offset."""
    views = js['bufferViews']
    # separar: vistas de imagen (reemplazadas) y el resto (datos intactos)
    img_view_idx = {im['bufferView'] for im in js.get('images', [])}
    blobs = []
    for i, v in enumerate(views):
        if i in img_view_idx:
            blobs.append(new_images[i])
        else:
            off = v['byteOffset']
            blobs.append(binc[off:off + v['byteLength']])
    # re-empaquetar con alineacion 4
    buf = bytearray()
    new_views = []
    for i, (v, b) in enumerate(zip(views, blobs)):
        pad = (-len(buf)) % 4
        buf += b'\x00' * pad
        new_views.append({'buffer': 0, 'byteOffset': len(buf), 'byteLength': len(b)})
        buf += b
    if len(buf) % 4:
        buf += b'\x00' * (4 - len(buf) % 4)
    for i, v in enumerate(new_views):
        keep = {k: val for k, val in views[i].items() if k not in ('byteOffset', 'byteLength')}
        new_views[i] = {**v, **keep}
        # accessors exigen alineacion del offset segun componente
    js['bufferViews'] = new_views
    js['buffers'] = [{'byteLength': len(buf)}]
    jtxt = json.dumps(js, separators=(',', ':')).encode('utf-8')
    padj = (-len(jtxt)) % 4
    jtxt += b' ' * padj
    out = b'glTF' + struct.pack('<II', 2, 12 + 8 + len(jtxt) + 8 + len(buf))
    out += struct.pack('<II', len(jtxt), CHUNK_JSON) + jtxt
    out += struct.pack('<II', len(buf), CHUNK_BIN) + buf
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--max', type=int, default=1024)
    ap.add_argument('--in', dest='src', default='assets/characters')
    ap.add_argument('--dry', action='store_true')
    args = ap.parse_args()

    total_old = total_new = 0
    for fn in sorted(os.listdir(args.src)):
        if not fn.endswith('.vrm'):
            continue
        p = os.path.join(args.src, fn)
        old = open(p, 'rb').read()
        js, binc = read_glb(old)
        new_images = {}
        notes = []
        n_changed = 0
        for im in js.get('images', []):
            vi = im['bufferView']
            v = js['bufferViews'][vi]
            raw = binc[v['byteOffset']:v['byteOffset'] + v['byteLength']]
            new, note = shrink_image(raw, args.max)
            new_images[vi] = new
            if new is not raw:
                n_changed += 1
                notes.append(note)
        out = rebuild(js, binc, new_images)
        gz = gzip.compress(out, 9)
        total_old += len(old)
        total_new += len(gz)
        print(f"{fn}: {len(old)//1048576}MB -> {len(gz)//1048576}MB  ({n_changed}/{len(js.get('images', []))} texturas: {', '.join(notes[:4])}{'...' if len(notes) > 4 else ''})")
        if not args.dry:
            with open(p, 'wb') as f:
                f.write(gz)
    print(f'TOTAL: {total_old//1048576} MB -> {total_new//1048576} MB '
          f'({100 - total_new * 100 // max(total_old, 1)}% menos)')


if __name__ == '__main__':
    main()
