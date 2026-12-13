import struct
import json
import sys

DT = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}

def check(path):
    d = open(path, 'rb').read()
    ln, = struct.unpack_from('<I', d, 12)
    j = json.loads(d[20:20 + ln])
    bofs = 20 + ln
    blen, = struct.unpack_from('<I', d, bofs + 4)
    blob = blen
    errs = []
    nviews = len(j.get('bufferViews', []))
    for vi, bv in enumerate(j.get('bufferViews', [])):
        off = bv.get('byteOffset', 0)
        L = bv.get('byteLength', 0)
        if off + L > blob:
            errs.append('view%d fuera (off=%d len=%d blob=%d)' % (vi, off, L, blob))
    for ai, a in enumerate(j.get('accessors', [])):
        vi = a.get('bufferView')
        if vi is None:
            continue
        bv = j['bufferViews'][vi]
        sz = DT[a['componentType']] * NC[a['type']] * a['count']
        off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
        if off + sz > blob:
            errs.append('acc%d fuera (off=%d sz=%d blob=%d)' % (ai, off, sz, blob))
    print(('FAIL ' + path + ' :: ' + '; '.join(errs[:3])) if errs
          else 'OK   ' + path)
    return 0 if not errs else 1

bad = 0
for p in sys.argv[1:]:
    bad += check(p)
sys.exit(1 if bad else 0)
