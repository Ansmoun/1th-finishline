#!/usr/bin/env python3
"""Modularidad del evo9 v2 (feedback del admin, 16/20): NADA de geometria de
cubos. Todo sale de la textura original (Image_0 del body):

  1) RECOLOR SELECTIVO: naranja -> blanco en la textura (S->0.04, V se
     conserva para mantener sombras/AO). Los grises, negros y demas detalles
     de la textura NO se tocan. Las regiones UV de las luces quedan EXCLUIDAS
     del recolor (los pilotos pintados son naranja y deben seguir como el
     modelo original).
  2) LUCES POR TEXTURA: las zonas UV de faros/pilotos (determinadas por la
     posicion 3D de las caras del mesh, no a ojo) se rasterizan a una mascara
     luces_mask.png; en el render toon esa mascara modula la EMISION con el
     color de la propia textura -> las luces se ven con su textura toonizada
     y encendidas.

Exporta a assets/cars/evo9_modular/ (coordenadas de coche):
  evo9_body.glb    carroceria (textura recolorizada) + cristales + interior
  evo9_wing.glb    aleron (misma textura recolorizada)
  evo9_wheels.glb  4 ruedas + 4 pinzas (texturas originales)
  luces_mask.png   mascara de emision (faros+pilotos), 1024x1024

  blender -b --factory-startup -P modular_render.py -- build
  blender -b --factory-startup -P modular_render.py -- wing|wheel|car
  MOD_NOGLOW=1 ... -- car   # emision apagada (A/B de verificacion)
"""
import math
import os
import sys

import bpy
import numpy as np

GLB = os.environ.get("EVO9_GLB", "assets/cars/evo9.glb")
OUT = os.environ.get("MOD_OUT", "assets/cars/evo9_modular")
RENDER_OUT = os.environ.get("MOD_RENDER_OUT", ".")

WING_Y_MAX = -1.40
WING_Z_MIN = 0.35

# cajas de luces en espacio de coche (medidas con sondas de la malla):
#   faros: cara frontal, bumper z=-0.46..0.06
#   pilotos: cola real y=-2.084, fender bulge hasta y~-2.13
HEAD = dict(y_min=2.05, y_max=3.0, z_min=-0.20, z_max=0.12, ax_min=0.15)
TAIL = dict(y_min=-3.0, y_max=-1.95, z_min=0.00, z_max=0.22)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def img_pixels(im):
    w, h = im.size
    a = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)
    return a[::-1]          # Blender pone el origen abajo; lo paso arriba


def set_img_pixels(im, a):
    w, h = im.size
    im.pixels = a[::-1].ravel().tolist()


def rgb_to_hsv(px):
    r, g, b = px[..., 0], px[..., 1], px[..., 2]
    mx = px.max(axis=-1)
    mn = px.min(axis=-1)
    d = mx - mn
    s = np.where(mx > 0, d / np.maximum(mx, 1e-9), 0)
    h = np.zeros_like(mx)
    m = (mx == r) & (d > 0)
    h[m] = ((g - b)[m] / d[m]) % 6
    m = (mx == g) & (d > 0)
    h[m] = ((b - r)[m] / d[m]) + 2
    m = (mx == b) & (d > 0)
    h[m] = ((r - g)[m] / d[m]) + 4
    return h * 60, s, mx


def light_uv_mask(body):
    """Mascara 1024x1024 con las islas UV de las caras de faros/pilotos."""
    uv = body.data.uv_layers[0]
    mw = body.matrix_world
    mask = np.zeros((1024, 1024), dtype=np.float32)
    regions = []
    for poly in body.data.polygons:
        ws = [mw @ body.data.vertices[vi].co for vi in poly.vertices]
        y = sum(p.y for p in ws) / len(ws)
        z = sum(p.z for p in ws) / len(ws)
        ax = abs(sum(p.x for p in ws) / len(ws))
        inhead = (HEAD["y_min"] < y < HEAD["y_max"]
                  and HEAD["z_min"] < z < HEAD["z_max"] and ax > HEAD["ax_min"])
        intail = (TAIL["y_min"] < y < TAIL["y_max"]
                  and TAIL["z_min"] < z < TAIL["z_max"])
        if not (inhead or intail):
            continue
        regions.append(0 if inhead else 1)
        loops = [uv.data[li].uv for li in poly.loop_indices]
        # triangulacion en abanico + rasterizado barycentrico
        for k in range(1, len(loops) - 1):
            tri = [loops[0], loops[k], loops[k + 1]]
            xs = np.array([t[0] for t in tri]) * 1024
            ys = np.array([t[1] for t in tri]) * 1024
            x0, x1 = int(max(0, xs.min())), int(min(1023, xs.max()) + 1)
            y0, y1 = int(max(0, ys.min())), int(min(1023, ys.max()) + 1)
            if x1 <= x0 or y1 <= y0:
                continue
            gx, gy = np.meshgrid(np.arange(x0, x1) + 0.5,
                                 np.arange(y0, y1) + 0.5)
            d = ((ys[1] - ys[2]) * (xs[0] - xs[2])
                 + (xs[2] - xs[1]) * (ys[0] - ys[2]))
            if abs(d) < 1e-9:
                continue
            w0 = ((ys[1] - ys[2]) * (gx - xs[2])
                  + (xs[2] - xs[1]) * (gy - ys[2])) / d
            w1 = ((ys[2] - ys[0]) * (gx - xs[2])
                  + (xs[0] - xs[2]) * (gy - ys[2])) / d
            w2 = 1 - w0 - w1
            inside = (w0 >= -0.001) & (w1 >= -0.001) & (w2 >= -0.001)
            sub = mask[y0:y1, x0:x1]
            sub[inside] = 1.0
    # la rasterizacion usa fila 0 = V=0 (abajo); px esta en fila 0 = arriba:
    # voltear para que la mascara viva en el MISMO espacio que la textura
    return np.flipud(mask), regions


def do_build():
    reset()
    bpy.ops.import_scene.gltf(filepath=GLB)
    body = bpy.data.objects["body_realtime"]

    # --- textura del body: recolor naranja->blanco salvo islas de luces
    img = next(n.image for m in bpy.data.materials
               if m.name == "body_realtime"
               for n in getattr(m, "node_tree", []).nodes
               if n.type == "TEX_IMAGE" and n.image and n.image.size[0] > 0)
    px = img_pixels(img)
    h, s, v = rgb_to_hsv(px[..., :3])
    orange = (h > 15) & (h < 50) & (s > 0.35) & (v > 0.35)

    lmask, regions = light_uv_mask(body)
    nhead, ntail = regions.count(0), regions.count(1)
    print("LIGHT regions: faros=%d caras, pilotos=%d caras" % (nhead, ntail))
    # las luces estan pintadas como lentes ahumadas OSCURAS dentro de esas
    # zonas (sonda: V p50=0.00 en faros; el naranja brillante de la zona es
    # carroceria de alrededor). mascara final = zona & pixel oscuro
    h_, s_, v_ = rgb_to_hsv(px[..., :3])
    lens = lmask > 0
    lens = lens & (v_ < 0.45)
    print("LIGHT lens mask: %.3f%% de la textura" % (lens.mean() * 100))
    print("LENS color medio: RGB", px[lens][:, :3].mean(axis=0).round(3)
          if lens.any() else "-")

    recolor = orange & ~lens
    print("RECOLOR: %.2f%% de la textura (naranja fuera de lentes)" % (recolor.mean() * 100))
    out = px.copy()
    # blanco neutro conservando V (sombras/AO). OJO: px es RGB; escribir
    # canales como si fueran HSV (bug de la v2) recoloreaba a casi negro
    v_keep = np.clip(v, 0, 0.97)
    for c in range(3):
        out[recolor, c] = v_keep[recolor]

    # escribir recolor + mascara como imagenes nuevas (no tocar Image_0).
    # OJO: el colorspace se fija ANTES de asignar pixels (cambiarlo despues
    # RESETEA el buffer a negro: verificado 4096 -> 0 px no-cero)
    new = bpy.data.images.new("body_white", width=img.size[0], height=img.size[1], alpha=True)
    os.makedirs(OUT, exist_ok=True)
    new.filepath_raw = os.path.join(OUT, "body_white.png")
    new.file_format = "PNG"
    set_img_pixels(new, out)
    new.save()

    mimg = bpy.data.images.new("luces_mask", width=1024, height=1024, alpha=False)
    mimg.colorspace_settings.name = "Non-Color"
    m4 = np.zeros((1024, 1024, 4), dtype=np.float32)
    m4[..., 0] = lens.astype(np.float32)
    m4[..., 3] = 1.0
    mimg.filepath_raw = os.path.join(OUT, "luces_mask.png")
    mimg.file_format = "PNG"
    set_img_pixels(mimg, m4)
    mimg.save()

    # verificacion inmediata del roundtrip en disco
    for nm in ("body_white.png", "luces_mask.png"):
        chk = bpy.data.images.load(os.path.join(OUT, nm))
        arr = np.array(chk.pixels[:]).reshape(-1, 4)
        print("DISKCHECK %s: no-cero=%d" % (nm, int((arr[:, :3].max(axis=1) > 0.01).sum())))
        bpy.data.images.remove(chk)

    # asignar textura recolorizada al material del body
    mat = bpy.data.materials["body_realtime"]
    for n in mat.node_tree.nodes:
        if n.type == "TEX_IMAGE" and n.image == img:
            n.image = new

    # --- separar aleron (from_pydata, sin verts sueltos)
    from mathutils import Vector
    mw = body.matrix_world

    def is_wing_poly(poly):
        return all((mw @ body.data.vertices[vi].co).y < WING_Y_MAX
                   and (mw @ body.data.vertices[vi].co).z > WING_Z_MIN
                   for vi in poly.vertices)

    wing_polys = [p for p in body.data.polygons if is_wing_poly(p)]
    rest_polys = [p for p in body.data.polygons if not is_wing_poly(p)]
    print("WING faces:", len(wing_polys), "de", len(body.data.polygons))

    def rebuild(polys, name):
        used = sorted({vi for p in polys for vi in p.vertices})
        remap = {vi: k for k, vi in enumerate(used)}
        me = bpy.data.meshes.new(name)
        me.from_pydata([body.data.vertices[vi].co for vi in used], [],
                       [[remap[vi] for vi in p.vertices] for p in polys])
        me.validate()
        # from_pydata NO copia UVs: reconstruirlas loop a loop (si faltan,
        # la textura muestrea un solo texel y el cuerpo sale plano)
        if body.data.uv_layers:
            src_uv = body.data.uv_layers[0]
            dst_uv = me.uv_layers.new(name="UVMap")
            for new_poly, old_poly in zip(me.polygons, polys):
                for k in range(new_poly.loop_total):
                    dst_uv.data[new_poly.loop_start + k].uv = \
                        src_uv.data[old_poly.loop_start + k].uv
        return me

    wing_me = rebuild(wing_polys, "aleron")
    body_me = rebuild(rest_polys, "body_realtime")
    # from_pydata no copia slots de material: sin esto el cuerpo sale con el
    # gris por defecto de Cycles y sin textura (bug de la v3)
    for m in list(body.data.materials):
        body_me.materials.append(m)
    body.data = body_me

    wing = bpy.data.objects.new("aleron", wing_me)
    wing.matrix_world = mw
    bpy.context.scene.collection.objects.link(wing)
    for m in list(bpy.data.materials):
        if m.name == "body_realtime":
            wing_me.materials.append(m)
    print("WING verts:", len(wing_me.vertices))

    # --- exportar (sin modulo de luces: prohibida la geometria de cubos)
    def export(objs, fname):
        bpy.ops.object.select_all(action="DESELECT")
        for o in objs:
            o.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]
        path = os.path.join(OUT, fname)
        bpy.ops.export_scene.gltf(filepath=path, use_selection=True,
                                  export_format="GLB", export_yup=True)
        print("EXPORT OK:", path)

    others = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    glass = [o for o in others if "glass" in o.name.lower()]
    interior = [o for o in others if "interior" in o.name.lower()]
    wheels = [o for o in others if "wheel" in o.name.lower()
              or "brake" in o.name.lower()]
    export([body] + glass + interior, "evo9_body.glb")
    export([wing], "evo9_wing.glb")
    export(wheels, "evo9_wheels.glb")


# ---------------------------------------------------------------- renders
def find_base_image(mat):
    if not mat:
        return None
    nt = getattr(mat, "node_tree", None)
    if not nt:
        return None
    for n in nt.nodes:
        if n.type == "TEX_IMAGE" and n.image:
            return n.image
    return None


def toonify(objs, glow=True):
    """Receta toon. El material del body ademas EMITE en las zonas de luces
    (mascara UV) con el color de la propia textura -> luces toonizadas."""
    mask_img = None
    mask_path = os.path.join(OUT, "luces_mask.png")
    if os.path.exists(mask_path):
        mask_img = bpy.data.images.load(mask_path, check_existing=True)

    print("TOONIFY glow=%s mask=%s" % (glow, mask_img.name if mask_img else None))
    for o in objs:
        for slot in o.material_slots:
            orig = slot.material
            is_body = orig and orig.name == "body_realtime"
            img = find_base_image(orig)

            base = (0.8, 0.8, 0.8)
            ont = getattr(orig, "node_tree", None) if orig else None
            if not img and ont:
                p = next((n for n in ont.nodes
                          if n.type == "BSDF_PRINCIPLED"), None)
                if p:
                    base = tuple(p.inputs["Base Color"].default_value)[:3]
            nt = bpy.data.materials.new("toon_" + (orig.name if orig else "m"))
            nt.use_nodes = True
            nodes, links = nt.node_tree.nodes, nt.node_tree.links
            out = next(n for n in nodes if n.type == "OUTPUT_MATERIAL")
            toonb = nodes.new("ShaderNodeBsdfToon")
            toonb.inputs["Size"].default_value = 0.55
            toonb.inputs["Smooth"].default_value = 0.10
            emis = nodes.new("ShaderNodeEmission")
            emis.inputs["Strength"].default_value = 0.18
            add = nodes.new("ShaderNodeAddShader")
            if img:
                tex = nodes.new("ShaderNodeTexImage")
                tex.image = img
                tex.interpolation = "Closest"
                links.new(tex.outputs["Color"], toonb.inputs["Color"])
                links.new(tex.outputs["Color"], emis.inputs["Color"])
            else:
                toonb.inputs["Color"].default_value = (*base, 1.0)
                emis.inputs["Color"].default_value = (*base, 1.0)
            links.new(toonb.outputs["BSDF"], add.inputs[0])
            links.new(emis.outputs["Emission"], add.inputs[1])
            surface_in = add.outputs["Shader"]

            if is_body and mask_img is not None and glow:
                # emision de luces: color textura * mascara, strength 3
                mtex = nodes.new("ShaderNodeTexImage")
                mtex.image = mask_img
                mtex.interpolation = "Closest"
                sep = nodes.new("ShaderNodeSeparateColor")
                links.new(mtex.outputs["Color"], sep.inputs["Color"])
                glowa = nodes.new("ShaderNodeEmission")
                glowa.inputs["Strength"].default_value = 1.0
                gam = nodes.new("ShaderNodeGamma")
                gam.inputs["Gamma"].default_value = 0.40
                if img:
                    links.new(tex.outputs["Color"], gam.inputs["Color"])
                mulc = nodes.new("ShaderNodeVectorMath")
                mulc.operation = "MULTIPLY"
                k = float(os.environ.get("MOD_GLOW", "3.5"))
                mulc.inputs[1].default_value = (k, k, k)
                links.new(gam.outputs["Color"], mulc.inputs[0])
                links.new(mulc.outputs["Vector"], glowa.inputs["Color"])
                mfac = nodes.new("ShaderNodeMath")
                mfac.operation = "MULTIPLY"
                mfac.inputs[1].default_value = float(os.environ.get("MOD_GLOW", "3.5"))
                links.new(sep.outputs["Red"], mfac.inputs[0])
                mul = nodes.new("ShaderNodeMixShader")
                links.new(mfac.outputs["Value"], mul.inputs["Fac"])
                links.new(add.outputs["Shader"], mul.inputs[1])
                links.new(glowa.outputs["Emission"], mul.inputs[2])
                surface_in = mul.outputs["Shader"]

            if orig and "glass" in orig.name.lower():
                # el mesh de cristal TAPA las lentes pintadas (sonda: 26 verts
                # en la caja de faros, 16 en pilotos): agujero transparente
                # por posicion mundial, sin UVs ni geometria nueva
                geo = nodes.new("ShaderNodeNewGeometry")
                gsep = nodes.new("ShaderNodeSeparateXYZ")
                links.new(geo.outputs["Position"], gsep.inputs["Vector"])

                def in_range(node_in, axis, lo, hi):
                    gt = nodes.new("ShaderNodeMath")
                    gt.operation = "GREATER_THAN"
                    lt = nodes.new("ShaderNodeMath")
                    lt.operation = "LESS_THAN"
                    links.new(gsep.outputs[axis], gt.inputs[0])
                    links.new(gsep.outputs[axis], lt.inputs[0])
                    gt.inputs[1].default_value = lo
                    lt.inputs[1].default_value = hi
                    both = nodes.new("ShaderNodeMath")
                    both.operation = "MULTIPLY"
                    links.new(gt.outputs["Value"], both.inputs[0])
                    links.new(lt.outputs["Value"], both.inputs[1])
                    return both

                hy = in_range(None, "Y", 2.05, 3.00)
                hz = in_range(None, "Z", -0.20, 0.12)
                hm = nodes.new("ShaderNodeMath")
                hm.operation = "MULTIPLY"
                links.new(hy.outputs["Value"], hm.inputs[0])
                links.new(hz.outputs["Value"], hm.inputs[1])
                ty = in_range(None, "Y", -3.00, -1.95)
                tz = in_range(None, "Z", 0.00, 0.22)
                tm = nodes.new("ShaderNodeMath")
                tm.operation = "MULTIPLY"
                links.new(ty.outputs["Value"], tm.inputs[0])
                links.new(tz.outputs["Value"], tm.inputs[1])
                mask = nodes.new("ShaderNodeMath")
                mask.operation = "MAXIMUM"
                links.new(hm.outputs["Value"], mask.inputs[0])
                links.new(tm.outputs["Value"], mask.inputs[1])

                transp = nodes.new("ShaderNodeBsdfTransparent")
                gmix = nodes.new("ShaderNodeMixShader")
                if os.environ.get("GLASS_MODE") == "clear":
                    gmix.inputs["Fac"].default_value = 0.70
                else:
                    links.new(mask.outputs["Value"], gmix.inputs["Fac"])
                links.new(surface_in, gmix.inputs[1])
                links.new(transp.outputs["BSDF"], gmix.inputs[2])
                surface_in = gmix.outputs["Shader"]

            links.new(surface_in, out.inputs["Surface"])
            slot.material = nt



def setup_world_and_lights(scene, cx, cy, ground_z):
    key = bpy.data.lights.new("key", type="SUN")
    key.energy = 4.5
    key.angle = math.radians(1.5)
    key.color = (1.0, 0.93, 0.82)
    ko = bpy.data.objects.new("key", key)
    scene.collection.objects.link(ko)
    ko.rotation_euler = (math.radians(52), 0, math.radians(-38))
    rim = bpy.data.lights.new("rim", type="SUN")
    rim.energy = 1.6
    rim.color = (0.75, 0.85, 1.0)
    ro = bpy.data.objects.new("rim", rim)
    scene.collection.objects.link(ro)
    ro.rotation_euler = (math.radians(70), 0, math.radians(135))

    w = bpy.data.worlds.new("w")
    scene.world = w
    w.use_nodes = True
    wn, wl = w.node_tree.nodes, w.node_tree.links
    bgold = next((n for n in wn if n.type == "BACKGROUND"), None)
    if bgold:
        wn.remove(bgold)
    tc = wn.new("ShaderNodeTexCoord")
    sep = wn.new("ShaderNodeSeparateXYZ")
    ramp = wn.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = (0.98, 0.87, 0.70, 1)
    ramp.color_ramp.elements[1].color = (0.23, 0.42, 0.72, 1)
    bg = wn.new("ShaderNodeBackground")
    bg.inputs["Strength"].default_value = 1.0
    wl.new(tc.outputs["Window"], sep.inputs["Vector"])
    wl.new(sep.outputs["Y"], ramp.inputs["Fac"])
    wl.new(ramp.outputs["Color"], bg.inputs["Color"])
    wl.new(bg.outputs["Background"], wn["World Output"].inputs["Surface"])

    bpy.ops.mesh.primitive_plane_add(size=400, location=(cx, cy, ground_z + 0.001))
    catcher = bpy.context.object
    catcher.is_shadow_catcher = True


def setup_render(scene, freestyle=True):
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 64
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = 800
    scene.render.resolution_y = 500
    if freestyle:
        scene.render.use_freestyle = True
        vl = bpy.context.view_layer
        fs = vl.freestyle_settings
        ls = fs.linesets.new("ToonLines") if not fs.linesets else fs.linesets[0]
        ls.select_silhouette = True
        ls.select_contour = True
        ls.select_crease = True
        ls.select_by_visibility = True
        ls.visibility = "VISIBLE"
        fs.crease_angle = math.radians(140)
        fls = bpy.data.linestyles.new("ToonStyle")
        ls.linestyle = fls
        fls.color = (0.02, 0.02, 0.03)
        fls.thickness = 3.0


def add_camera(scene, loc, tgt_loc, lens=50):
    tgt = bpy.data.objects.new("tgt", None)
    scene.collection.objects.link(tgt)
    tgt.location = tgt_loc
    cam = bpy.data.cameras.new("cam")
    cam.lens = lens
    co = bpy.data.objects.new("cam", cam)
    scene.collection.objects.link(co)
    co.location = loc
    con = co.constraints.new("TRACK_TO")
    con.target = tgt
    con.track_axis = "TRACK_NEGATIVE_Z"
    con.up_axis = "UP_Y"
    scene.camera = co
    print("CAM-PROBE loc=", tuple(round(v, 2) for v in loc),
          "tgt=", tuple(round(v, 2) for v in tgt_loc))
    return co


def render(scene, name):
    scene.render.filepath = os.path.join(RENDER_OUT, name)
    bpy.ops.render.render(write_still=True)
    print("RENDER OK:", name)


def bbox_of(objs):
    pts = [o.matrix_world @ __import__("mathutils").Vector(c)
           for o in objs for c in o.bound_box]
    mins = [min(p[i] for p in pts) for i in range(3)]
    maxs = [max(p[i] for p in pts) for i in range(3)]
    cx = (mins[0] + maxs[0]) / 2
    cy = (mins[1] + maxs[1]) / 2
    cz = (mins[2] + maxs[2]) / 2
    dim = max(maxs[i] - mins[i] for i in range(3))
    return mins, maxs, cx, cy, cz, dim


def do_render(mode):
    reset()
    scene = bpy.context.scene
    glow = not os.environ.get("MOD_NOGLOW")
    if mode == "wing":
        bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, "evo9_wing.glb"))
        objs = [o for o in scene.objects if o.type == "MESH"]
        toonify(objs, glow=False)
        mins, maxs, cx, cy, cz, dim = bbox_of(objs)
        print("WING bbox dim=%.2f" % dim)
        setup_world_and_lights(scene, cx, cy, mins[2] - dim * 0.9)
        add_camera(scene, (cx + dim * 1.4, cy - dim * 1.7, cz + dim * 1.1),
                   (cx, cy, cz))
        setup_render(scene)
        render(scene, "mod_wing.png")
    elif mode == "wheel":
        bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, "evo9_wheels.glb"))
        allm = [o for o in scene.objects if o.type == "MESH"]
        for o in list(allm):
            if not any(k in o.name for k in ("wheel_FR", "brake_FR")):
                bpy.data.objects.remove(o, do_unlink=True)
        objs = [o for o in scene.objects if o.type == "MESH"]
        toonify(objs, glow=False)
        mins, maxs, cx, cy, cz, dim = bbox_of(objs)
        print("WHEEL bbox dim=%.2f" % dim)
        setup_world_and_lights(scene, cx, cy, mins[2])
        add_camera(scene, (cx + dim * 1.6, cy - dim * 1.5, cz + dim * 0.9),
                   (cx, cy, cz))
        setup_render(scene)
        render(scene, "mod_wheel.png")
    elif mode == "closeup":
        bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, "evo9_body.glb"))
        objs = [o for o in scene.objects if o.type == "MESH"]
        toonify(objs, glow=glow)
        setup_world_and_lights(scene, 0, 0, -0.7)
        setup_render(scene)
        add_camera(scene, (0.0, 3.4, 0.35), (0.0, 2.2, 0.0), lens=60)
        suf = "_noglow" if not glow else ""
        render(scene, "closeup%s.png" % suf)
    elif mode == "car":
        for f in ("evo9_body.glb", "evo9_wing.glb", "evo9_wheels.glb"):
            bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, f))
        objs = [o for o in scene.objects if o.type == "MESH"]
        toonify(objs, glow=glow)
        mins, maxs, cx, cy, cz, dim = bbox_of(objs)
        print("CAR bbox dim=%.2f  z %.2f..%.2f" % (dim, mins[2], maxs[2]))
        setup_world_and_lights(scene, cx, cy, mins[2] + 0.001)
        setup_render(scene)
        suf = "_noglow" if not glow else ""
        if os.environ.get("GLASS_MODE") == "clear":
            suf += "_clear"
        add_camera(scene, (cx + dim * 1.05, cy - dim * 1.35, cz + dim * 0.42),
                   (cx, cy, cz + dim * 0.12))
        render(scene, "mod_car%s.png" % suf)
        add_camera(scene, (cx, cy + dim * 1.55, cz + dim * 0.30),
                   (cx, cy, cz + dim * 0.06))
        render(scene, "mod_car_frente%s.png" % suf)
        add_camera(scene, (cx, cy - dim * 1.55, cz + dim * 0.30),
                   (cx, cy, cz + dim * 0.06))
        render(scene, "mod_car_trasera%s.png" % suf)


mode = sys.argv[-1] if "--" in sys.argv else "build"
if mode == "build":
    do_build()
else:
    do_render(mode)
