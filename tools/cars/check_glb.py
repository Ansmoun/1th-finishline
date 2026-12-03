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
 5. Ruedas/frenos del lado izquierdo espejados respecto a los derechos
    (malla propia, bbox.x = -bbox.x del lado derecho).
 6. Cristales opacos (alphaMode != BLEND; el vidrio de SR/VDrift es
    transparente al 100% y se ve la carretera a traves del coche).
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

def mesh_bbox_x(j, binc, mi):
    pos = acc(j, binc, j['meshes'][mi]['primitives'][0]['attributes']['POSITION'])
    xs = [p[0] for p in pos]
    return min(xs), max(xs)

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
    nodes = {nd.get('name', ''): nd for nd in j['nodes']}
    for base in ('wheel', 'brake'):
        for ls, rs in (('fl', 'fr'), ('rl', 'rr')):
            l = next((nodes[k] for k in nodes if k.lower() == f'{base}_{ls}'), None)
            r = next((nodes[k] for k in nodes if k.lower() == f'{base}_{rs}'), None)
            if not (l and r):
                continue
            if l['mesh'] == r['mesh']:
                errs.append(f'{base}_{ls} sin espejar (misma malla que {rs.upper()})')
                continue
            xr = mesh_bbox_x(j, binc, r['mesh'])
            xl = mesh_bbox_x(j, binc, l['mesh'])
            if abs(xl[0] + xr[1]) > 1e-3 or abs(xl[1] + xr[0]) > 1e-3:
                errs.append(f'{base}_{ls} bbox no espejada')
    for mat in j['materials']:
        if 'glass' in mat.get('name', '').lower() and mat.get('alphaMode') == 'BLEND':
            errs.append(f'cristal transparente ({mat["name"]})')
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
