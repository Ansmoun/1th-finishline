#!/usr/bin/env python3
"""Pipeline de coches del hito 1 (R34 GT-R y AE86 Trueno, Lexyc16).

Del GLB crudo de Sketchfab al GLB final del juego:
  1. import + bake de transforms (jerarquia Sketchfab -> espacio mundo)
  2. orientacion: morro +Y en Blender (glTF -Z, convencion del motor),
     escala a longitud real, origen a 0.45*altura sobre el suelo
     (regla de ModelSplitWheels: centro de rueda por debajo de 0.1*half.y)
  3. corte de ruedas fusionadas en la carroceria (R34) por cluster
     geometrico, con materiales wheel/tire separados
  4. clasificacion de materiales por nombre (contrato de model.c:
     carpaint/glass/interior/wheel/tire/brake/light/exterior)
  5. recolor blanco selectivo de la carroceria (patron evo9: V/AO
     intactos) con bake de AO para que el tinte del motor tenga textura
  6. decimado de interior/carroceria hasta presupuesto de tris
  7. export GLB con texturas empaquetadas

Uso (bpy headless):
  LD_LIBRARY_PATH=... blender-python car_pipeline.py \
      SRC.glb OUT.glb preset [--report RUTA.json]
Presets: r34, ae86. Todo verificado por sondas numericas; el veredicto
estetico es del admin (laminas aparte con modular_render).
"""
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

# ---------------------------------------------------------------- presets

PRESETS = {
    # Nissan Skyline R34 GT-R — Lexyc16, uid ff8fb2251dfa4bb9979e7022c5a6666c
    # CC-BY. Cola en +Y al importar (pilotos rojos en Image_1): gira 180.
    "r34": {
        "yaw_deg": 180.0,
        "target_len": 4.60,
        "wheel_split": {
            "mesh": "Object_2",
            "low_z_frac": 0.45,      # banda baja para clusters
            "r_cut_frac": 0.0735,    # radio de corte / longitud del coche
            "half_w_frac": 0.036,
        },
        "decimate": {
            "Object_2": 0.75,        # carroceria (tras el corte)
            "Object_9": 0.50,
            "Object_11": 0.50,
            "Object_13": 0.50,
            "Object_14": 0.35,
            "Object_10": 0.60,
            "Object_12": 0.60,
        },
        "ao_bake": ["Object_2"],
        "mat_map": {
            "Object_2": ("carpaint_body", "white"),
            "Object_3": ("light_front_cover", None),
            "Object_4": ("light_tail", None),
            "Object_5": ("light_front", None),
            "Object_6": ("glass_windows", None),
            "Object_7": ("exterior_trim", None),
            "Object_8": ("exterior_detail", None),
            "Object_9": ("interior_shell", None),
            "Object_10": ("interior_panel", None),
            "Object_11": ("interior_dash", None),
            "Object_12": ("interior_top", None),
            "Object_13": ("interior_low", None),
            "Object_14": ("interior_seats", None),
            "Object_15": ("exterior_stripe", None),
            "Object_16": ("exterior_stripe_red", None),
        },
        "expect_tris": {"Object_2": 26320, "Object_14": 15744},
    },
    # Toyota Corolla AE86 Trueno — Lexyc16, uid fe02fba6302e450ea8424591493341ea
    # CC-BY. Morro en +Y al importar (pilotos rojos en -Y, sonda de UV).
    "ae86": {
        "yaw_deg": 0.0,
        "target_len": 4.20,
        "wheel_split": None,   # ruedas ya separadas por esquina
        "decimate": None,      # ~22k tris, bajo presupuesto
        "ao_bake": ["Object_4", "Object_5"],
        "mat_map": {
            "Object_4": ("carpaint_body_white", "white_keep_v"),
            "Object_5": ("carpaint_body", "white_keep_v"),
            "Object_6": ("light_front", None),
            "Object_7": ("light_tail", None),
            "Object_8": ("exterior_trim", None),
            "Object_9": ("glass_windows", None),
            "Object_10": ("exterior_detail", None),
            "Object_11": ("interior_shell", None),
            "Object_12": ("exterior_detail_rear", None),
            "Object_14": ("wheel_rim", None),
            "Object_15": ("tire", None),
            "Object_16": ("brake", None),
            "Object_18": ("wheel_rim", None),
            "Object_19": ("tire", None),
            "Object_20": ("brake", None),
            "Object_22": ("wheel_rim", None),
            "Object_23": ("tire", None),
            "Object_24": ("brake", None),
            "Object_26": ("wheel_rim", None),
            "Object_27": ("tire", None),
            "Object_28": ("brake", None),
            "Object_30": ("exterior_plate", None),
            "Object_31": ("exterior_plate_bg", None),
            "Object_33": ("exterior_plate", None),
            "Object_34": ("exterior_plate_bg", None),
            "Object_36": ("carpaint_body", None),  # comparte mat con Object_5
            "Object_38": ("carpaint_body_white", "white_pure"),  # vinilo tofu fuera
            "Object_39": ("exterior_mirror", None),
        },
        "expect_tris": {"Object_5": 4471, "Object_14": 2254},
    },
}

# ------------------------------------------------------------- utilidades


def log(*a):
    print("[pipeline]", *a, flush=True)


def import_glb(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [ob for ob in bpy.context.scene.objects if ob.type == "MESH"]
    log("import:", len(meshes), "meshes")
    return meshes


def bake_world_transform(meshes):
    """Aplica la jerarquia de empties: coordenadas de mundo, sin padres."""
    bpy.ops.object.select_all(action="DESELECT")
    for ob in meshes:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    for ob in meshes:
        mw = ob.matrix_world.copy()
        ob.parent = None
        ob.matrix_world = mw
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    log("transforms horneados")


def world_verts(ob, deps=None):
    mw = np.array(ob.matrix_world)
    return np.array([(mw @ np.array([*c, 1.0]))[:3]
                     for c in (vt.co for vt in ob.data.vertices)])


def oriented_frame(meshes, yaw_deg, target_len):
    """Gira yaw, reescala a longitud real, centra X/Y y baja el origen a
    0.45*altura sobre el suelo."""
    allv = np.vstack([world_verts(ob) for ob in meshes])
    if abs(yaw_deg) > 1e-6:
        th = math.radians(yaw_deg)
        R = np.array([[math.cos(th), -math.sin(th), 0],
                      [math.sin(th), math.cos(th), 0], [0, 0, 1]])
        for ob in meshes:
            ob.data.transform(Matrix(R.T))
        allv = allv @ R.T
    allv = np.vstack([world_verts(ob) for ob in meshes])
    ext = allv.max(0) - allv.min(0)
    axis = int(np.argmax(ext[:2]))
    log("eje de longitud: %s ext=%s" % ("XY"[axis], ext.round(3).tolist()))
    assert axis == 1, "la longitud debe quedar en Y tras el yaw del preset"
    s = target_len / ext[1]
    for ob in meshes:
        ob.data.transform(Matrix.Diagonal((s, s, s, 1)))
    allv = np.vstack([world_verts(ob) for ob in meshes])
    ctr = (allv.min(0) + allv.max(0)) / 2
    hgt = allv[:, 2].max() - allv[:, 2].min()
    off = Vector((-ctr[0], -ctr[1], allv[:, 2].min() - 0.45 * hgt))
    for ob in meshes:
        ob.data.transform(Matrix.Translation(off))
    ext = (allv.max(0) - allv.min(0)) * np.array([1, 1, 1])
    log("escala %.4f -> ext final %s" % (s, (ext * s).round(3).tolist()))
    return s


def detect_wheel_cut(ob, params, scale):
    """Clusters de rueda del mesh fusionado -> cajas de corte cilindricas."""
    v = world_verts(ob)
    ctr = (v.min(0) + v.max(0)) / 2
    vc = v - ctr
    zmin = vc[:, 2].min()
    low = vc[vc[:, 2] < zmin + params["low_z_frac"]]
    cuts = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            c = low[(low[:, 0] * sx > 0.05) & (low[:, 1] * sy > 0.05)]
            if len(c) < 200:
                continue
            cyc = np.median(c[:, 1])
            czc = np.median(c[:, 2])
            cuts.append((sx, sy, float(np.median(c[:, 0])), float(cyc), float(czc)))
    assert len(cuts) == 4, "esperaba 4 clusters de rueda, hay %d" % len(cuts)
    L = (v.max(0) - v.min(0))[1]
    r_cut = params["r_cut_frac"] * L
    half_w = params["half_w_frac"] * L
    log("cortes de rueda:", [(c[0], c[1], round(c[2], 3), round(c[3], 3)) for c in cuts],
        "r=%.3f hw=%.3f" % (r_cut, half_w))
    return cuts, r_cut, half_w


def split_wheels(ob, cuts, r_cut, half_w, body_mat_name):
    """Corta las ruedas del mesh: caras totalmente dentro del cilindro de
    cada cluster. Devuelve (objetos_nuevos, caras_restantes)."""
    me = ob.data
    n = len(me.polygons)
    v = np.array([c[:] for c in me.vertices])
    assign = np.full(n, -1, dtype=int)
    for idx, (sx, sy, wx, wy, wz) in enumerate(cuts):
        d = np.sqrt((v[:, 1] - wy) ** 2 + (v[:, 2] - wz) ** 2)
        inbox = (np.abs(v[:, 0] - wx) < half_w) & (d < r_cut)
        # cara dentro si todos sus vertices estan en la caja
        inside = np.array([inbox[list(p.vertices)].all() for p in me.polygons])
        assign[inside & (assign == -1)] = idx
    new_obs = []
    for idx in range(4):
        faces = [p for p, a in zip(me.polygons, assign) if a == idx]
        if not faces:
            continue
        nm = bpy.data.meshes.new("wheel_cut_%d" % idx)
        verts, uvs, tris = [], [], []
        mat_idx_map = {}
        remap = {}
        for p in faces:
            base = len(verts)
            for li in p.loop_indices:
                vi = me.loops[li].vertex_index
                if vi not in remap:
                    remap[vi] = len(verts)
                    verts.append(tuple(v[vi]))
                if me.uv_layers.active:
                    uvs.append(tuple(me.uv_layers.active.data[li].uv))
            for k in range(1, len(p.vertices) - 1):
                tris.append((remap[p.vertices[0]],
                             remap[p.vertices[k]],
                             remap[p.vertices[k + 1]]))
        nm.from_pydata(verts, [], tris)
        if uvs:
            uvl = nm.uv_layers.new(name="UVMap")
            flat = [uv for tri in tris for uv in (0, 0, 0)]
            # rellenar por loop en el mismo orden que tris
            k = 0
            for p in faces:
                lus = [tuple(me.uv_layers.active.data[li].uv)
                       for li in p.loop_indices] if me.uv_layers.active else None
                for t in range(1, len(p.vertices) - 1):
                    flat[k * 9 + 0:k * 9 + 9] = [
                        *lus[0], *lus[t], *lus[t + 1]]
                    k += 1
            for i, co in enumerate(flat):
                uvl.data[i].uv = co
        if me.materials and me.materials[0]:
            nm.materials.append(me.materials[0])
        nobj = bpy.data.objects.new("wheel_cut_%d" % idx, nm)
        bpy.context.scene.collection.objects.link(nobj)
        new_obs.append(nobj)
    # borrar caras cortadas del body
    kill = [p for p, a in zip(me.polygons, assign) if a != -1]
    with bpy.context.temp_override(object=ob):
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="DESELECT")
        bpy.ops.object.mode_set(mode="OBJECT")
        for p in kill:
            p.select = True
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.delete(type="FACE")
        bpy.ops.object.mode_set(mode="OBJECT")
    log("ruedas cortadas: %d piezas, body queda con %d caras"
        % (len(new_obs), len(me.polygons)))
    return new_obs


def vert_noself(nm):
    return nm


def make_mat(name, rgba=None):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    if rgba:
        bsdf.inputs["Base Color"].default_value = (*rgba, 1.0)
    return m


def apply_mat_map(meshes, mat_map):
    """Renombra materiales segun el preset; 'white' = color plano blanco
    con textura AO pegada despues; 'white_keep_v' = recolor de la textura
    hue->blanco conservando V; 'white_pure' = textura fuera y blanco pleno."""
    by_name = {ob.name: ob for ob in meshes}
    for oname, (newname, mode) in mat_map.items():
        ob = by_name.get(oname)
        if ob is None or not ob.data.materials:
            continue
        src = ob.data.materials[0]
        if src is None:
            continue
        dst = make_mat(newname)
        if mode == "white_keep_v" and src.use_nodes:
            bsdf = next(n for n in src.node_tree.nodes
                        if n.type == "BSDF_PRINCIPLED")
            img = None
            srcsock = bsdf.inputs["Base Color"]
            while srcsock.is_linked:
                nd = srcsock.links[0].from_node
                if nd.type == "TEX_IMAGE" and nd.image:
                    img = nd.image
                    break
                srcsock = nd.inputs["Color"] if "Color" in nd.inputs else nd.inputs[0]
            if img:
                recolor_white_keep_v(img)
        elif mode == "white_pure":
            # quitar textura (vinilo tofu) y dejar blanco pleno
            bsdf = next(n for n in dst.node_tree.nodes
                        if n.type == "BSDF_PRINCIPLED")
            for lk in list(bsdf.inputs["Base Color"].links):
                dst.node_tree.links.remove(lk)
            bsdf.inputs["Base Color"].default_value = (1, 1, 1, 1)
        ob.data.materials.clear()
        ob.data.materials.append(dst)
    # materiales de ruedas cortadas: separar rin/neumatico por radio
    for ob in meshes:
        if ob.name.startswith("wheel_cut_"):
            assign_wheel_materials(ob)


def recolor_white_keep_v(img):
    """Patron evo9 §5: hue con saturacion -> blanco conservando V."""
    px = np.array(img.pixels[:], dtype=np.float32).reshape(
        img.size[1], img.size[0], img.channels)
    rgb = px[..., :3]
    mx = rgb.max(2)
    mn = rgb.min(2)
    d = np.maximum(mx - mn, 1e-9)
    sat = (mx - mn) / np.maximum(mx, 1e-9)
    mask = (sat > 0.25) & (mx > 0.2)
    out = rgb.copy()
    out[mask] = mx[mask][..., None] * np.ones((mask.sum(), 3))
    # el canal alfa intacto
    if img.channels == 4:
        px[..., :3] = out
    else:
        px[..., :3] = out
    img.pixels[:] = px.ravel()
    img.pack()
    log("recolor blanco: %d/%d px tocados en %s" % (mask.sum(), mask.size, img.name))


def assign_wheel_materials(ob):
    """Rin (< 0.55 r) vs neumatico por distancia radial al eje X local."""
    me = ob.data
    v = np.array([c[:] for c in me.vertices])
    ax = v[:, 0].mean()
    plane = v[:, 1:].copy()
    ctr = (plane.min(0) + plane.max(0)) / 2
    d = np.sqrt(((plane - ctr) ** 2).sum(1))
    rmax = np.percentile(d, 95)
    rim = make_mat("wheel", (0.30, 0.31, 0.33))
    tire = make_mat("tire", (0.03, 0.03, 0.03))
    me.materials.clear()
    me.materials.append(rim)
    me.materials.append(tire)
    for p in me.polygons:
        dd = d[list(p.vertices)].mean()
        p.material_index = 0 if dd < 0.55 * rmax else 1
    log("wheel_cut: rin/neumatico por radio r95=%.3f" % rmax)


def ao_bake(meshes, names, res=1024):
    """Bake de AO en las mallas dadas; devuelve img -> mesh."""
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = False
    scene.render.bake.type = "AO"
    scene.render.bake.margin = 4
    out = {}
    for ob in meshes:
        if ob.name not in names:
            continue
        img = bpy.data.images.new("AO_%s" % ob.name, res, res, alpha=False)
        img.colorspace_settings.name = "Non-Color"
        node = ob.data.materials[0].node_tree.nodes.new("ShaderNodeTexImage")
        node.image = img
        ob.data.materials[0].node_tree.nodes.active = node
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.bake(type="AO")
        ao = np.array(img.pixels[:], dtype=np.float32).reshape(res, res, 4)
        ao = ao[..., :3]
        # blanco con AO en grises (patron evo9): nunca negro puro
        shaded = 0.55 + 0.45 * ao[..., :1]
        shaded = np.repeat(shaded, 3, axis=2)
        img.pixels[:] = np.dstack([shaded, np.ones((res, res, 1))]).ravel()
        img.pack()
        # conectar AO_ como albedo
        ntree = ob.data.materials[0].node_tree
        bsdf = next(n for n in ntree.nodes if n.type == "BSDF_PRINCIPLED")
        for lk in list(bsdf.inputs["Base Color"].links):
            ntree.links.remove(lk)
        ntree.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])
        node.image.colorspace_settings.name = "sRGB"
        out[ob.name] = img
        log("AO bake OK:", ob.name)
    return out


def decimate(meshes, plan, budget=40000):
    if not plan:
        return
    total = sum(len(p) for ob in meshes for p in [ob.data.polygons])
    for ob in meshes:
        ratio = plan.get(ob.name)
        if not ratio:
            continue
        mod = ob.modifiers.new("dec", "DECIMATE")
        mod.ratio = ratio
        mod.decimate_type = "COLLAPSE"
    bpy.ops.object.select_all(action="DESELECT")
    for ob in meshes:
        if plan.get(ob.name):
            ob.select_set(True)
            bpy.context.view_layer.objects.active = ob
    bpy.ops.object.modifier_apply(modifier="dec")
    total2 = sum(len(ob.data.polygons) for ob in meshes)
    log("decimado: %d -> %d caras" % (total, total2))
    return total2


def verify(meshes):
    allv = np.vstack([world_verts(ob) for ob in meshes])
    tris = sum(sum(max(0, len(p.vertices) - 2) for p in ob.data.polygons)
               for ob in meshes)
    print("VERIFY tris=%d ext=%s zmin=%.3f zmax=%.3f"
          % (tris, (allv.max(0) - allv.min(0)).round(3).tolist(),
             allv[:, 2].min(), allv[:, 2].max()))
    return tris


def export(meshes, out_path):
    bpy.ops.object.select_all(action="DESELECT")
    for ob in meshes:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.export_scene.gltf(
        filepath=out_path, use_selection=True, export_yup=True,
        export_format="GLB", export_animations=False,
        export_image_format="AUTO", export_materials="EXPORT",
        export_extras=False)
    log("export:", out_path, os.path.getsize(out_path), "bytes")


def main():
    argv = sys.argv[sys.argv.index("--") + 1:]
    src, out, preset = argv[0], argv[1], argv[2]
    P = PRESETS[preset]
    meshes = import_glb(src)
    for oname, tris in P.get("expect_tris", {}).items():
        ob = next((o for o in meshes if o.name == oname), None)
        assert ob is not None and len(ob.data.polygons) > 0
    bake_world_transform(meshes)
    oriented_frame(meshes, P["yaw_deg"], P["target_len"])
    if P.get("wheel_split"):
        body = next(o for o in meshes if o.name == P["wheel_split"]["mesh"])
        cuts, r_cut, half_w = detect_wheel_cut(body, P["wheel_split"], 1.0)
        wheels = split_wheels(body, cuts, r_cut, half_w, "carpaint_body")
        meshes = [o for o in meshes] + wheels
    apply_mat_map(meshes, P["mat_map"])
    ao_bake(meshes, P.get("ao_bake", []))
    decimate(meshes, P.get("decimate"))
    tris = verify(meshes)
    export(meshes, out)
    report = {
        "preset": preset, "src": os.path.basename(src),
        "out": os.path.basename(out), "tris": tris,
        "meshes": [{"name": ob.name, "tris": len(ob.data.polygons),
                    "mats": [m.name if m else None for m in ob.data.materials]}
                   for ob in meshes],
    }
    rp = None
    if "--report" in argv:
        rp = argv[argv.index("--report") + 1]
    if rp:
        with open(rp, "w") as f:
            json.dump(report, f, indent=1)
    log("REPORT", json.dumps(report)[:400])


main()
