#!/usr/bin/env python3
"""vrm_shrink2: reescala las texturas embebidas de los .vrm a max 512 px y
re-encodea en PNG (el raylib de referencia no decodifica JPEG). Las texturas de datos
(normal, metallicRoughness, occlusion) se mantienen PNG para no introducir
artefactos de shading. La geometria no se toca. El envoltorio gzip del .vrm
se conserva (vrm_loader.h lo exige para detectar el formato).

Politica de escritura: solo se sobreescribe si el .vrm resultante es menor
que el original (como reescala_texturas.py).
Uso: python3 tools/chars/vrm_shrink2.py [directorio]"""
import json, struct, sys, os, io, glob, gzip
from PIL import Image

MAX_DIM = 512
JPG_Q = 85


def process_glb(data):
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

    tex_roles = {}
    for m in j.get('materials', []):
        pbr = m.get('pbrMetallicRoughness', {})
        for key in ('baseColorTexture', 'metallicRoughnessTexture'):
            t = pbr.get(key)
            if t is not None:
                src = j['textures'][t['index']].get('source')
                if src is not None:
                    tex_roles.setdefault(src, set()).add(key)
        for key in ('normalTexture', 'occlusionTexture', 'emissiveTexture'):
            t = m.get(key)
            if t is not None:
                src = j['textures'][t['index']].get('source')
                if src is not None:
                    tex_roles.setdefault(src, set()).add(key)

    new_blob = {}
    changed = 0
    for i, im in enumerate(imgs):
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
        w, h = img.size
        roles = tex_roles.get(i, set())
        data_tex = bool(roles & {'normalTexture', 'metallicRoughnessTexture',
                                 'occlusionTexture'})
        if max(w, h) > MAX_DIM:
            if img.mode not in ('RGB', 'RGBA'):
                img = img.convert('RGBA' if data_tex else 'RGB')
            img.thumbnail((MAX_DIM, MAX_DIM), Image.LANCZOS)
        has_alpha = img.mode in ('RGBA', 'LA', 'PA') and (
            img.getchannel('A').getextrema()[0] < 255)
        out = io.BytesIO()
        # JPEG para opacas (orden admin 2026-12-13): build.sh habilita
        # SUPPORT_FILEFORMAT_JPG=1 en rtextures.o (ver PATCH-raylib-jpeg.md,
        # seccion 'fix definitivo'). Datos y alpha quedan en PNG sin perdida.
        if data_tex or (img.mode in ('RGBA', 'LA', 'PA')):
            if img.mode not in ('RGBA', 'RGB'):
                img = img.convert('RGBA' if data_tex else 'RGB')
            img.save(out, 'PNG', optimize=True)
            new_mime = 'image/png'
        else:
            img.convert('RGB').save(out, 'JPEG', quality=85, optimize=True)
            new_mime = 'image/jpeg'
        if len(out.getvalue()) < v['byteLength']:
            new_blob[bvi] = (out.getvalue(), new_mime)
            im['mimeType'] = new_mime
            changed += 1

    if not changed:
        return None, 0

    new_bin = bytearray()
    new_views = []
    for idx, v in enumerate(views):
        voff = v.get('byteOffset', 0)
        vlen = v['byteLength']
        blob = new_blob[idx][0] if idx in new_blob else bin_data[voff:voff + vlen]
        new_off = len(new_bin)
        new_bin += blob
        new_bin += b'\x00' * ((-len(new_bin)) % 4)
        nv = dict(v)
        nv['byteOffset'] = new_off
        nv['byteLength'] = len(blob)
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


def process_vrm(path):
    orig = open(path, 'rb').read()
    raw = gzip.decompress(orig) if orig[:2] == b'\x1f\x8b' else orig
    out_data, changed = process_glb(raw)
    if out_data is None:
        return 0, 0
    new_file = gzip.compress(out_data, 9) if orig[:2] == b'\x1f\x8b' else out_data
    if len(new_file) >= len(orig):
        return changed, 0
    open(path, 'wb').write(new_file)
    return changed, len(orig) - len(new_file)


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else 'assets/characters_opt'
    total_c = total_s = 0
    for p in sorted(glob.glob(root + '/**/*.vrm', recursive=True)):
        before = os.path.getsize(p)
        c, s = process_vrm(p)
        after = os.path.getsize(p)
        if s:
            total_c += c
            total_s += s
            print('%-52s %d texturas  %6.1fK -> %6.1fK'
                  % (os.path.basename(p), c, before / 1024, after / 1024))
        else:
            print('%-52s sin cambio (ya optimizado o mayor)' % os.path.basename(p))
    print('TOTAL: %d texturas, %.1f MB ahorrados' % (total_c, total_s / 1048576))


if __name__ == '__main__':
    main()
