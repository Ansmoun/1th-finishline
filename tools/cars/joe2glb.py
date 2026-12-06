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
- rin: VDrift NO usa el .joe tal cual: cargraphics.cpp LoadWheel hace
  Translate(-0.375,0,0) + Scale(width_tire, diameter_RIN, diameter_RIN) al
  disco (oem_wheel.joe), le CONCATENA un aro generado con mg_rim, y el
  conjunto se usa crudo para el lado izquierdo y espejado (scale=-1,1,1 del
  .car) para el derecho. Portar el .joe a escala del neumatico (0.5776 m)
  es un bug: el disco tapa la goma entera (diagnostico 2026-12-27)
- gomas: VDrift no trae malla de goma en los .joe; la genera proceduralmente
  en MeshGen::mg_tire (src/graphics/mesh_gen.cpp). Aqui se porta 1:1 (8 anillos
  x 33 verts, 14 tris por segmento, UVs por formula) con normales radiales y
  se comparte un solo mesh para las 4 ruedas (es simetrica)
- glass.png se embebe con el alpha reducido (mas transparencia: se ve el
  interior a traves del cristal)
"""

import json
import math
import os
import struct
import sys
import tempfile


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


def transform_part(verts):
    out = []
    for (p, t, n) in verts:
        out.append((vd_to_game(p), t, vd_to_game(n)))
    return out


def gen_rim_ring(section_width_mm, rim_diameter_in, flange_displacement_mm):
    """Port 1:1 de MeshGen::mg_rim (mesh_gen.cpp): 6 anillos x 33 verts,
    3 tubos de 2 tris por segmento, UVs por formula. Normales analiticas
    (cilindro radial exacto; bisel axial+radial). Coords VDrift."""
    segments = 32
    va = segments + 1
    inner_radius = rim_diameter_in * 0.0254 * 0.5
    flange_outer_radius = inner_radius * 1.08
    inner_radius -= 0.010
    sw = section_width_mm / 1000.0
    flange_outside_width = sw - sw / 4.0
    inner_width = flange_outside_width - flange_displacement_mm / 1000.0 * 2.0

    rings = [
        (0.5 * flange_outside_width, flange_outer_radius, 1.0,
         0.010, flange_outer_radius - inner_radius),
        (0.5 * inner_width, inner_radius, 0.875,
         0.010, flange_outer_radius - inner_radius),
        (0.5 * inner_width, inner_radius, 0.875, 0.0, 1.0),
        (-0.5 * inner_width, inner_radius, 0.75, 0.0, 1.0),
        (-0.5 * inner_width, inner_radius, 0.875,
         -0.010, flange_outer_radius - inner_radius),
        (-0.5 * flange_outside_width, flange_outer_radius, 0.75,
         -0.010, flange_outer_radius - inner_radius),
    ]
    verts = []
    for (x, r, v, ax, rad) in rings:
        ln = math.hypot(ax, rad)
        for lv in range(va):
            a = 2.0 * math.pi * lv / segments
            c, s = math.cos(a), math.sin(a)
            verts.append(((x, r * c, r * s), (lv / segments, v),
                          (ax / ln, rad / ln * c, rad / ln * s)))
    faces = []
    for seg in range(segments):
        for k in (0, 2, 4):
            faces.append([k * va + seg, k * va + seg + 1, (k + 1) * va + seg])
            faces.append([(k + 1) * va + seg, k * va + seg + 1,
                          (k + 1) * va + seg + 1])
    return verts, faces


def disk_vdrift(verts):
    """cargraphics.cpp LoadWheel: Translate(-0.375,0,0) y luego
    Scale(0.185, 0.3556, 0.3556) (ancho del neumatico, diametro del RIN).
    VertexArray::Scale escala normales por componente y normaliza."""
    sx, sd = 0.185, 0.3556
    out = []
    for (p, t, n) in verts:
        g = ((p[0] - 0.375) * sx, p[1] * sd, p[2] * sd)
        nx, ny, nz = n[0] * sx, n[1] * sd, n[2] * sd
        ln = math.sqrt(nx * nx + ny * ny + nz * nz)
        if ln > 0:
            nx, ny, nz = nx / ln, ny / ln, nz / ln
        out.append((g, t, (nx, ny, nz)))
    return out


def mirror_x(verts):
    return [((-p[0], p[1], p[2]), t, (-n[0], n[1], n[2])) for (p, t, n) in verts]


def flip_winding(faces):
    return [[f[0], f[2], f[1]] for f in faces]


def winding_agreement(verts, faces):
    """Fraccion de caras cuyo winding concuerda con la normal del vertice 0.
    Las caras con cruz ~0 respecto a la normal (p.ej. quads a x constante de
    la goma con normales radiales) no votan: contarlas como desacuerdo hace
    que fix_winding voltee mallas correctas (bug de la goma invisible)."""
    ok = 0
    total = 0
    for f in faces:
        p0, p1, p2 = verts[f[0]][0], verts[f[1]][0], verts[f[2]][0]
        e1 = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
        e2 = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
        fc = (e1[1] * e2[2] - e1[2] * e2[1],
              e1[2] * e2[0] - e1[0] * e2[2],
              e1[0] * e2[1] - e1[1] * e2[0])
        n = verts[f[0]][2]
        d = fc[0] * n[0] + fc[1] * n[1] + fc[2] * n[2]
        if abs(d) < 1e-12:
            continue
        total += 1
        if d > 0.0:
            ok += 1
    return ok / total if total else 1.0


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


def gen_tire(section_width_mm, aspect_ratio, rim_diameter_in):
    """Port 1:1 de MeshGen::mg_tire (mesh_gen.cpp). Malla en coords VDrift,
    hub en el origen, eje lateral = x. Vertices (p, uv, n)."""
    segments_around = 32
    section_width_m = section_width_mm / 1000.0
    rim_radius_m = rim_diameter_in * 0.0254 * 0.5
    inner_radius = rim_radius_m * 1.08
    tread_width = section_width_m - section_width_m / 4.0
    ar = aspect_ratio
    if ar <= 0:
        ar = 82.0
    if ar > 1:
        ar = ar / 100.0
    if ar > 2:
        tread_radius = ar / 2000.0
    else:
        tread_radius = section_width_m * ar + rim_radius_m
    inner_width = tread_width
    sidewall_bulge = inner_width * 0.050
    shoulder_bulge = tread_width * 0.050
    total_sidewall_height = section_width_m * ar
    sidewall_radius = total_sidewall_height / 2.0 + rim_radius_m
    shoulder_radius = total_sidewall_height / 1.1 + rim_radius_m

    rings = [
        (0.5 * inner_width, inner_radius, 0.00),
        (0.5 * tread_width + sidewall_bulge, sidewall_radius, 0.10),
        (0.5 * tread_width + shoulder_bulge, shoulder_radius, 0.25),
        (0.5 * tread_width, tread_radius, 0.333333333),
        (-0.5 * tread_width, tread_radius, 0.666666666),
        (-0.5 * tread_width - shoulder_bulge, shoulder_radius, 0.75),
        (-0.5 * tread_width - sidewall_bulge, sidewall_radius, 0.90),
        (-0.5 * inner_width, inner_radius, 1.00),
    ]
    va = segments_around + 1
    verts = []
    for k, (x, r, v) in enumerate(rings):
        for lv in range(va):
            a = 2.0 * math.pi * lv / segments_around
            c, s = math.cos(a), math.sin(a)
            verts.append(((x, r * c, r * s), (lv / segments_around, v),
                          (0.0, c, s)))
    faces = []
    for seg in range(segments_around):
        for k in range(7):
            faces.append([k * va + seg, (k + 1) * va + seg, k * va + seg + 1])
            faces.append([(k + 1) * va + seg, (k + 1) * va + seg + 1,
                          k * va + seg + 1])
    return verts, faces


def reduce_png_alpha(src_path, dst_path, max_alpha):
    try:
        from PIL import Image
    except ImportError:
        return src_path
    im = Image.open(src_path).convert("RGBA")
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a > max_alpha:
                px[x, y] = (r, g, b, max_alpha)
    im.save(dst_path)
    return dst_path


BLACK_UV = (0.065, 0.95)  # texel negro puro del atlas (fila superior)


def handle_face(verts, f):
    """Caras de la caja de la manilla: banda y/z para los 3 verts y al menos
    uno sobresaliendo (|x|>0.86). Los verts del borde se comparten con la
    puerta (|x|~0.80), por eso un predicado puramente por vertice no cuadra."""
    in_band = all(0.19 < verts[i][0][1] < 0.27 and -0.45 < verts[i][0][2] < -0.32
                  for i in f)
    return in_band and any(abs(verts[i][0][0]) > 0.86 for i in f)


def blacken_faces(verts, faces, face_pred, uv_black=BLACK_UV):
    """Remapea a uv_black los UVs de las caras que cumple face_pred. Duplica
    vertices: la manilla del body.joe comparte verts con la puerta y sus UVs
    caen en el texel de pintura, por lo que era invisible (coords juego:
    caja en |x| 0.91-0.92, y 0.20-0.26, z -0.41..-0.36; la protuberancia
    superior y 0.29-0.32 es el retrovisor y se deja color carroceria)."""
    extra = list(verts)
    out = []
    for f in faces:
        if face_pred(verts, f):
            nf = []
            for i in f:
                p, _, n = verts[i]
                extra.append((p, uv_black, n))
                nf.append(len(extra) - 1)
            out.append(nf)
        else:
            out.append(f)
    return extra, out


def push_quad(out_v, out_f, corners, n, uv=BLACK_UV):
    """Quad con vertices duplicados (normal/uv por cara). corners: 4
    posiciones en orden de anillo; se orientan para que el winding concuerde
    con la normal n."""
    a, b, c, d = corners
    e1 = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
    e2 = (d[0] - a[0], d[1] - a[1], d[2] - a[2])
    cr = (e1[1] * e2[2] - e1[2] * e2[1],
          e1[2] * e2[0] - e1[0] * e2[2],
          e1[0] * e2[1] - e1[1] * e2[0])
    if cr[0] * n[0] + cr[1] * n[1] + cr[2] * n[2] < 0:
        a, b, c, d = a, d, c, b
    base = len(out_v)
    for p in (a, b, c, d):
        out_v.append((p, uv, n))
    out_f.append([base, base + 1, base + 2])
    out_f.append([base, base + 2, base + 3])


def gen_rocker_trim(body_verts):
    """Moldura lateral (rocker) procedural: el TL2 no la trae pintada en el
    atlas ni como geometria en el .joe. Se barre una seccion con profundidad
    real entre los pasos de rueda (z -0.62..0.52), apoyada en el perfil
    lateral medido del body (+0.014 hacia fuera), como la moldura 3D del
    evo9. UV constante en el texel negro del atlas."""
    z0, z1, step = -0.62, 0.52, 0.1
    y_top, y_bot = -0.16, -0.30
    y_lo, y_hi = -0.32, -0.14
    off_out, off_in = 0.014, 0.01

    verts = []
    faces = []
    for sign in (1.0, -1.0):
        slices = []
        z = z0
        while z <= z1 + 1e-9:
            s = 0.0
            for (p, _, _) in body_verts:
                if y_lo < p[1] < y_hi and abs(p[2] - z) <= step * 0.5 + 1e-9:
                    s = max(s, abs(p[0]))
            slices.append([z, s])
            z += step
        valid = [s for (_, s) in slices if s > 0.0]
        if not valid:
            continue
        fill = max(valid)
        for sl in slices:
            if sl[1] <= 0.0:
                sl[1] = fill
        rings = [(sign * (s - off_in), sign * (s + off_out), z)
                 for (z, s) in slices]
        for i in range(len(rings) - 1):
            si0, so0, za = rings[i]
            si1, so1, zb = rings[i + 1]
            push_quad(verts, faces,
                      [(so0, y_top, za), (so0, y_top, zb),
                       (so0, y_bot, zb), (so0, y_bot, za)], (sign, 0.0, 0.0))
            push_quad(verts, faces,
                      [(si0, y_top, za), (so0, y_top, za),
                       (so0, y_top, zb), (si1, y_top, zb)], (0.0, 1.0, 0.0))
            push_quad(verts, faces,
                      [(si0, y_bot, za), (so0, y_bot, za),
                       (so0, y_bot, zb), (si1, y_bot, zb)], (0.0, -1.0, 0.0))
            push_quad(verts, faces,
                      [(si0, y_top, za), (si0, y_top, zb),
                       (si0, y_bot, zb), (si0, y_bot, za)], (-sign, 0.0, 0.0))
        zf, zl = rings[0][2], rings[-1][2]
        push_quad(verts, faces,
                  [(rings[0][0], y_top, zf), (rings[0][1], y_top, zf),
                   (rings[0][1], y_bot, zf), (rings[0][0], y_bot, zf)],
                  (0.0, 0.0, -1.0))
        push_quad(verts, faces,
                  [(rings[-1][0], y_top, zl), (rings[-1][1], y_top, zl),
                   (rings[-1][1], y_bot, zl), (rings[-1][0], y_bot, zl)],
                  (0.0, 0.0, 1.0))
    return verts, faces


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
    tire_png = sys.argv[5] if len(sys.argv) > 5 else None
    car = os.path.join(data_dir, [f for f in os.listdir(data_dir) if f.endswith(".car")][0])
    wheels = parse_car_wheelpos(car)
    glass_alpha = 72  # VDrift trae 129 (50%); bajado a ~28% a peticion del admin

    g = GLB()

    body_verts, body_faces = parse_obj(os.path.join(obj_dir, "body.obj"))
    body_verts = remap_collapsed(body_verts, (0.1329423, 0.9921799))
    bv, bf = fix_winding(transform_part(body_verts), body_faces)
    bv, bf = blacken_faces(bv, bf, handle_face)
    mesh_body = add_mesh(g, bv, bf, body_png, name="body")

    trim_verts, trim_faces = gen_rocker_trim(bv)
    mesh_trim = add_mesh(g, trim_verts, trim_faces, body_png, name="moldura")
    if not trim_faces:
        mesh_trim = None

    glass_verts, glass_faces = parse_obj(os.path.join(obj_dir, "glass.obj"))
    gv, gf = fix_winding(transform_part(glass_verts), glass_faces)
    glass_src = os.path.join(data_dir, "glass.png")
    glass_tmp = os.path.join(tempfile.gettempdir(), "joe2glb_glass.png")
    glass_use = reduce_png_alpha(glass_src, glass_tmp, glass_alpha)
    mesh_glass = add_mesh(g, gv, gf, glass_use,
                          alpha=True, double_sided=True, name="glass")

    int_verts, int_faces = parse_obj(os.path.join(obj_dir, "interior.obj"))
    iv, iff = fix_winding(transform_part(int_verts), int_faces)
    mesh_int = add_mesh(g, iv, iff,
                        os.path.join(data_dir, "interior.png"), name="interior")

    ring_verts, ring_faces = gen_rim_ring(185.0, 14.0, 10.0)
    ring_verts, ring_faces = fix_winding(ring_verts, ring_faces)
    d_verts, d_faces = parse_obj(os.path.join(obj_dir, "oem_wheel.obj"))
    d_verts, d_faces = fix_winding(disk_vdrift(d_verts), d_faces)
    off = len(ring_verts)
    wv = ring_verts + d_verts
    wf = ring_faces + [[i + off for i in f] for f in d_faces]
    wv_l, wf_l = fix_winding(transform_part(wv), wf)
    mesh_wl = add_mesh(g, wv_l, wf_l,
                       os.path.join(data_dir, "oem_wheel.png"), name="wheel_l")
    wv_r, wf_r = fix_winding(mirror_x(wv_l), wf_l)
    mesh_wr = add_mesh(g, wv_r, wf_r,
                       os.path.join(data_dir, "oem_wheel.png"), name="wheel_r")

    tire_verts, tire_faces = (None, None)
    mesh_tire = None
    if tire_png and os.path.isfile(tire_png):
        tv, tf = gen_tire(185.0, 60.0, 14.0)
        tv, tf = fix_winding(transform_part(tv), tf)
        mesh_tire = add_mesh(g, tv, tf, tire_png, name="tire")

    g.nodes.append({"mesh": mesh_body, "name": "body"})
    g.nodes.append({"mesh": mesh_int, "name": "interior"})
    if mesh_trim is not None:
        g.nodes.append({"mesh": mesh_trim, "name": "moldura"})
    for key in ("fl", "fr", "rl", "rr"):
        p = wheels[key]
        gx, gy, gz = vd_to_game(tuple(p))
        mesh = mesh_wr if key[1] == "r" else mesh_wl
        g.nodes.append({"mesh": mesh, "name": f"wheel_{key}",
                        "translation": [gx, gy, gz]})
        if mesh_tire is not None:
            g.nodes.append({"mesh": mesh_tire, "name": f"tire_{key}",
                            "translation": [gx, gy, gz]})
    # el vidrio (alphaMode BLEND) va ULTIMO: si se dibuja antes que el
    # interior opaco escribe depth y el interior falla el z-test (invisible);
    # evo9.glb tambien deja su ES_glass al final
    g.nodes.append({"mesh": mesh_glass, "name": "glass"})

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
