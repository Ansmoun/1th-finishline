#!/usr/bin/env python3
"""Ensambla un GLB de coche VDrift desde los OBJ generados por el conversor
oficial de VDrift (tools/vdconvert/), fiel a la semantica de model_joe03.cpp:

- dedup de vertices por el trio (vi, ni, ti) hecho por el conversor oficial
  (el OBJ resultante trae v/vt/vn 1:1, con las aristas duras preservadas)
- normales tal cual vienen en el archivo (no se recalculan ni suavizan)

Uso:
  python3 joe2glb.py <dir_obj> <dir_datos_vdrift> <png_body_horneado> <out.glb>

  dir_obj            OBJs body/glass/interior/oem_wheel producidos por vdconv
  dir_datos_vdrift   carpeta del coche en vdrift-data (para glass/interior/rin
                     originales y las posiciones de rueda del .car)
  png_body_horneado  albedo del body ya compuesto (pintura + decal + overlays)

Convenciones del juego (ver TECNICAS y convert.py):
- coords VDrift (x lat, y fwd, z up) -> juego (x, z, -y); la transformada es
  una rotacion propia (det=+1): el winding y las normales se transforman igual
- WINDING: el body/glass/interior del TL2 vienen CW respecto a sus normales
  (volumen firmado -6.12 m3, 0/4916 caras concuerdan con vdconv) pero el rin
  viene CCW correcto: la convencion NO es uniforme entre partes. Se
  autodetecta por parte (concuerdo winding vs normal < 50% -> invertir
  0,2,1), antes y despues del espejado del rin.
- rin: malla cruda para el lado IZQUIERDO (asi viene authorizada en el .car),
  espejada (x*=-1) para el derecho
- ruedas como nodos con translation; raylib hornea la transformada al cargar
"""

import json
import os
import struct
import sys


def parse_obj(path):
    vs, vts, vns = [], [], []
    tris = []
    for line in open(path):
        if line.startswith("v "):
            p = line.split()
            vs.append((float(p[1]), float(p[2]), float(p[3])))
        elif line.startswith("vt "):
            p = line.split()
            vts.append((float(p[1]), float(p[2])))
        elif line.startswith("vn "):
            p = line.split()
            vns.append((float(p[1]), float(p[2]), float(p[3])))
        elif line.startswith("f "):
            idx = []
            for tok in line.split()[1:]:
                q = tok.split("/")
                vi = int(q[0]) - 1
                ti = int(q[1]) - 1 if len(q) > 1 and q[1] else vi
                ni = int(q[2]) - 1 if len(q) > 2 and q[2] else 0
                idx.append((vi, ti, ni))
            for k in range(1, len(idx) - 1):
                tris.append((idx[0], idx[k], idx[k + 1]))
    verts = []
    vmap = {}
    faces = []
    for tri in tris:
        f = []
        for (vi, ti, ni) in tri:
            key = (vi, ti, ni)
            if key not in vmap:
                vmap[key] = len(verts)
                p = vs[vi]
                t = vts[ti] if ti < len(vts) else (0.0, 0.0)
                n = vns[ni] if ni < len(vns) else (0.0, 1.0, 0.0)
                verts.append((p, t, n))
            f.append(vmap[key])
        faces.append(f)
    return verts, faces


def vd_to_game(v):
    return (v[0], v[2], -v[1])


def transform_part(verts, mirror=False):
    sx = -1.0 if mirror else 1.0
    out = []
    for (p, t, n) in verts:
        g = vd_to_game((sx * p[0], p[1], p[2]))
        gn = vd_to_game((sx * n[0], n[1], n[2]))
        out.append((g, t, gn))
    return out


def scale_wheel(verts, sc_w, sc_d):
    return [((p[0] * sc_w, p[1] * sc_d, p[2] * sc_d), t, n) for (p, t, n) in verts]


def flip_winding(faces):
    return [[f[0], f[2], f[1]] for f in faces]


def winding_agreement(verts, faces):
    ok = 0
    for f in faces:
        p0, p1, p2 = verts[f[0]][0], verts[f[1]][0], verts[f[2]][0]
        e1 = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
        e2 = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
        fc = (e1[1] * e2[2] - e1[2] * e2[1],
              e1[2] * e2[0] - e1[0] * e2[2],
              e1[0] * e2[1] - e1[1] * e2[0])
        n = verts[f[0]][2]
        if fc[0] * n[0] + fc[1] * n[1] + fc[2] * n[2] > 0.0:
            ok += 1
    return ok / max(len(faces), 1)


def fix_winding(verts, faces):
    if winding_agreement(verts, faces) < 0.5:
        return verts, flip_winding(faces)
    return verts, faces


def parse_car_wheelpos(path):
    """Posiciones de [wheel.*] del .car (x lat, y fwd, z up)."""
    wheels = {}
    cur = None
    for line in open(path):
        line = line.split("#")[0].strip()
        if line.startswith("[wheel.") and line.endswith("]") \
                and not any(s in line for s in (".coilover", ".brake", ".tire", ".hinge")):
            cur = line[1:-1].split(".")[1]
        elif line.startswith("["):
            cur = None
        elif cur is not None and line.startswith("position"):
            wheels[cur] = [float(x) for x in line.split("=")[1].split(",")[:3]]
    return wheels


def remap_collapsed(verts, target):
    out = []
    for (p, (u, v), n) in verts:
        if u == 0.0 and v == 1.0:
            u, v = target
        out.append((p, (u, v), n))
    return out


def f32(flat):
    return struct.pack(f"<{len(flat)}f", *flat)


class GLB:
    def __init__(self):
        self.bin = bytearray()
        self.views = []
        self.accessors = []
        self.images = []
        self.textures = []
        self.materials = []
        self.meshes = []
        self.nodes = []

    def add_view(self, data, target=None):
        while len(self.bin) % 4:
            self.bin.append(0)
        off = len(self.bin)
        self.bin += data
        v = {"buffer": 0, "byteOffset": off, "byteLength": len(data)}
        if target:
            v["target"] = target
        self.views.append(v)
        return len(self.views) - 1


def add_mesh(g, verts, faces, texpath, alpha=False, double_sided=False, name=""):
    pos = [v[0] for v in verts]
    uv = [v[1] for v in verts]
    nrm = [v[2] for v in verts]
    idx = [i for f in faces for i in f]

    pv = g.add_view(f32([c for p in pos for c in p]), 34962)
    mn = [min(p[i] for p in pos) for i in range(3)]
    mx = [max(p[i] for p in pos) for i in range(3)]
    g.accessors.append({"bufferView": pv, "componentType": 5126, "count": len(pos),
                        "type": "VEC3", "min": mn, "max": mx})
    ai_pos = len(g.accessors) - 1

    uvv = g.add_view(f32([c for t in uv for c in t]), 34962)
    g.accessors.append({"bufferView": uvv, "componentType": 5126, "count": len(uv),
                        "type": "VEC2"})
    ai_uv = len(g.accessors) - 1

    nv = g.add_view(f32([c for n in nrm for c in n]), 34962)
    g.accessors.append({"bufferView": nv, "componentType": 5126, "count": len(nrm),
                        "type": "VEC3"})
    ai_nrm = len(g.accessors) - 1

    if max(idx) < 65536:
        iv = g.add_view(struct.pack(f"<{len(idx)}H", *idx), 34963)
        ct = 5123
    else:
        iv = g.add_view(struct.pack(f"<{len(idx)}I", *idx), 34963)
        ct = 5125
    g.accessors.append({"bufferView": iv, "componentType": ct, "count": len(idx),
                        "type": "SCALAR"})
    ai_idx = len(g.accessors) - 1

    data = open(texpath, "rb").read()
    ivw = g.add_view(data)
    g.images.append({"bufferView": ivw, "mimeType": "image/png"})
    g.textures.append({"source": len(g.images) - 1, "sampler": 0})
    mat = {
        "name": name,
        "pbrMetallicRoughness": {"baseColorTexture": {"index": len(g.textures) - 1},
                                 "metallicFactor": 0.0, "roughnessFactor": 0.65},
        "doubleSided": bool(double_sided),
    }
    if alpha:
        mat["alphaMode"] = "BLEND"
    g.materials.append(mat)
    g.meshes.append({"primitives": [{"attributes": {"POSITION": ai_pos, "NORMAL": ai_nrm,
                                                    "TEXCOORD_0": ai_uv},
                                     "indices": ai_idx, "material": len(g.materials) - 1}]})
    return len(g.meshes) - 1


def main():
    obj_dir, data_dir, body_png, out_path = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
    car = os.path.join(data_dir, [f for f in os.listdir(data_dir) if f.endswith(".car")][0])
    wheels = parse_car_wheelpos(car)

    g = GLB()

    body_verts, body_faces = parse_obj(os.path.join(obj_dir, "body.obj"))
    body_verts = remap_collapsed(body_verts, (0.1329423, 0.9921799))
    bv, bf = fix_winding(transform_part(body_verts), body_faces)
    mesh_body = add_mesh(g, bv, bf, body_png, name="body")

    glass_verts, glass_faces = parse_obj(os.path.join(obj_dir, "glass.obj"))
    gv, gf = fix_winding(transform_part(glass_verts), glass_faces)
    mesh_glass = add_mesh(g, gv, gf,
                          os.path.join(data_dir, "glass.png"),
                          alpha=True, double_sided=True, name="glass")

    int_verts, int_faces = parse_obj(os.path.join(obj_dir, "interior.obj"))
    iv, iff = fix_winding(transform_part(int_verts), int_faces)
    mesh_int = add_mesh(g, iv, iff,
                        os.path.join(data_dir, "interior.png"), name="interior")

    w_verts, w_faces = parse_obj(os.path.join(obj_dir, "oem_wheel.obj"))
    mw = max(p[0] for p, _, _ in w_verts) - min(p[0] for p, _, _ in w_verts)
    md = 2.0 * max(max(p[1] for p, _, _ in w_verts), max(p[2] for p, _, _ in w_verts))
    d = 14.0 * 0.0254 + 2.0 * (185.0 * 60.0 / 100.0) / 1000.0
    sc_d = d / md if md > 0 else 1.0
    sc_w = 0.185 / mw if mw > 0 else 1.0
    wv_l, wf_l = fix_winding(scale_wheel(transform_part(w_verts), sc_w, sc_d), w_faces)
    mesh_wl = add_mesh(g, wv_l, wf_l,
                       os.path.join(data_dir, "oem_wheel.png"), name="wheel_l")
    wv_r, wf_r = fix_winding(scale_wheel(transform_part(w_verts, mirror=True), sc_w, sc_d),
                             w_faces)
    mesh_wr = add_mesh(g, wv_r, wf_r,
                       os.path.join(data_dir, "oem_wheel.png"), name="wheel_r")

    g.nodes.append({"mesh": mesh_body, "name": "body"})
    g.nodes.append({"mesh": mesh_glass, "name": "glass"})
    g.nodes.append({"mesh": mesh_int, "name": "interior"})
    for key in ("fl", "fr", "rl", "rr"):
        p = wheels[key]
        gx, gy, gz = vd_to_game(tuple(p))
        mesh = mesh_wr if key[1] == "r" else mesh_wl
        g.nodes.append({"mesh": mesh, "name": f"wheel_{key}",
                        "translation": [gx, gy, gz]})

    gltf = {
        "asset": {"version": "2.0", "generator": "1th-finishline joe2glb (vdconv oficial)"},
        "scene": 0,
        "scenes": [{"nodes": list(range(len(g.nodes)))}],
        "nodes": g.nodes,
        "meshes": g.meshes,
        "materials": g.materials,
        "textures": g.textures,
        "images": g.images,
        "samplers": [{"magFilter": 9729, "minFilter": 9987, "wrapS": 10497, "wrapT": 10497}],
        "bufferViews": g.views,
        "accessors": g.accessors,
        "buffers": [{"byteLength": len(g.bin)}],
    }
    bj = json.dumps(gltf, separators=(",", ":")).encode()
    while len(bj) % 4:
        bj += b" "
    while len(g.bin) % 4:
        g.bin.append(0)
    total = 12 + 8 + len(bj) + 8 + len(g.bin)
    out = b"glTF" + struct.pack("<II", 2, total)
    out += struct.pack("<I", len(bj)) + b"JSON" + bj
    out += struct.pack("<I", len(g.bin)) + b"BIN\x00" + bytes(g.bin)
    open(out_path, "wb").write(out)
    tris = sum(g.accessors[p["primitives"][0]["indices"]]["count"] // 3
               for p in g.meshes)
    print(f"OK {out_path}: {len(g.meshes)} meshes, {tris} tris, "
          f"{os.path.getsize(out_path)} bytes")


if __name__ == "__main__":
    main()
