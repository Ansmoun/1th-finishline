import struct
import json
import glob
import os
import numpy as np

def acc(j, binc, a):
    bv = j['bufferViews'][a['bufferView']]
    o = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    n = a['count']
    return np.frombuffer(binc, dtype='f4', count=n * 3, offset=o).reshape(n, 3)

print('coche;lightfront_z;lighttail_z;veredicto')
for p in sorted(glob.glob('assets/cars/*.glb')):
    b = open(p, 'rb').read()
    ln, = struct.unpack_from('<I', b, 12)
    j = json.loads(b[20:20 + ln])
    bofs = 20 + ln
    blen, = struct.unpack_from('<I', b, bofs + 4)
    binc = b[bofs + 8:bofs + 8 + blen]
    mats = [(m.get('name') or '').lower() for m in j.get('materials', [])]
    zf, zt = [], []
    par = {}
    for i, n in enumerate(j['nodes']):
        for c in n.get('children', []):
            par[c] = i

    def wmat(i):
        n = j['nodes'][i]
        if 'matrix' in n:
            return np.array(n['matrix'], dtype=np.float64).reshape(4, 4).T
        m = np.eye(4)
        if 'rotation' in n:
            x, y, z, w = n['rotation']
            m[:3, :3] = np.array([
                [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
        if 'scale' in n:
            m[:3, :3] = np.diag(n['scale']) @ m[:3, :3]
        if 'translation' in n:
            m[:3, 3] = n['translation']
        return m if i not in par else wmat(par[i]) @ m

    for i, n in enumerate(j['nodes']):
        if 'mesh' not in n:
            continue
        M = j['meshes'][n['mesh']]
        for pr in M['primitives']:
            mi = pr.get('material', 0)
            if mi >= len(mats):
                continue
            nm = mats[mi]
            if 'light_front' in nm:
                zt_target = zf
            elif 'light_tail' in nm or 'brakelight' in nm or 'taillight' in nm:
                zt_target = zt
            else:
                continue
            v = acc(j, binc, j['accessors'][pr['attributes']['POSITION']])
            w = (wmat(i) @ np.hstack([v, np.ones((len(v), 1))]).T).T[:, :3]
            zt_target.append(0.5 * (w[:, 2].min() + w[:, 2].max()))
    fz = float(np.mean(zf)) if zf else float('nan')
    tz = float(np.mean(zt)) if zt else float('nan')
    if zf and zt:
        v = 'OK' if fz < tz else 'INVERTIDO'
    else:
        v = 'SIN-DATOS(f=%d,t=%d)' % (len(zf), len(zt))
    print('%s;%.2f;%.2f;%s' % (os.path.basename(p)[:-4], fz, tz, v))
