"""Convierte decoracion de Stunt Rally (data/objects) a GLB para assets/decor/.

usage: CARS_OUT=assets/decor python3 tools/cars/convert_decor.py [nombre ...]
sin argumentos convierte todos los objetos de SELECTED.
"""
import os, sys, io
sys.path.insert(0, os.path.dirname(__file__))
import convert

OBJ = '/tmp/sr/data/objects'

SELECTED = {
    'cone':           ('timzero4',       'CC-BY',     'https://www.blendswap.com/blends/misc-objects/road-block-set/'),
    'wood_block':     ('B65ISP',         'CC0',       'https://www.blendswap.com/blends/architecture/wood-parts/'),
    'crate':          ('mtalhalodhi',    'CC0',       'https://www.blendswap.com/blends/misc-objects/wooden-crate/'),
    'crate_1':        ('Quandtum',       'CC0',       'https://opengameart.org/content/game-crates'),
    'pallet':         ('(sin autor en _readme.txt)', 'CC0', ''),
    'concrete_bar':   ('cr0wb4r',        'CC-BY-SA',  'https://www.blendswap.com/blends/game-engine/low-poly-worn-construction-barrier/'),
    'big_tire':       ('Clint Bellanger','CC-BY 3.0', 'https://opengameart.org/content/big-tire'),
    'barrel_oil_red': ('farsmok',        'CC-BY 4.0', 'https://sketchfab.com/3d-models/oil-barrel-ec37cc2a844f4f0ca0873d85a8b3b976'),
    'tree_dead_01':   ('Jagobo',         'CC-BY 4.0', 'https://sketchfab.com/3d-models/mountain-trees-b914384f931d4b3585bd4f0bf48f0da3'),
}

MATS = {}
for matf in ['/tmp/sr/data/materials/scene/objects_static.mat',
             '/tmp/sr/data/materials/scene/objects_dynamic.mat']:
    cur = None
    for line in open(matf, errors='ignore'):
        ls = line.strip()
        if ls.startswith('material '):
            cur = ls.split(None, 1)[1]
        elif ls.startswith('diffuseMap') and cur:
            MATS.setdefault(cur, ls.split(None, 1)[1])
            cur = None

def tex_for(matname):
    tex = MATS.get(matname)
    if tex is None:
        return None
    p = os.path.join(OBJ, tex)
    return p if os.path.exists(p) else None

def convert_object(name):
    mesh = os.path.join(OBJ, name + '.mesh')
    parts = convert.parse_ogre_full(mesh)
    out = []
    for p in parts:
        texpath = tex_for(p['name'])
        verts = list(zip(p['pos'], p['uv']))
        part = {'name': p['name'], 'verts': verts, 'idx': p['idx'],
                'texpath': texpath, 'alpha': False}
        if texpath is not None:
            if convert.has_alpha(texpath):
                part['alpha'] = True
            buf, _ = convert.img_bytes(texpath, 512, part['alpha'])
            part['texbuf'] = io.BytesIO(buf)
        out.append(part)
    nodes = [{'mesh': i, 'name': p['name']} for i, p in enumerate(out)]
    path = convert.build_glb(out, nodes, name)
    xs = [c[0] for p in out for c, _ in p['verts']]
    ys = [c[1] for p in out for c, _ in p['verts']]
    zs = [c[2] for p in out for c, _ in p['verts']]
    print(f"  bbox y=[{min(ys):.2f},{max(ys):.2f}] x=[{min(xs):.2f},{max(xs):.2f}] z=[{min(zs):.2f},{max(zs):.2f}]")
    return path

if __name__ == '__main__':
    names = sys.argv[1:] or sorted(SELECTED)
    for n in names:
        if n not in SELECTED:
            print(f'{n}: no esta en SELECTED')
            continue
        convert_object(n)
