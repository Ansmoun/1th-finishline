"""Pipeline generico por lote (sin preset manual por coche).

Del GLB crudo de Sketchfab al GLB final del juego + anclajes.json:

  1. import + bake de transforms
  2. yaw automatico por sonda de luces (pixeles brillantes poco saturados
     en el extremo +Y frente al -Y); flag "yaw_incierto" si no decide
  3. escala a longitud real, origen a 0.45*altura sobre el suelo
  4. ruedas: si ya vienen separadas se respetan; si estan fusionadas en la
     carroceria, corte por clusters geometricos (4 esquinas)
  5. materiales: clasificacion por nombre (contrato de model.c) con
     fallback por color/bbox; COLOR ORIGINAL siempre (regla admin
     2026-12-12: prohibido pintar blanco); faros con nombre light_* para
     que el tinte del motor jamas los toque
  6. decimado a presupuesto de tris + texturas reescaladas (peso
     proporcional a la calidad visible, hardware Celeron 847, <=3 MB)
  7. anclajes.json (esquema APROBADO 2026-12-13): centroide + normal +
     ejes locales, posiciones en metros del espacio del coche y como
     fraccion normalizada a la longitud del coche
  8. export GLB (strip_blend post-export)

Uso (bpy headless):
  blender -b --factory-startup -P tools/blender_toon/batch_pipeline.py -- \
      SRC.glb OUT.glb <id> [--len 4.4] [--tris 35000] [--yaw auto|0|180] \
      [--informe RUTA.json]

El informe incluye: tris antes/despues, mallas de rueda, peso final,
anclajes generados. Veredicto estetico: laminas aparte (admin).
"""
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# car_pipeline llama main() al nivel de modulo: se importa con la llamada
# neutralizada para reusar solo sus funciones.
import types  # noqa: E402


def _load_car_pipeline():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "car_pipeline.py")
    with open(path) as f:
        src = f.read().replace("\nmain()", "\n# main() desactivado al importar")
    mod = types.ModuleType("car_pipeline")
    mod.__file__ = path
    exec(compile(src, path, "exec"), mod.__dict__)
    return mod


cp = _load_car_pipeline()  # noqa: E402

RULES_GENERICAS = [
    ("brakelight", "light_tail", None),
    ("taillight", "light_tail", None),
    ("tail_light", "light_tail", None),
    ("light_tail", "light_tail", None),
    ("headlight", "light_front", None),
    ("head_light", "light_front", None),
    ("light_front", "light_front", None),
    ("foglight", "light_front", None),
    ("lamp", "light_front", None),
    ("glass", "glass_windows", None),
    ("window", "glass_windows", None),
    ("wind", "glass_windows", None),
    ("crystal", "glass_windows", None),
    ("tire", "tire", None),
    ("tyre", "tire", None),
    ("wheel", "wheel_rim", None),
    ("rim", "wheel_rim", None),
    ("brake", "brake", None),
    ("caliper", "brake", None),
    ("disc", "brake", None),
    ("interior", "interior_shell", None),
    ("seat", "interior_seats", None),
    ("dash", "interior_dash", None),
    ("cabin", "interior_shell", None),
    ("chrome", "exterior_trim", None),
    ("trim", "exterior_trim", None),
    ("grille", "exterior_detail", None),
    ("grill", "exterior_detail", None),
    ("bumper", "exterior_detail", None),
    ("mirror", "exterior_mirror", None),
    ("plate", "exterior_plate", None),
    ("shadow", "exterior_detail", None),
    ("under", "exterior_detail", None),
    ("suspension", "exterior_detail", None),
    ("axle", "exterior_detail", None),
    ("exhaust", "exterior_detail", None),
    ("engine", "interior_dash", None),
    ("steer", "interior_dash", None),
    ("body", "carpaint_body", None),
    ("paint", "carpaint_body", None),
    ("carroceria", "carpaint_body", None),
]


def log(*a):
    print("[batch]", *a, flush=True)


def mat_image(mat):
    """Primera imagen del nodo tree del material (o None)."""
    if mat is None or not mat.use_nodes:
        return None
    for n in mat.node_tree.nodes:
        if n.type == "TEX_IMAGE" and n.image is not None:
            return n.image
    return None


def sample_pixels(img, us, vs):
    """Media de (V, sat, es_rojo) en coords UV [0,1] de una imagen."""
    if img is None or img.size[0] < 2 or img.size[1] < 2:
        return None
    px = np.array(img.pixels[:], dtype=np.float32).reshape(
        img.size[1], img.size[0], img.channels)
    h, w = px.shape[:2]
    out = []
    for u, v in zip(us, vs):
        x = min(w - 1, max(0, int(u * (w - 1))))
        y = min(h - 1, max(0, int((1.0 - v) * (h - 1))))
        rgba = px[y, x]
        r, g, b = float(rgba[0]), float(rgba[1]), float(rgba[2])
        mx, mn = max(r, g, b), min(r, g, b)
        v_ = mx
        s_ = 0.0 if mx <= 0 else (mx - mn) / mx
        rojo = (r > 0.35 and r > 1.6 * g and r > 1.6 * b)
        out.append((v_, s_, rojo))
    return np.array(out)


def face_uvs(ob):
    """UVs por cara del ob (media de las loops) + centroides en mundo."""
    me = ob.data
    uv_l = me.uv_layers.active
    mw = ob.matrix_world
    cents, uvs = [], []
    for poly in me.polygons:
        cents.append(np.array(mw @ me.vertices[poly.vertices[0]].co))
        if uv_l is not None:
            us = [uv_l.data[li].uv for li in poly.loop_indices]
            uvs.append((sum(u for u, _ in us) / len(us),
                        sum(v for _, v in us) / len(us)))
        else:
            uvs.append((0.5, 0.5))
    return np.array(cents), np.array(uvs)


def probe_end_brightness(meshes, y_lo, y_hi, img_cache):
    """Media de brillo y fraccion de pixeles-rojo en la banda y dada.
    Materiales sin imagen: usa su baseColorFactor como muestra."""
    vs, ss, rs = [], [], []
    for ob in meshes:
        for mi, mat in enumerate(ob.data.materials):
            if mat is None:
                continue
            nm = (mat.name or "").lower()
            if "wheel" in nm or "tire" in nm or "tyre" in nm or "glass" in nm:
                continue
            img = mat_image(mat)
            cents, uvs = face_uvs(ob)
            if len(cents) == 0:
                continue
            sel = (cents[:, 1] >= y_lo) & (cents[:, 1] <= y_hi)
            if not sel.any():
                continue
            if img is not None:
                s = sample_pixels(img, uvs[sel, 0], uvs[sel, 1])
                if s is None:
                    continue
            else:
                rgba = None
                if mat.use_nodes:
                    for n in mat.node_tree.nodes:
                        if n.type == "BSDF_PRINCIPLED":
                            rgba = n.inputs["Base Color"].default_value
                            break
                if rgba is None:
                    continue
                r, g, b = float(rgba[0]), float(rgba[1]), float(rgba[2])
                mx, mn = max(r, g, b), min(r, g, b)
                v_ = mx
                s_ = 0.0 if mx <= 0 else (mx - mn) / mx
                rojo = (r > 0.35 and r > 1.6 * g and r > 1.6 * b)
                s = np.array([[v_, s_, rojo]] * int(sel.sum()))
            vs.append(s[:, 0])
            ss.append(s[:, 1])
            rs.append(s[:, 2])
    if not vs:
        return None
    v = np.concatenate(vs)
    r = np.concatenate(rs)
    return {
        "brillo_medio": float(v.mean()) if len(v) else 0.0,
        "frac_brillante": float((v > 0.65).mean()) if len(v) else 0.0,
        "frac_rojo": float(r.mean()) if len(r) else 0.0,
        "caras": int(len(v)),
    }


def auto_yaw(meshes, ext, ymin):
    """Sonda de extremos: el morro tiene luces brillantes poco saturadas;
    la cola, pilotos rojos. Devuelve (yaw_deg, motivo)."""
    L = ext[1]
    a = probe_end_brightness(meshes, ymin + 0.86 * L, ymin + L, {})
    b = probe_end_brightness(meshes, ymin, ymin + 0.14 * L, {})
    if a is None or b is None or a["caras"] < 8 or b["caras"] < 8:
        return 0, "yaw_incierto:sonda_vacia"
    score_a = a["frac_brillante"] - 0.5 * a["frac_rojo"]
    score_b = b["frac_brillante"] - 0.5 * b["frac_rojo"]
    if abs(score_a - score_b) < 0.02:
        if a["frac_rojo"] > b["frac_rojo"] + 0.02:
            return 180, "rojos_en_%s" % ("+Y" if False else "-Y")
        return 0, "yaw_incierto:empate"
    return (0, "brillantes_en_+Y") if score_a > score_b else (180, "brillantes_en_-Y")


def classify_materials(meshes, body_fallback_size):
    """Renombra materiales al contrato por reglas de nombre; devuelve mapa."""
    ren = {}
    for ob in meshes:
        for mi, mat in enumerate(ob.data.materials):
            if mat is None:
                continue
            low = (mat.name or "").lower()
            target = None
            for sub, tgt, _ in RULES_GENERICAS:
                if sub in low:
                    target = tgt
                    break
            if target is None:
                target = "mat_%s" % mi  # provisional; sonda de color decide
            ren[id(mat)] = target
    # renombrar una vez (identidad, no nombre: materiales compartidos)
    for ob in meshes:
        for mi, mat in enumerate(ob.data.materials):
            if mat is None:
                continue
            tgt = ren.get(id(mat))
            if tgt and not mat.name.startswith(tgt):
                mat.name = "%s__%s" % (tgt, mat.name)
    return ren


def classify_provisional_by_color(meshes):
    """Materiales provisionales mat_N: decide por sonda de color del albedo
    o del baseColorFactor (cuerpo = lo mas grande y saturado; resto detalle)."""
    for ob in meshes:
        for mi, mat in enumerate(ob.data.materials):
            if mat is None or not mat.name.startswith("mat_"):
                continue
            img = mat_image(mat)
            vmean, sat, rojo = 0.5, 0.0, False
            if img is not None and img.size[0] > 2:
                s = sample_pixels(img, np.linspace(0.1, 0.9, 25),
                                  np.linspace(0.1, 0.9, 25))
                if s is not None:
                    vmean, sat = float(s[:, 0].mean()), float(s[:, 1].mean())
                    rojo = bool(s[:, 2].mean() > 0.2)
            if rojo and sat > 0.4 and mat.name.startswith("mat_"):
                # podria ser piloto: solo si la malla vive en el extremo
                cents, _ = face_uvs(ob)
                pass
            if sat > 0.30 and vmean > 0.25:
                mat.name = "carpaint_body__%s" % mat.name
            elif vmean < 0.16:
                mat.name = "exterior_detail__%s" % mat.name
            else:
                mat.name = "exterior_trim__%s" % mat.name


def wheels_already_separate(meshes):
    return [ob for ob in meshes
            if any(k in (ob.name or "").lower()
                   for k in ("wheel", "tyre", "tire", "rin", "llanta"))]


def split_lr_wheels(meshes, ext):
    """Ruedas nombradas que cubren los DOS lados en una sola malla por eje
    (hcr2: rally_tire_f/r): el motor (ModelSplitWheels) exige |cx| >= 0.35
    * half.x y las rechaza -> wheelCount=0. Cortar por el plano x=0 en dos
    objetos con UVs y material, antes de la deteccion de ruedas."""
    import bmesh
    half_w = 0.5 * float(ext[0])
    out = []
    changed = False
    for ob in list(meshes):
        low = (ob.name or "").lower()
        v = cp.world_verts(ob)
        vmin, vmax = v.min(0), v.max(0)
        ex = vmax - vmin
        candidato = any(k in low for k in ("wheel", "tyre", "tire", "rin",
                                           "llanta"))
        if not candidato:
            # geometrico: par de ruedas izq+der fusionado en una malla por
            # eje, sin nombre de rueda. Frame de escena: x ancho, y largo,
            # z alto. Cubre casi todo el ancho, corto en longitud, alto de
            # rueda.
            if not (ex[0] > 0.8 * ext[0] and ex[1] < 0.30 * ext[1]
                    and 0.20 * ext[2] <= ex[2] <= 0.6 * ext[2]):
                out.append(ob)
                continue
        if not (vmin[0] < -0.05 * half_w
                and vmax[0] > 0.05 * half_w
                and ex[0] > 0.5 * half_w):
            out.append(ob)
            continue
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        uv = bm.loops.layers.uv.active
        sides = ([], [])
        for f in bm.faces:
            cx = sum(vert.co.x for vert in f.verts) / len(f.verts)
            sides[0 if cx < 0.0 else 1].append(f)
        if not sides[0] or not sides[1]:
            bm.free()
            out.append(ob)
            continue
        for idx, faces in enumerate(sides):
            bm2 = bmesh.new()
            vmap = {}
            uv2 = None
            for f in faces:
                try:
                    nf = bm2.faces.new([vmap.setdefault(vtx, bm2.verts.new(vtx.co))
                                        for vtx in f.verts])
                except ValueError:
                    continue
                nf.material_index = f.material_index
                if uv:
                    if uv2 is None:
                        uv2 = bm2.loops.layers.uv.new("UVMap")
                    for lo, nlo in zip(f.loops, nf.loops):
                        nlo[uv2].uv = lo[uv].uv
            nm = bpy.data.meshes.new("%s_%s" % ("wheel_lr_" + ob.name
                                                if not candidato else ob.name,
                                                "L" if idx == 0 else "R"))
            bm2.to_mesh(nm)
            bm2.free()
            for m in ob.data.materials:
                nm.materials.append(m)
            nobj = bpy.data.objects.new(nm.name, nm)
            bpy.context.scene.collection.objects.link(nobj)
            out.append(nobj)
        bm.free()
        changed = True
    if changed:
        log("ruedas L/R fusionadas separadas por el plano x=0")
    return out


def split_dual_axles(meshes, ext):
    """Pares del+tras de UN lado fusionados en una malla (prelude97:
    Cylinder_Material con ext y ~ 0.38*len, caso r33gtr95). Se parte por
    el plano y=mitad en dos mallas nombradas wheel_dual_* para que entren
    en la deteccion de ruedas separadas. Frame de escena: x ancho,
    y longitud, z alto."""
    import bmesh
    out = []
    changed = False
    for ob in list(meshes):
        v = cp.world_verts(ob)
        vmin, vmax = v.min(0), v.max(0)
        ex = vmax - vmin
        if not (0.25 * ext[1] <= ex[1] <= 0.60 * ext[1]
                and ex[0] <= 0.35 * ext[0]
                and 0.20 * ext[2] <= ex[2] <= 0.65 * ext[2]):
            out.append(ob)
            continue
        mid = 0.5 * (vmin[1] + vmax[1])
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        uv = bm.loops.layers.uv.active
        sides = ([], [])
        for f in bm.faces:
            cy = sum(vert.co.y for vert in f.verts) / len(f.verts)
            sides[0 if cy < mid else 1].append(f)
        if not sides[0] or not sides[1]:
            bm.free()
            out.append(ob)
            continue
        for idx, faces in enumerate(sides):
            bm2 = bmesh.new()
            vmap = {}
            uv2 = None
            for f in faces:
                try:
                    nf = bm2.faces.new([vmap.setdefault(vtx, bm2.verts.new(vtx.co))
                                        for vtx in f.verts])
                except ValueError:
                    continue
                nf.material_index = f.material_index
                if uv:
                    if uv2 is None:
                        uv2 = bm2.loops.layers.uv.new("UVMap")
                    for lo, nlo in zip(f.loops, nf.loops):
                        nlo[uv2].uv = lo[uv].uv
            nm = bpy.data.meshes.new("wheel_dual_%s_%s"
                                     % (ob.name[:20], "F" if idx == 0
                                        else "R"))
            bm2.to_mesh(nm)
            bm2.free()
            for m in ob.data.materials:
                nm.materials.append(m)
            nobj = bpy.data.objects.new(nm.name, nm)
            bpy.context.scene.collection.objects.link(nobj)
            out.append(nobj)
        bm.free()
        changed = True
    if changed:
        log("pares del+tras por lado separados por el plano y=mitad")
    return out


def cluster_wheels(ob, ext, ymin):
    """Clusters de rueda fusionadas: banda baja, 4 cuadrantes, radio
    estimado del propio cluster. Devuelve (cuts, r_cut, half_w) o None."""
    v = cp.world_verts(ob)
    hgt = v[:, 2].max() - v[:, 2].min()
    zmin = v[:, 2].min()
    band = v[(v[:, 2] < zmin + 0.40 * hgt)]
    if len(band) < 400:
        return None
    cuts = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            c = band[(band[:, 0] * sx > 0) & (band[:, 1] * sy > 0)]
            if len(c) < 60:
                return None
            cx, cy = float(np.median(c[:, 0])), float(np.median(c[:, 1]))
            near = band[(np.abs(band[:, 0] - cx) < 0.30)
                        & (np.abs(band[:, 1] - cy) < 0.45)]
            if len(near) < 40:
                return None
            r = 0.5 * max(near[:, 1].max() - near[:, 1].min(),
                          near[:, 2].max() - near[:, 2].min())
            if r < 0.05 * ext[1] or r > 0.28 * ext[1]:
                return None
            cz = float(np.median(near[:, 2]))
            cuts.append((sx, sy, cx, cy, cz, float(r)))
    if len(cuts) != 4:
        return None
    return cuts


def count_faces_in_cylinders(ob, cuts, r_cut, half_w):
    """Numero de caras totalmente dentro de cada cilindro de corte
    (simulacion seca, sin mutar la malla)."""
    me = ob.data
    vv = np.array([vt.co[:] for vt in me.vertices])
    ctr = (vv.min(0) + vv.max(0)) / 2
    counts = [0, 0, 0, 0]
    for poly in me.polygons:
        vs = vv[list(poly.vertices)] - ctr
        for i, (sx, sy, wx, wy, wz, _r) in enumerate(cuts):
            d = np.sqrt((vs[:, 1] - wy) ** 2 + (vs[:, 2] - wz) ** 2)
            if (np.abs(vs[:, 0] - wx) < half_w).all() and (d < r_cut).all():
                counts[i] += 1
                break
    return counts


def best_wheel_params(ob, cuts):
    """Elige (r_cut, half_w) maximizando el minimo de caras por cluster."""
    best = None
    for rs in (0.90, 1.00, 1.10):
        for hw_frac in (0.35, 0.50, 0.65):
            r_cut = rs * max(c[5] for c in cuts)
            half_w = hw_frac * r_cut
            counts = count_faces_in_cylinders(ob, cuts, r_cut, half_w)
            m = min(counts)
            if best is None or m > best[0]:
                best = (m, r_cut, half_w, counts)
    return best


def zone_from_faces(meshes, sel_fn, exclude_substrs=("wheel", "tire", "tyre",
                                                    "glass", "window")):
    """Centroide + normal media de las caras que cumplen sel_fn(ob, cents)."""
    pts, nrm = [], []
    for ob in meshes:
        low = (ob.name or "").lower()
        if any(s in low for s in exclude_substrs):
            continue
        for mat in ob.data.materials:
            if mat is None:
                continue
            ml = (mat.name or "").lower()
            if any(s in ml for s in exclude_substrs):
                break
        cents, _ = face_uvs(ob)
        if len(cents) == 0:
            continue
        me = ob.data
        mw = ob.matrix_world
        for poly in me.polygons:
            n = np.array((mw.to_3x3() @ poly.normal))
            if np.linalg.norm(n) > 0:
                n = n / np.linalg.norm(n)
            pts.append(np.array(mw @ me.vertices[poly.vertices[0]].co))
            nrm.append(n)
    pts = np.array(pts)
    nrm = np.array(nrm)
    if len(pts) == 0:
        return None
    sel = sel_fn(pts, nrm)
    if not sel.any():
        return None
    c = pts[sel].mean(0)
    n = nrm[sel].mean(0)
    nl = float(np.linalg.norm(n))
    n = n / nl if nl > 1e-6 else np.array([0.0, 0.0, 1.0])
    return {"centroide": [round(float(x), 4) for x in c],
            "normal": [round(float(x), 3) for x in n],
            "caras": int(sel.sum())}


def build_anclajes(meshes, ext, ymin, wheels_info, wing_ob):
    """Esquema APROBADO: centroide del borde de corte + normal + ejes
    locales; posiciones en metros (origen: centro X/Y, suelo z=0) y
    fracciones normalizadas a la longitud del coche."""
    L = float(ext[1])
    W = float(ext[0])
    H = float(ext[2])
    zmin = min(cp.world_verts(ob)[:, 2].min() for ob in meshes)
    zonas = {}

    def norm(p):
        return [round(p[0] / W, 4), round(p[1] / L, 4),
                round((p[2] - zmin) / L, 4)]

    if wheels_info:
        cuts = wheels_info[0]
        nombres = {(-1, 1): "rueda_FL", (1, 1): "rueda_FR",
                   (-1, -1): "rueda_RL", (1, -1): "rueda_RR"}
        for (sx, sy, cx, cy, cz, r) in cuts:
            z = zonas[nombres[(sx, sy)]] = {
                "centroide": [round(cx, 4), round(cy, 4), round(cz - zmin, 4)],
                "normal": [1.0 * sx, 0.0, 0.0],
                "eje_giro": [0.0, 1.0, 0.0],
                "radio": round(r, 4),
                "frac": norm((cx, cy, cz)),
            }
    else:
        # ruedas ya separadas: centroide y radio reales desde las mallas
        # de rueda (antes quedaba centroide None y el motor caia al
        # fallback bbox: rines invisibles en nsx86g)
        grupos = {}
        for ob in meshes:
            low = (ob.name or "").lower()
            if not any(k in low for k in ("wheel", "tyre", "tire", "rin",
                                          "llanta")):
                continue
            v = cp.world_verts(ob)
            if len(v) == 0:
                continue
            c = v.mean(0)
            key = (0 if abs(c[0]) < 0.05 * W else (1 if c[0] > 0 else -1),
                   1 if c[1] > 0 else -1)
            grupos.setdefault(key, []).append(v)
        nombres = {(-1, 1): "rueda_FL", (1, 1): "rueda_FR",
                   (-1, -1): "rueda_RL", (1, -1): "rueda_RR"}
        for nom, sx in (("rueda_FL", -1), ("rueda_FR", 1),
                        ("rueda_RL", -1), ("rueda_RR", 1)):
            vs = grupos.get((sx, 1 if nom[6] == "F" else -1))
            if not vs:
                z = zonas[nom] = {
                    "centroide": None, "normal": [sx, 0.0, 0.0],
                    "eje_giro": [0.0, 1.0, 0.0], "sin_corte": True,
                }
                continue
            v = np.vstack(vs)
            c = v.mean(0)
            r = float(np.sqrt((v[:, 1] - c[1]) ** 2
                              + (v[:, 2] - c[2]) ** 2).max())
            z = zonas[nom] = {
                "centroide": [round(float(c[0]), 4), round(float(c[1]), 4),
                              round(float(c[2] - zmin), 4)],
                "normal": [1.0 * sx, 0.0, 0.0],
                "eje_giro": [0.0, 1.0, 0.0],
                "radio": round(r, 4),
                "frac": norm((c[0], c[1], c[2])),
                "sin_corte": True,
            }

    capo = zone_from_faces(
        meshes, lambda p, n: (p[:, 1] > ymin + 0.55 * L)
        & (p[:, 2] > zmin + 0.55 * H) & (n[:, 2] > 0.55))
    if capo:
        capo["frac"] = norm(capo["centroide"])
        capo["normal"] = [0.0, 0.0, 1.0]
        zonas["capo"] = capo

    bf = zone_from_faces(
        meshes, lambda p, n: (p[:, 1] > ymin + 0.93 * L)
        & (p[:, 2] < zmin + 0.55 * H) & (p[:, 2] > zmin + 0.10 * H)
        & (n[:, 1] > 0.55))
    if bf:
        c = bf["centroide"]
        bf["normal"] = [0.0, 1.0, 0.0]
        bf["frac"] = norm(c)
        bf["anclajes_extra"] = [
            {"rol": "esquina_izq", "centroide": [round(c[0] - 0.36 * W, 4),
                                                 round(c[1], 4), round(c[2], 4)],
             "frac": norm((c[0] - 0.36 * W, c[1], c[2]))},
            {"rol": "esquina_der", "centroide": [round(c[0] + 0.36 * W, 4),
                                                 round(c[1], 4), round(c[2], 4)],
             "frac": norm((c[0] + 0.36 * W, c[1], c[2]))},
            {"rol": "centro", "centroide": [round(c[0], 4), round(c[1], 4),
                                            round(c[2], 4)],
             "frac": norm(c)},
        ]
        zonas["bumper_front"] = bf

    br = zone_from_faces(
        meshes, lambda p, n: (p[:, 1] < ymin + 0.07 * L)
        & (p[:, 2] < zmin + 0.55 * H) & (p[:, 2] > zmin + 0.10 * H)
        & (n[:, 1] < -0.55))
    if br:
        c = br["centroide"]
        br["normal"] = [0.0, -1.0, 0.0]
        br["frac"] = norm(c)
        br["anclajes_extra"] = [
            {"rol": "esquina_izq", "centroide": [round(c[0] - 0.36 * W, 4),
                                                 round(c[1], 4), round(c[2], 4)],
             "frac": norm((c[0] - 0.36 * W, c[1], c[2]))},
            {"rol": "esquina_der", "centroide": [round(c[0] + 0.36 * W, 4),
                                                 round(c[1], 4), round(c[2], 4)],
             "frac": norm((c[0] + 0.36 * W, c[1], c[2]))},
            {"rol": "centro", "centroide": [round(c[0], 4), round(c[1], 4),
                                            round(c[2], 4)],
             "frac": norm(c)},
        ]
        zonas["bumper_rear"] = br

    if wing_ob is not None:
        v = cp.world_verts(wing_ob)
        c = (v.min(0) + v.max(0)) / 2
        zonas["aleron"] = {
            "centroide": [round(float(c[0]), 4), round(float(c[1]), 4),
                          round(float(c[2] - zmin), 4)],
            "normal": [0.0, -1.0, 0.0],
            "frac": norm(c),
            "bbox": [round(float(x), 4) for x in
                     list(v.min(0)) + list(v.max(0))],
        }
    return zonas


def _alpha_opaque_frac(img):
    """Fraccion de pixeles opacos: los PNG del autor traen alfa con ruido
    (un solo pixel 249 hacia ariba tiraba la conversion entera)."""
    if img.channels < 4:
        return 1.0
    px = np.empty(len(img.pixels), dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(-1, img.channels)
    return float((px[:, 3] > 0.98).mean())


def resize_textures(meshes, max_dim=1024):
    saved = 0
    seen = set()
    for ob in meshes:
        for mat in ob.data.materials:
            if mat is None or id(mat) in seen or not mat.use_nodes:
                continue
            seen.add(id(mat))
            for n in mat.node_tree.nodes:
                if n.type == "TEX_IMAGE" and n.image is not None:
                    img = n.image
                    if max(img.size[0], img.size[1]) > max_dim:
                        k = max_dim / max(img.size[0], img.size[1])
                        img.scale(int(img.size[0] * k), int(img.size[1] * k))
                        saved += 1
    return saved


def jpegize_opaque(meshes, max_kb=400):
    """Las texturas fotograficas del autor reexportadas como PNG pesan ~1 MB
    por 1024px (QUEJAS: peso de assets). Si el alfa no se usa (alfa minima
    ~opaca), reempaquetar como JPEG: el exportador glTF respeta file_format."""
    converted = 0
    seen = set()
    for ob in meshes:
        for mat in ob.data.materials:
            if mat is None or id(mat) in seen or not mat.use_nodes:
                continue
            seen.add(id(mat))
            for n in mat.node_tree.nodes:
                if n.type != "TEX_IMAGE" or n.image is None:
                    continue
                img = n.image
                if id(img) in seen:
                    continue
                seen.add(id(img))
                w, h = img.size
                if w == 0 or h == 0 or len(img.pixels) == 0:
                    continue
                if _alpha_opaque_frac(img) < 0.999:
                    continue
                rgb = bpy.data.images.new(img.name + "_jpg", w, h, alpha=True)
                px = np.empty(len(img.pixels), dtype=np.float32)
                img.pixels.foreach_get(px)
                px = px.reshape(-1, img.channels)[:, :3]
                out = np.ones((w * h, 4), dtype=np.float32)
                out[:, :3] = px
                rgb.pixels.foreach_set(out.reshape(-1))
                rgb.colorspace_settings.name = img.colorspace_settings.name
                rgb.file_format = "JPEG"
                rgb.pack()
                n.image = rgb
                if img.users == 0:
                    bpy.data.images.remove(img)
                converted += 1
    return converted


def drop_junk_outliers(meshes):
    """Primitivos de plantilla del autor (Cube/Icosphere 2x2x2 con <=150
    tris) que agrandan la caja union y corrompen el origen de oriented_frame
    (evorally: altura 3.3 m con plano, suelo mal centrado, ruedas fuera del
    umbral cy del motor). Solo nombres de primitivos 3D; los Plane* pueden
    ser cristales y se conservan."""
    junk = ("cube", "icosphere", "sphere", "box", "cubo", "esfera")
    dropped = []
    changed = True
    while changed:
        changed = False
        allv = np.vstack([cp.world_verts(ob) for ob in meshes])
        ext = allv.max(0) - allv.min(0)
        for ob in list(meshes):
            low = "".join(ch for ch in (ob.name or "").lower()
                          if ch.isalpha())
            if not any(j in low for j in junk):
                continue
            if len(ob.data.polygons) > 150:
                continue
            v = cp.world_verts(ob)
            e = v.max(0) - v.min(0)
            shrink = [(ext[i] - e[i]) / max(float(ext[i]), 1e-6)
                      for i in range(3)]
            if max(shrink) < 0.25:
                continue
            meshes.remove(ob)
            dropped.append(ob.name)
            changed = True
            break
    if dropped:
        log("basura descartada: %s" % dropped)
    return meshes


def main():
    argv = sys.argv[sys.argv.index("--") + 1:]
    src = argv[0]
    out = argv[1]
    cid = argv[2]
    args = {"len": 4.4, "tris": 9000, "yaw": "auto", "informe": "",
            "texmax": 1024}
    i = 3
    while i < len(argv):
        if argv[i] == "--len":
            args["len"] = float(argv[i + 1]); i += 2
        elif argv[i] == "--tris":
            args["tris"] = int(argv[i + 1]); i += 2
        elif argv[i] == "--yaw":
            args["yaw"] = argv[i + 1]; i += 2
        elif argv[i] == "--informe":
            args["informe"] = argv[i + 1]; i += 2
        elif argv[i] == "--texmax":
            args["texmax"] = int(argv[i + 1]); i += 2
        else:
            i += 1

    tris_antes = 0
    meshes = cp.import_glb(src)
    for ob in meshes:
        tris_antes += sum(len(p.vertices) - 2 for p in ob.data.polygons)
    cp.bake_world_transform(meshes)
    meshes = drop_junk_outliers(meshes)

    allv = np.vstack([cp.world_verts(ob) for ob in meshes])
    ext = allv.max(0) - allv.min(0)
    ymin = float(allv[:, 1].min())

    if ext[0] > ext[1]:
        log("longitud en X (%.2f vs %.2f): giro 90 base" % (ext[0], ext[1]))
        th = math.radians(90.0)
        R = Matrix.Rotation(th, 4, "Z")
        for ob in meshes:
            ob.data.transform(R)
        allv = np.vstack([cp.world_verts(ob) for ob in meshes])
        ext = allv.max(0) - allv.min(0)
        ymin = float(allv[:, 1].min())

    if args["yaw"] == "auto":
        yaw, motivo = auto_yaw(meshes, ext, ymin)
    else:
        yaw, motivo = int(args["yaw"]), "fijado_por_parametro"
    log("yaw=%d (%s)" % (yaw, motivo))

    cp.oriented_frame(meshes, yaw, args["len"])
    allv = np.vstack([cp.world_verts(ob) for ob in meshes])
    ext = allv.max(0) - allv.min(0)
    ymin = float(allv[:, 1].min())

    # --- ruedas
    meshes = split_lr_wheels(meshes, ext)
    meshes = split_dual_axles(meshes, ext)
    wheels_info = None
    cut_wheel_obs = []
    sep = wheels_already_separate(meshes)
    if sep:
        log("ruedas ya separadas: %d mallas" % len(sep))
    else:
        cuerpos = sorted(meshes, key=lambda o: -len(o.data.polygons))
        for ob in cuerpos[:2]:
            cuts = cluster_wheels(ob, ext, ymin)
            if not cuts:
                continue
            m, r_cut, half_w, counts = best_wheel_params(ob, cuts)
            if m < 24:
                # stagea00: ruedas low-poly reales de ~33 caras por cluster;
                # el umbral 40 las rechazaba y el coche perdia ruedas motor
                log("cluster debil %s: sin corte" % (counts,))
                continue
            nuevos = cp.split_wheels(ob, [(c[0], c[1], c[2], c[3], c[4])
                                          for c in cuts],
                                     r_cut, half_w, "carpaint_body")
            cp.assign_wheel_materials(ob)
            wheels_info = (cuts, r_cut, half_w)
            cut_wheel_obs = list(nuevos)
            meshes = [mm for mm in meshes if mm is not ob] + nuevos + [ob]
            log("corte de ruedas: %d piezas r=%.3f hw=%.3f" %
                (len(nuevos), r_cut, half_w))
            break
        if wheels_info is None:
            log("AVISO: ruedas fusionadas sin cluster util; quedan en el body")

    # --- materiales (color original; sin recolor)
    classify_materials(meshes, 0)
    classify_provisional_by_color(meshes)
    cp.strip_pbr(meshes)

    # --- presupuesto (decimado real): reparto proporcional solo en las
    # mallas de carroceria; las ruedas quedan intactas (radio y llanta
    # exactos para tuning). Si aun asi se pasa, tambien se deciman.
    budget = args["tris"]
    wheel_obs = set(sep) if sep else set()
    if not sep and wheels_info is not None:
        wheel_obs = set(cut_wheel_obs)
    total = sum(len(ob.data.polygons) for ob in meshes)
    total_body = sum(len(ob.data.polygons) for ob in meshes
                     if ob not in wheel_obs)
    if total_body > budget:
        plan = {ob.name: budget / float(total_body) for ob in meshes
                if ob not in wheel_obs and len(ob.data.polygons) > 0}
        cp.decimate(meshes, plan, budget=budget)
    total2 = sum(len(ob.data.polygons) for ob in meshes)
    if total2 > budget:
        plan2 = {ob.name: budget / float(total2) for ob in meshes
                 if len(ob.data.polygons) > 0}
        cp.decimate(meshes, plan2, budget=budget)
    resize_textures(meshes, 1024)

    tris_despues = 0
    for ob in meshes:
        tris_despues += sum(len(p.vertices) - 2 for p in ob.data.polygons)

    # --- texturas: limite de dimension antes de exportar (regla de peso:
    # coherencia peso/calidad, hardware objetivo Celeron 847)
    tex_saved = resize_textures(meshes, max_dim=args["texmax"])
    jpg_n = jpegize_opaque(meshes)
    if tex_saved:
        log("texturas reducidas: %d (max_dim=%d)" % (tex_saved, args["texmax"]))
    if jpg_n:
        log("texturas opacas a JPEG: %d" % jpg_n)

    # --- export
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    cp.export(meshes, out)
    cp.strip_blend(out, [m.name for m in bpy.data.materials])
    # alfa parcial (1..254) en texturas RGBA: binarizar con cutoff 0.5
    # post-export (leccion Hito 6 / sonda CI glb_alfa_scan)
    try:
        import subprocess
        binz = os.path.join(os.path.dirname(os.path.dirname(
            os.path.dirname(os.path.abspath(__file__)))),
            "tools", "glb_alpha_binarize.py")
        r = subprocess.run(["python3", binz, out, out],
                           capture_output=True, text=True, timeout=120)
        if r.returncode == 0 and "0 imagenes" not in r.stdout:
            log("alfa binarizado: %s" % r.stdout.strip().splitlines()[-1][:80])
        elif r.returncode != 0:
            log("AVISO: binarizado alfa fallo: %s" % r.stderr.strip()[:80])
    except Exception as e:
        log("AVISO: binarizado alfa no disponible: %s" % e)
    peso = os.path.getsize(out)

    # --- anclajes
    wing_ob = None
    for ob in meshes:
        low = (ob.name or "").lower()
        if "spoiler" in low or "wing" in low or "aleron" in low:
            wing_ob = ob
            break
    zonas = build_anclajes(meshes, ext, ymin, wheels_info, wing_ob)
    ancl = {
        "id": cid,
        "dimensiones": {"len": round(float(ext[1]), 3),
                        "wid": round(float(ext[0]), 3),
                        "hgt": round(float(ext[2]), 3)},
        "convencion": "morro +Y, arriba +Z, derecha +X; origen centro X/Y, "
                      "suelo z=0; frac = [x/wid, y/len, z_suelo/len]",
        "zonas": zonas,
    }
    # el id de juego = nombre del GLB de salida (sin extension): el motor
    # busca cars/<basename>/anclajes.json a partir de la ruta del modelo
    game_id = os.path.splitext(os.path.basename(out))[0]
    adir = os.path.join(os.path.dirname(os.path.dirname(
        os.path.dirname(os.path.abspath(__file__)))), "cars", game_id)
    os.makedirs(adir, exist_ok=True)
    with open(os.path.join(adir, "anclajes.json"), "w") as f:
        json.dump(ancl, f, indent=1, ensure_ascii=False)

    informe = {
        "id": cid,
        "tris_antes": tris_antes,
        "tris_despues": tris_despues,
        "yaw": yaw,
        "motivo_yaw": motivo,
        "ruedas_separadas": bool(sep) or bool(wheels_info),
        "ruedas_por_corte": bool(wheels_info),
        "peso_bytes": peso,
        "anclajes": sorted(zonas.keys()),
        "n_anclajes": len(zonas),
        "mallas": len(meshes),
    }
    print("INFORME " + json.dumps(informe))
    if args["informe"]:
        with open(args["informe"], "w") as f:
            json.dump(informe, f, indent=1)


main()
