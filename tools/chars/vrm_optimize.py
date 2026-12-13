#!/usr/bin/env python3
# vrm_optimize - P1 de PLAN-PRODUCTO: decimate a presupuesto de tris + reduccion
# de texturas (dedupe + resize), genera variantes LOD en assets/characters_opt/.
#
# Los .vrm de main NO se tocan (invariantes): este tool lee assets/characters/
# y escribe assets/characters_opt/<nombre>__lo<LOD>.vrm (gzip GLB, que
# vrm_loader.h ya sabe descomprimir y verificar por CRC32).
#
# Metodo de decimate: clustering de vertices por rejilla con clave
# ATRIBUTO-CONSCIENTE: solo se fusionan vertices de la misma celda espacial
# QUE ADEMAS compartan celda UV (rejilla absoluta fina) y celda de normal
# (gruesa). Asi NUNCA se cruza una costura UV (cara/pelo/ojos) ni un borde
# duro de normales: el melt de la version anterior venia de agrupar solo por
# posicion y quedarse con un UV/normal arbitrario del cluster (ojos a ~20
# tris, cara fundida). Los materiales de cara (VRoid: Face/Eye/Mayu/Mouth/
# Hoho/Tang...) van PROTEGIDOS: rejilla UV x2 mas fina y la busqueda nunca
# baja de rejillas gruesas, para que los rasgos pequenos sobrevivan aunque
# el budget apriete. Si un prim no alcanza el budget sin cruzar costuras se
# deja SIN decimar (mejor pesado que derretido).
#
# Preserva esqueleto/skinning (JOINTS_0/WEIGHTS_0), materiales y jerarquia de
# nodos; los morph targets (expresiones, sin uso en el juego) se eliminan para
# que las arrays queden coherentes con los vertices nuevos. El skinning se
# toma del vertice mas cercano al centroide del cluster (evita mezclar joints
# de regiones distintas).
#
# Uso: python3 tools/chars/vrm_optimize.py [--in DIR] [--out DIR]
#      [--lod tris:maxtex ...]   (default "--lod 16000:1024 --lod 6000:512")
import argparse, gzip, hashlib, io, json, os, struct, sys

import numpy as np
from PIL import Image

GLB_MAGIC = 0x46546C67
CHUNK_JSON = 0x4E4F534A
CHUNK_BIN = 0x004E4942

COMP_FLOAT = 5126
COMP_UBYTE = 5121
COMP_USHORT = 5123

VTYPES = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
NDTYPE = {COMP_FLOAT: np.float32, COMP_UBYTE: np.uint8, COMP_USHORT: np.uint16,
          5125: np.uint32}


def read_glb(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'glTF':
        raise ValueError('no GLB: ' + path)
    total = struct.unpack('<I', data[8:12])[0]
    off, js, binc = 12, None, b''
    while off < total:
        clen, ctype = struct.unpack('<II', data[off:off + 8])
        ch = data[off + 8:off + 8 + clen]
        if ctype == CHUNK_JSON:
            js = json.loads(ch.decode('utf-8'))
        elif ctype == CHUNK_BIN:
            binc = ch
        off += 8 + clen
    return js, binc


def read_accessor(js, binc, idx):
    return read_accessor_ex(js['accessors'], js['bufferViews'], binc, idx)


def read_accessor_ex(accs, views, binc, idx):
    # NOTA 2026-12-10 (fix "texturas rotas"): el array se devuelve con su dtype
    # ORIGINAL (u16/u32/u8/f32). Antes se convertia todo a float32 salvo u16:
    # los INDICES u32 salian como float32 y write_accessor los reescribia con
    # componentType FLOAT (5126), prohibido por glTF para indices -> raylib
    # los rechazaba ("Indices data format not supported"), quedaba
    # mesh.indices=NULL y dibujaba la malla como NO indexada (triangleCount*3
    # vertices de un buffer menor) = trianguillos basura = "plastico
    # derretido". Tampoco se toca 'normalized' aqui: newbyteorder() era un bug
    # (intercambiaria endianness); los valores crudos se reescriben tal cual y
    # el flag normalized se propaga en write_accessor.
    acc = accs[idx]
    ncomp = VTYPES[acc['type']]
    dt = NDTYPE[acc['componentType']]
    bv = views[acc['bufferView']]
    base = bv.get('byteOffset', 0) + acc.get('byteOffset', 0)
    count = acc['count']
    arr = np.frombuffer(binc, dtype=dt, count=count * ncomp, offset=base)
    return arr.reshape(count, ncomp)


def write_accessor(js, bins, arr, target, normalized=False):
    arr = np.ascontiguousarray(arr)
    if arr.dtype == np.int64:
        arr = arr.astype(np.uint32 if arr.min() >= 0 else np.int32)
    elif arr.dtype == np.int32:
        arr = arr.astype(np.uint32)
    dt = arr.dtype
    comp = {np.float32: COMP_FLOAT, np.uint8: COMP_UBYTE, np.uint16: COMP_USHORT,
            np.uint32: 5125}[dt.type]
    itype = {1: 'SCALAR', 2: 'VEC2', 3: 'VEC3', 4: 'VEC4',
             16: 'MAT4'}[arr.shape[1] if arr.ndim > 1 else 1]
    itype = itype
    off = 0 if not bins else bins[-1][1]
    pad = (-off) % 4
    if pad:
        bins.append((b'\x00' * pad, off + pad))
        off += pad
    raw = arr.tobytes()
    bins.append((raw, off + len(raw)))
    bv = {'buffer': 0, 'byteOffset': off, 'byteLength': len(raw)}
    if target:
        bv['target'] = target
    js['bufferViews'].append(bv)
    acc = {'bufferView': len(js['bufferViews']) - 1,
           'componentType': comp, 'count': len(arr), 'type': itype}
    if normalized:
        acc['normalized'] = True
    if arr.ndim > 1 and arr.shape[1] == 3:
        acc['min'] = [float(v) for v in arr.min(axis=0)]
        acc['max'] = [float(v) for v in arr.max(axis=0)]
    js['accessors'].append(acc)
    return len(js['accessors']) - 1


# materiales de rasgos faciales y pelo (convencion VRoid y similares): se
# protegen con rejilla fina para que ojos/boca/cejas/melena no colapsen.
# NOTA 2026-12-10: 'hair' se agrega porque el pelo es lo mas visible en el
# plano busto de la novela visual y con decimacion agresiva se ve derretido
# (megumi: Hair_01 17601 -> 2300 tris). El torso (Body) no se puede proteger
# por nombre sin proteger toda la piel, asi que se mantiene por budget alto.
FACE_HINTS = ('face', 'eye', 'iris', 'mayu', 'mouth', 'tang', 'hoho',
              'lash', 'brow', 'lip', 'hair')


def decimate_primitive(js, binc, prim, budget, grid, protect=False):
    """Grid clustering con clave atributo-consciente (posicion + UV + normal).
    grid = (mn, ext, axis) GLOBALES del modelo. Devuelve (attrs, indices) o
    None si no se alcanza el budget sin cruzar costuras (prim queda intacto)."""
    at = prim['attributes']
    pos = read_accessor(js, binc, at['POSITION']).astype(np.float32)
    idx = read_accessor(js, binc, prim['indices']).astype(np.int64).reshape(-1, 3)
    if len(idx) <= budget:
        return None

    mn, ext, axis = grid
    uv = None
    for uvname in ('TEXCOORD_0', 'TEXCOORD_1'):
        if uvname in at:
            uv = read_accessor(js, binc, at[uvname]).astype(np.float32)
            break
    nrm = None
    if 'NORMAL' in at:
        nrm = read_accessor(js, binc, at['NORMAL']).astype(np.float32)
        nl = np.linalg.norm(nrm, axis=1, keepdims=True)
        nrm = nrm / np.maximum(nl, 1e-8)
    n_levels = 4

    # densidad de texels del prim: unidades UV por unidad de mundo (mediana
    # perimetral por triangulo). La celda UV se deriva de la celda espacial
    # para que ambas se muevan en bloque: la reduccion dentro de una isla es
    # tan eficaz como solo-posicion, y una costura (hueco UV > celda) JAMAS
    # se cruza. En prim protegidos la celda UV se afina x4.
    uv_scale = 0.0
    if uv is not None:
        e0 = pos[idx[:, 1]] - pos[idx[:, 0]]
        e1 = pos[idx[:, 2]] - pos[idx[:, 0]]
        warea = 0.5 * np.abs(e0[:, 0] * e1[:, 1] - e0[:, 1] * e1[:, 0])
        f0 = uv[idx[:, 1]] - uv[idx[:, 0]]
        f1 = uv[idx[:, 2]] - uv[idx[:, 0]]
        uarea = 0.5 * np.abs(f0[:, 0] * f1[:, 1] - f0[:, 1] * f1[:, 0])
        ok = warea > 1e-12
        if ok.any():
            uv_scale = float(np.median(np.sqrt(uarea[ok] / warea[ok])))

    def cluster(cells):
        cell = ext[axis] / cells
        cols = [np.floor((pos - mn) / cell).astype(np.int64)]
        np.clip(cols[0], 0, cells - 1, out=cols[0])
        if uv is not None and uv_scale > 0.0:
            ucell = cell * uv_scale * (0.25 if protect else 0.5)
            cols.append(np.floor(uv / ucell).astype(np.int64))
        if nrm is not None:
            nk = np.floor((nrm * 0.5 + 0.5) * n_levels).astype(np.int64)
            np.clip(nk, 0, n_levels - 1, out=nk)
            cols.append(nk)
        key = np.concatenate(cols, axis=1)
        _, inv = np.unique(key, axis=0, return_inverse=True)
        inv = inv.reshape(-1)
        k = int(inv.max()) + 1
        cnt = np.bincount(inv, minlength=k).astype(np.float32)
        cent = np.zeros((k, 3), np.float32)
        for c in range(3):
            cent[:, c] = np.bincount(inv, weights=pos[:, c], minlength=k) / cnt
        d = ((pos - cent[inv]) ** 2).sum(axis=1)
        order = np.lexsort((d, inv))
        _, first = np.unique(inv[order], return_index=True)
        rep = order[first]
        nidx = inv[idx]
        keep = ((nidx[:, 0] != nidx[:, 1]) & (nidx[:, 1] != nidx[:, 2])
                & (nidx[:, 0] != nidx[:, 2]))
        return rep, nidx[keep], int(keep.sum())

    # prim protegido: nunca se busca por debajo de rejillas que preserven
    # los rasgos pequenos de la cara (96 divisiones ~ celdas de 1.7 cm)
    lo = 96 if protect else 2
    hi, best = 4096, lo
    while lo <= hi:
        mid = (lo + hi) // 2
        _, idx_mid, tris_mid = cluster(mid)
        if tris_mid <= budget:
            best = mid
            lo = mid + 1
        else:
            hi = mid - 1
    rep, nidx, ntris = cluster(best)
    if ntris > budget:
        return None

    newpos = pos[rep]
    out = {'POSITION': newpos}
    for name in ('NORMAL', 'TEXCOORD_0', 'TEXCOORD_1', 'COLOR_0'):
        if name in at:
            arr = read_accessor(js, binc, at[name]).astype(np.float32)
            vals = arr[rep].copy()
            if name == 'NORMAL':
                nrm = np.linalg.norm(vals, axis=1, keepdims=True)
                vals = vals / np.maximum(nrm, 1e-8)
            out[name] = vals
    for name in ('JOINTS_0', 'WEIGHTS_0'):
        if name in at:
            out[name] = read_accessor(js, binc, at[name])[rep]
    if 'WEIGHTS_0' in out:
        w = out['WEIGHTS_0']
        sw = w.sum(axis=1, keepdims=True)
        out['WEIGHTS_0'] = w / np.maximum(sw, 1e-8)
    return out, nidx


def texture_alpha_needs(js):
    """texture index -> True si algun material con BLEND/MASK la usa."""
    need = set()
    for m in js.get('materials', []):
        if m.get('alphaMode', 'OPAQUE') == 'OPAQUE':
            continue
        pbr = m.get('pbrMetallicRoughness', {})
        for t in (pbr.get('baseColorTexture'), m.get('emissiveTexture')):
            if t is not None:
                need.add(t['index'])
    return need


def tex_index_of_texture(js, ti):
    src = js['textures'][ti].get('source')
    return src if src is not None else -1


def optimize_textures(js0, js, binc, maxdim):
    """Dedupe + resize de imagenes. Devuelve (images, textures) nuevos y bytes."""
    need_alpha = texture_alpha_needs(js)
    tex_to_img = [t.get('source', -1) for t in js0.get('textures', [])]
    used_imgs = sorted({s for s in tex_to_img if s >= 0})

    new_images, img_map = [], {}
    cache = {}
    total = 0
    for ii in used_imgs:
        img = js0['images'][ii]
        bv = js0['bufferViews'][img['bufferView']]
        raw = binc[bv.get('byteOffset', 0):bv.get('byteOffset', 0) + bv['byteLength']]
        h = hashlib.md5(raw).hexdigest()  # sobre datos ORIGINALES (binc inmutable)
        if h in cache:
            img_map[ii] = cache[h]
            continue
        im = Image.open(io.BytesIO(raw))
        alpha = ii in need_alpha or im.mode in ('RGBA', 'LA')
        if max(im.size) > maxdim:
            r = maxdim / max(im.size)
            im = im.resize((max(1, int(im.size[0] * r)), max(1, int(im.size[1] * r))),
                           Image.LANCZOS)
        # JPEG para opacas (orden admin 2026-12-13): build.sh habilita
        # SUPPORT_FILEFORMAT_JPG=1 en rtextures.o, el juego decodifica 1:1
        # (sonda tools/chars jpg probe + PATCH-raylib-jpeg.md). Con alpha y
        # texturas de datos (normal/metalRough) seguimos en PNG sin perdida.
        buf = io.BytesIO()
        if alpha:
            im = im.convert('RGBA')
            im.save(buf, 'PNG', optimize=True)
            mime = 'image/png'
        else:
            im = im.convert('RGB')
            im.save(buf, 'JPEG', quality=85, optimize=True)
            mime = 'image/jpeg'
        data = buf.getvalue()
        off = 0 if not binc else 0
        img_map[ii] = len(new_images)
        cache[h] = img_map[ii]
        new_images.append({'data': data, 'mime': mime, 'w': im.size[0], 'h': im.size[1]})
        total += len(data)
    return new_images, img_map, total


def optimize_vrm(src, dst, tri_budget, maxtex, flip_uv=False):
    js, binc = read_glb(src)
    js0 = json.loads(json.dumps(js))
    bins = []
    js['accessors'] = []
    js['bufferViews'] = []

    # --- mallas: decimate + strip morph targets ---
    # grid GLOBAL del modelo (misma rejilla en todas las primitivas -> sin
    # grietas entre parches de material) y budget repartido por proporcion.
    prim_tris = []
    for mesh in js.get('meshes', []):
        for prim in mesh.get('primitives', []):
            n = js0['accessors'][prim['indices']]['count'] // 3
            prim_tris.append((prim, n))
    total_tris = sum(n for _, n in prim_tris)
    gpos_all = []
    for prim, _ in prim_tris:
        gpos_all.append(read_accessor(js0, binc, prim['attributes']['POSITION']).astype(np.float32))
    gall = np.concatenate(gpos_all, axis=0)
    gmn, gmx = gall.min(axis=0), gall.max(axis=0)
    gext = np.maximum(gmx - gmn, 1e-5)
    gaxis = int(np.argmax(gext))
    grid = (gmn, gext, gaxis)

    for prim, n in prim_tris:
        prim.pop('targets', None)
        prim.pop('extras', None)
        mesh_budget = max(24, int(tri_budget * n / max(total_tris, 1)))
        mat_name = ''
        mi = prim.get('material')
        if mi is not None and mi < len(js0.get('materials', [])):
            mat_name = (js0['materials'][mi].get('name') or '').lower()
        protect = any(h in mat_name for h in FACE_HINTS)
        r = decimate_primitive(js0, binc, prim, mesh_budget, grid, protect)
        if r is None and n > mesh_budget:
            print(f'  prim material="{mat_name}" se queda SIN decimar '
                  f'({n} tris > budget {mesh_budget}; preserva costuras)')
        # NOTA 2026-12-10: NO invertir UVs aqui. Verificado con quad GLB
        # sintetico de gradiente: raylib real sube la textura con fila 0 =
        # v=0, que ES la convencion glTF (uv 0,0 = top-left) -> correcto sin
        # flip. El renderer software RLSW del sandbox muestrea v invertido
        # (bug del sandbox, igual que su framebuffer: las capturas de pistas
        # salian "al reves"); flippear UVs aqui arreglaria el sandbox pero
        # romperia la GPU real del admin y Android.
        old = prim['attributes']
        new = {}
        if r is None:
            for name in ('POSITION', 'NORMAL', 'TEXCOORD_0', 'TEXCOORD_1',
                         'COLOR_0', 'JOINTS_0', 'WEIGHTS_0'):
                if name in old:
                    arr = read_accessor(js0, binc, old[name])
                    if flip_uv and name in ('TEXCOORD_0', 'TEXCOORD_1'):
                        arr = arr.astype(np.float32)
                        arr[:, 1] = 1.0 - arr[:, 1]
                    new[name] = write_accessor(
                        js, bins, arr, 34962,
                        normalized=bool(js0['accessors'][old[name]].get('normalized')))
            iarr = read_accessor(js0, binc, prim['indices'])
            prim['indices'] = write_accessor(
                js, bins, iarr, 34963,
                normalized=bool(js0['accessors'][prim['indices']].get('normalized')))
        else:
            attrs, nidx = r
            for name in ('POSITION', 'NORMAL', 'TEXCOORD_0', 'TEXCOORD_1',
                         'COLOR_0'):
                if name in attrs:
                    if flip_uv and name in ('TEXCOORD_0', 'TEXCOORD_1'):
                        attrs[name][:, 1] = 1.0 - attrs[name][:, 1]
                    new[name] = write_accessor(js, bins, attrs[name], 34962)
            for name in ('JOINTS_0', 'WEIGHTS_0'):
                if name in attrs:
                    new[name] = write_accessor(js, bins, attrs[name], 34962)
            # SCALAR plano (fix 2026-12-13): nidx es (tris,3); escrito asi
            # directo producía accessor type=VEC3 en indices, INVALIDO glTF
            # (raylib lo tolera, Blender 5 no importa). Igual que la ruta de
            # copia, los indices van planos: count = tris*3, type SCALAR.
            prim['indices'] = write_accessor(js, bins, nidx.reshape(-1, 1), 34963)
        prim['attributes'] = new

    # --- texturas ---
    new_images, img_map, tex_bytes = optimize_textures(js0, js, binc, maxtex)
    tex_to_img = [t.get('source', -1) for t in js0.get('textures', [])]
    js['images'] = []
    js['textures'] = []
    tex_of_img = {}
    for data in new_images:
        off = 0 if not bins else bins[-1][1]
        pad = (-off) % 4
        if pad:
            bins.append((b'\x00' * pad, off + pad))
            off += pad
        bins.append((data['data'], off + len(data['data'])))
        js['bufferViews'].append({'buffer': 0, 'byteOffset': off,
                                  'byteLength': len(data['data'])})
        js['images'].append({'bufferView': len(js['bufferViews']) - 1,
                             'mimeType': data['mime']})
        img_idx = len(js['images']) - 1
        js['textures'].append({'source': img_idx})
        tex_of_img[img_idx] = len(js['textures']) - 1

    # remapear materiales -> nuevas texturas (dedupe cambia indices)
    def remap(texref):
        if texref is None:
            return None
        ti = texref['index']
        if ti >= len(tex_to_img) or tex_to_img[ti] < 0:
            return None
        new_img = img_map[tex_to_img[ti]]
        if new_img not in tex_of_img:
            js['textures'].append({'source': new_img})
            tex_of_img[new_img] = len(js['textures']) - 1
        return {'index': tex_of_img[new_img]}

    ext_used = set()
    for m in js.get('materials', []):
        pbr = m.setdefault('pbrMetallicRoughness', {})
        for key, ref in list(pbr.items()):
            if isinstance(ref, dict) and 'index' in ref:
                nr = remap(ref)
                if nr is None:
                    pbr.pop(key)
                else:
                    pbr[key] = nr
        for key in ('emissiveTexture', 'normalTexture', 'occlusionTexture'):
            ref = m.get(key)
            if isinstance(ref, dict) and 'index' in ref:
                nr = remap(ref)
                if nr is None:
                    m.pop(key)
                else:
                    m[key] = nr
        exts = m.get('extensions', {})
        for ename, edata in list(exts.items()):
            if isinstance(edata, dict):
                for k, v in list(edata.items()):
                    if isinstance(v, dict) and 'index' in v and k.endswith('Texture'):
                        nr = remap(v)
                        if nr is None:
                            edata.pop(k)
                        else:
                            edata[k] = nr
                if edata:
                    ext_used.add(ename)
                else:
                    exts.pop(ename)
        if not exts:
            m.pop('extensions', None)

    old_used = set(js.get('extensionsUsed', []))
    old_used &= {'VRM', 'KHR_materials_unlit', 'KHR_texture_transform'}
    js['extensionsUsed'] = sorted(old_used | ext_used)
    js.get('extensionsRequired', []) and None
    req = [r for r in js.get('extensionsRequired', [])
           if r in ('KHR_materials_unlit', 'KHR_texture_transform')]
    if req:
        js['extensionsRequired'] = req
    else:
        js.pop('extensionsRequired', None)
    # expressions/blendshapes referian morph targets eliminados
    ext = js.get('extensions', {}).get('VRM', {})
    if 'blendShapeMaster' in ext:
        ext.pop('blendShapeMaster')
        js['extensions']['VRM'] = ext
    js.pop('extensionsUsed', None) if False else None

    # --- skins: colapsar las skins duplicadas + reescribir IBM ---
    # VRoid emite una skin IDENTICA por nodo mesh (Face/Body/Hair, mismo array
    # de joints verificado en los 21 VRM originales). raylib solo carga
    # skins[0] ("can only load one skin") y los meshes de las otras skins
    # pierden su mapeo de huesos -> deformacion con huesos ajenos. Conservar
    # una sola skin corregirlo sin remapear JOINTS_0 (identicos por indice).
    sk = js.get('skins', [])
    if len(sk) > 1:
        jsets = {tuple(s.get('joints', [])) for s in sk}
        if len(jsets) == 1:
            ibm = sk[0].get('inverseBindMatrices')
            if ibm is not None:
                arr = read_accessor(js0, binc, ibm)
                sk[0]['inverseBindMatrices'] = write_accessor(js, bins, arr, 0)
            js['skins'] = [sk[0]]
            for node in js.get('nodes', []):
                if 'skin' in node:
                    node['skin'] = 0
            print(f'  skins: {len(sk)} -> 1 (joints identicos, colapsadas)')
        else:
            print(f'  AVISO: {len(sk)} skins con joints distintos: no colapsadas')
            for skin in sk:
                ibm = skin.get('inverseBindMatrices')
                if ibm is not None:
                    arr = read_accessor(js0, binc, ibm)
                    skin['inverseBindMatrices'] = write_accessor(js, bins, arr, 0)
    elif sk:
        ibm = sk[0].get('inverseBindMatrices')
        if ibm is not None:
            arr = read_accessor(js0, binc, ibm)
            sk[0]['inverseBindMatrices'] = write_accessor(js, bins, arr, 0)

    # buffer final
    body = b''.join(d for d, _ in bins)
    js['buffers'] = [{'byteLength': len(body)}]

    out_json = json.dumps(js, separators=(',', ':')).encode('utf-8')
    padj = (-len(out_json)) % 4
    out_json += b' ' * padj
    padb = (-len(body)) % 4
    body += b'\x00' * padb
    total = 12 + 8 + len(out_json) + 8 + len(body)
    glb = struct.pack('<III', GLB_MAGIC, 2, total)
    glb += struct.pack('<II', len(out_json), CHUNK_JSON) + out_json
    glb += struct.pack('<II', len(body), CHUNK_BIN) + body
    comp = gzip.compress(glb, 9)
    with open(dst, 'wb') as f:
        f.write(comp)

    tris = 0
    for mesh in js['meshes']:
        for prim in mesh['primitives']:
            if prim.get('indices') is None or prim['indices'] >= len(js['accessors']):
                raise RuntimeError(f"prim con indices invalido: {prim['indices']} de {len(js['accessors'])}")
            tris += js['accessors'][prim['indices']]['count'] // 3
    return tris, tex_bytes, len(comp)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--in', dest='src', default='assets/characters')
    ap.add_argument('--out', dest='dst', default='assets/characters_opt')
    ap.add_argument('--lod', action='append', default=None,
                    help='tris:maxtex, repetible (default 16000:1024 y 6000:512)')
    ap.add_argument('--only', default=None)
    ap.add_argument('--flip-uv', dest='flip_uv', action='store_true',
                    help='invertir UV v (1-v). OFF por defecto: raylib real '
                         'sube fila 0 de la imagen a v=0, que es la convencion '
                         'glTF. Usar SOLO si en la GPU real se observan los '
                         'rasgos faciales verticalmente invertidos (el '
                         'renderer software RLSW del sandbox muestrea v al '
                         'reves y NO es senal de nada).')
    args = ap.parse_args()
    lods = args.lod or ['16000:1024', '6000:512']

    os.makedirs(args.dst, exist_ok=True)
    tot_old = tot_new = 0
    for fn in sorted(os.listdir(args.src)):
        if not fn.endswith('.vrm'):
            continue
        if args.only and args.only not in fn:
            continue
        src = os.path.join(args.src, fn)
        stem = fn[:-4]
        with open(src, 'rb') as f:
            tot_old += os.path.getsize(src)
        for lod in lods:
            tris_b, tex_b = (int(x) for x in lod.split(':'))
            # budget >= 99000 = sin decimacion efectiva: variante __hq de
            # retratos (geometria completa, solo texturas comprimidas). El
            # nombre deja de llevar el budget porque es fijo por diseno:
            # PortraitPathOf prefiere __hq y cae a __lo16000/__lo6000.
            suffix = 'hq' if tris_b >= 99000 else f'lo{tris_b}'
            dst = os.path.join(args.dst, f'{stem}__{suffix}.vrm')
            tris, tb, outsz = optimize_vrm(src, dst, tris_b, tex_b,
                                           flip_uv=args.flip_uv)
            tot_new += outsz
            print(f'{fn} -> {os.path.basename(dst)}: {tris} tris, tex={tb/1e6:.1f}MB, '
                  f'{outsz/1e6:.1f}MB gzip')
    print(f'TOTAL entrada {tot_old/1e6:.1f}MB -> salida {tot_new/1e6:.1f}MB')


if __name__ == '__main__':
    main()
