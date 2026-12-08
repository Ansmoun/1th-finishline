#!/usr/bin/env python3
# vrm_audit - mide tris, mallas, materiales y texturas de cada .vrm
# (P1 de PLAN-PRODUCTO: "31-62k tris c/u, supermal optimizados").
import gzip, json, struct, sys, os

def read_glb(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'glTF':
        raise ValueError('no GLB')
    length = struct.unpack('<I', data[8:12])[0]
    off = 12
    js = None
    bin_chunk = b''
    while off < length:
        clen, ctype = struct.unpack('<II', data[off:off+8])
        chunk = data[off+8:off+8+clen]
        if ctype == 0x4E4F534A:
            js = json.loads(chunk.decode('utf-8'))
        elif ctype == 0x004E4942:
            bin_chunk = chunk
        off += 8 + clen
    return js, bin_chunk

def accessor_count(js, bin_chunk, idx):
    acc = js['accessors'][idx]
    return acc.get('count', 0), acc.get('componentType'), acc.get('type')

def main(d='assets/characters'):
    rows = []
    total_tris = 0
    for fn in sorted(os.listdir(d)):
        if not fn.endswith('.vrm'):
            continue
        p = os.path.join(d, fn)
        try:
            js, bin_chunk = read_glb(p)
        except Exception as e:
            rows.append((fn, -1, -1, -1, -1, -1, f'ERROR {e}'))
            continue
        tris = 0
        verts = 0
        for mesh in js.get('meshes', []):
            for prim in mesh.get('primitives', []):
                pos = prim['attributes'].get('POSITION')
                if pos is not None:
                    verts += js['accessors'][pos].get('count', 0)
                idx = prim.get('indices')
                if idx is not None:
                    tris += js['accessors'][idx].get('count', 0) // 3
        mats = len(js.get('materials', []))
        texs = []
        tex_bytes = 0
        for img in js.get('images', []):
            bv = img.get('bufferView')
            if bv is not None:
                view = js['bufferViews'][bv]
                n = view.get('byteLength', 0)
                texs.append(n)
                tex_bytes += n
        mb = os.path.getsize(p) / 1e6
        tb = tex_bytes / 1e6
        rows.append((fn, tris, verts, len(js.get('meshes', [])), mats,
                     len(texs), f'{mb:.1f}MB tex={tb:.1f}MB'))
        total_tris += tris
    print(f'{"archivo":40s} {"tris":>7s} {"verts":>7s} {"mallas":>6s} {"mats":>4s} {"texs":>4s} tam')
    for r in rows:
        print(f'{r[0]:40s} {r[1]:7d} {r[2]:7d} {r[3]:6d} {r[4]:4d} {r[5]:4d} {r[6]}')
    print(f'TOTAL tris: {total_tris}')

if __name__ == '__main__':
    main(*sys.argv[1:])
