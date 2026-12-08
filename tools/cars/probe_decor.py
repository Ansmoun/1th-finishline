import os, sys, glob
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'cars'))
import convert

OBJ = '/tmp/sr/data/objects'
MATS = {}
for matf in glob.glob('/tmp/sr/data/materials/scene/*.mat'):
    cur = None
    for line in open(matf, errors='ignore'):
        ls = line.strip()
        if ls.startswith('material '):
            cur = ls.split(None, 1)[1]
        elif ls.startswith('diffuseMap') and cur:
            MATS.setdefault(cur, ls.split(None, 1)[1])
            cur = None

for mp in sorted(glob.glob(os.path.join(OBJ, '*.mesh'))):
    base = os.path.basename(mp)[:-5]
    if base.endswith('_static') or 'anomaly' in base or 'lod' in base.lower():
        continue
    try:
        parts = convert.parse_ogre_full(mp)
    except Exception as e:
        print(base, 'FAIL', e)
        continue
    tris = sum(p['idxcount'] // 3 for p in parts)
    mats = sorted({p['name'] for p in parts})
    texs = [MATS.get(m, '?') for m in mats]
    xs = [c[0] for p in parts for c in p['pos']]
    ys = [c[1] for p in parts for c in p['pos']]
    zs = [c[2] for p in parts for c in p['pos']]
    if tris == 0:
        continue
    print(f"{base}: {tris} tris, dim=({max(xs)-min(xs):.1f},{max(ys)-min(ys):.1f},{max(zs)-min(zs):.1f}) mats={mats} tex={texs}")
