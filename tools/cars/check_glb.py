"""Verificacion determinista de orientacion para los GLB de assets/cars/.

Ground truth:
 - SR: posiciones FR/FL/RR/RL de data/carsim/*.car (x=dcha, y=morro, z=arriba)
   y la cadena del fuente (ConvertV2to1, Axes::toOgre/qFixCar/qFixWh,
   CarModel_Create rot_fix) -> convencion juego fwd=-Z, up=+Y, right=+X.
 - VDrift: camaras hood/chase de los .car (morro=+y) y posiciones de rueda.

Chequeos por coche:
 1. Rueda FR en +X (derecha) y FL espejada.
 2. Eje delantero mas cercano a -Z que el trasero (margen > 0.4 m).
 3. Eje de giro de la rueda (bbox mas fino) en X lateral.
 4. Centros de rueda bajo el origen (y<0).
Salida: PASS/FAIL por coche.
"""
import struct, json, sys, os

def parse_glb(path):
    d = open(path, 'rb').read()
    clen, _ = struct.unpack_from('<II', d, 12)
    j = json.loads(d[20:20 + clen])
    hlen = struct.unpack_from('<I', d, 20 + clen)[0]
    return j, d[20 + clen + 8:20 + clen + 8 + hlen]

def acc(j, binc, idx):
    a = j['accessors'][idx]
    bv = j['bufferViews'][a['bufferView']]
    off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    n = a['count']
    comp = {'VEC3': 3, 'SCALAR': 1, 'VEC2': 2}[a['type']]
    vals = struct.unpack_from('<' + 'f' * n * comp, binc, off)
    return [tuple(vals[i * comp:(i + 1) * comp]) for i in range(n)]

def check(path):
    j, binc = parse_glb(path)
    wn = [(nd.get('name', ''), nd.get('translation', [0, 0, 0]))
          for nd in j['nodes'] if 'wheel' in nd.get('name', '').lower()]
    if not wn:
        return ['sin nodos de rueda'], False
    wm = dict(wn)
    fr = wm.get('wheel_FR') or wm.get('wheel_fr')
    fl = wm.get('wheel_FL') or wm.get('wheel_fl')
    rr = wm.get('wheel_RR') or wm.get('wheel_rr')
    if not (fr and fl and rr):
        return ['faltan nodos FR/FL/RR'], False
    wname, _ = wn[0]
    wnd = next(nd for nd in j['nodes'] if nd.get('name', '') == wname)
    wpos = acc(j, binc, j['meshes'][wnd['mesh']]['primitives'][0]['attributes']['POSITION'])
    ext = [max(p[i] for p in wpos) - min(p[i] for p in wpos) for i in range(3)]
    errs = []
    if fr[0] <= 0 or abs(fr[0] + fl[0]) > 0.06:
        errs.append('FR/FL lateral')
    if fr[2] >= rr[2] - 0.4:
        errs.append('eje delantero no en -Z')
    if 'XYZ'[ext.index(min(ext))] != 'X':
        errs.append('eje de rueda no lateral')
    if fr[1] >= 0:
        errs.append('ruedas no bajo el centro')
    return errs, not errs

if __name__ == '__main__':
    d = sys.argv[1] if len(sys.argv) > 1 else 'assets/cars'
    bad = []
    for fn in sorted(os.listdir(d)):
        if not fn.endswith('.glb'):
            continue
        errs, ok = check(os.path.join(d, fn))
        print(f'{fn[:-4]:10s} {"PASS" if ok else "FAIL: " + ",".join(errs)}')
        if not ok:
            bad.append(fn)
    sys.exit(1 if bad else 0)
