#!/usr/bin/env python3
"""Modularidad del evo9 (peticion del admin): separa aleron y ruedas en GLBs
propios, carroceria blanca, y un modulo de luces emisivo NUEVO (el GLB original
no tiene geometria de luces: eran pintura de la textura, por eso en toon se
ven negras). Exporta a assets/cars/evo9_modular/ en coordenadas de coche
(montar = importar los 4 en el origen):

  evo9_body.glb    carroceria blanca + cristales + interior
  evo9_wing.glb    aleron (blanco)
  evo9_wheels.glb  4 ruedas + 4 pinzas, materiales originales
  evo9_lights.glb  2 faros (blanco calido) + 2 pilotos (rojo), EMISIVOS

Renders toon (misma receta que toon_render.py): aleron solo, rueda sola,
coche armado en 3/4 y de frente (verificacion de los faros).

  blender -b --factory-startup -P modular_render.py -- build
  blender -b --factory-startup -P modular_render.py -- wing|wheel|car
"""
import math
import os
import sys

import bpy

GLB = os.environ.get("EVO9_GLB", "assets/cars/evo9.glb")
OUT = os.environ.get("MOD_OUT", "assets/cars/evo9_modular")
RENDER_OUT = os.environ.get("MOD_RENDER_OUT", ".")

# criterio de aleron medido por sonda: blade z~0.4-0.75, y -2.1..-1.5,
# endplates hasta z 0.75; la tapa del maletero esta en z<=0.33 (NO tocar)
WING_Y_MAX = -1.40
WING_Z_MIN = 0.35

WHITE = (0.92, 0.92, 0.94)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def build_paint_white():
    mat = bpy.data.materials.new("paint_white")
    mat.use_nodes = True
    p = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    p.inputs["Base Color"].default_value = (*WHITE, 1.0)
    p.inputs["Metallic"].default_value = 0.10
    p.inputs["Roughness"].default_value = 0.35
    return mat


def build_light_mat(name, color, strength):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    out = next(n for n in nt.nodes if n.type == "OUTPUT_MATERIAL")
    em = nt.nodes.new("ShaderNodeEmission")
    em.inputs["Color"].default_value = (*color, 1.0)
    em.inputs["Strength"].default_value = strength
    nt.links.new(em.outputs["Emission"], out.inputs["Surface"])
    return mat


def add_box(name, size, loc, mat):
    bpy.ops.mesh.primitive_cube_add(size=2.0, location=loc)
    o = bpy.context.object
    o.name = name
    o.scale = (size[0] / 2, size[1] / 2, size[2] / 2)
    o.data.materials.append(mat)
    bpy.ops.object.transform_apply(scale=True)
    return o


def do_build():
    reset()
    bpy.ops.import_scene.gltf(filepath=GLB)
    body = bpy.data.objects["body_realtime"]

    # --- separar aleron reconstruyendo mallas con from_pydata (sin verts
    #     sueltos): caras con TODOS los verts en la zona trasera-alta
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
        return me

    wing_me = rebuild(wing_polys, "aleron")
    body_me = rebuild(rest_polys, "body_realtime")
    body.data = body_me

    wing = bpy.data.objects.new("aleron", wing_me)
    wing.matrix_world = mw
    bpy.context.scene.collection.objects.link(wing)
    print("WING verts:", len(wing_me.vertices))

    # --- pintura blanca en cuerpo y aleron (cristal/interior intactos)
    paint = build_paint_white()
    for o in (body, wing):
        o.data.materials.clear()
        o.data.materials.append(paint)

    # --- modulo de luces NUEVO (superficies medidas por sonda)
    head = build_light_mat("light_head", (1.0, 0.96, 0.88), 3.0)
    tail = build_light_mat("light_tail", (0.95, 0.08, 0.05), 3.0)
    lights = []
    for x, nm in ((0.38, "L"), (-0.38, "R")):
        lights.append(add_box(f"headlight_{nm}", (0.34, 0.06, 0.15),
                              (x, 2.26, -0.02), head))
    for x, nm in ((0.48, "L"), (-0.48, "R")):
        lights.append(add_box(f"taillight_{nm}", (0.30, 0.12, 0.11),
                              (x, -2.14, 0.10), tail))

    # --- exportar 4 GLBs (coordenadas de coche: montar = importar tal cual)
    os.makedirs(OUT, exist_ok=True)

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
    export(lights, "evo9_lights.glb")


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


def toonify(objs):
    """Receta toon de toon_render.py; los emisivos (luces) se conservan."""
    for o in objs:
        for slot in o.material_slots:
            orig = slot.material
            if orig and orig.name.startswith(("light_head", "light_tail")):
                continue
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
            links.new(add.outputs["Shader"], out.inputs["Surface"])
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


def do_render(mode):
    reset()
    scene = bpy.context.scene
    if mode == "wing":
        bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, "evo9_wing.glb"))
        objs = [o for o in scene.objects if o.type == "MESH"]
        toonify(objs)
        pts = [o.matrix_world @ __import__("mathutils").Vector(c)
               for o in objs for c in o.bound_box]
        mins = [min(p[i] for p in pts) for i in range(3)]
        maxs = [max(p[i] for p in pts) for i in range(3)]
        cx = (mins[0] + maxs[0]) / 2
        cy = (mins[1] + maxs[1]) / 2
        cz = (mins[2] + maxs[2]) / 2
        dim = max(maxs[i] - mins[i] for i in range(3))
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
        toonify(objs)
        pts = [o.matrix_world @ __import__("mathutils").Vector(c)
               for o in objs for c in o.bound_box]
        mins = [min(p[i] for p in pts) for i in range(3)]
        maxs = [max(p[i] for p in pts) for i in range(3)]
        cx = (mins[0] + maxs[0]) / 2
        cy = (mins[1] + maxs[1]) / 2
        cz = (mins[2] + maxs[2]) / 2
        dim = max(maxs[i] - mins[i] for i in range(3))
        print("WHEEL bbox dim=%.2f" % dim)
        setup_world_and_lights(scene, cx, cy, mins[2])
        add_camera(scene, (cx + dim * 1.6, cy - dim * 1.5, cz + dim * 0.9),
                   (cx, cy, cz))
        setup_render(scene)
        render(scene, "mod_wheel.png")
    elif mode == "car":
        files = ["evo9_body.glb", "evo9_wing.glb", "evo9_wheels.glb"]
        if not os.environ.get("MOD_NOLIGHTS"):
            files.append("evo9_lights.glb")
        for f in files:
            bpy.ops.import_scene.gltf(filepath=os.path.join(OUT, f))
        objs = [o for o in scene.objects if o.type == "MESH"]
        toonify(objs)
        pts = [o.matrix_world @ __import__("mathutils").Vector(c)
               for o in objs for c in o.bound_box]
        mins = [min(p[i] for p in pts) for i in range(3)]
        maxs = [max(p[i] for p in pts) for i in range(3)]
        cx = (mins[0] + maxs[0]) / 2
        cy = (mins[1] + maxs[1]) / 2
        cz = (mins[2] + maxs[2]) / 2
        dim = max(maxs[i] - mins[i] for i in range(3))
        print("CAR bbox dim=%.2f  z %.2f..%.2f" % (dim, mins[2], maxs[2]))
        setup_world_and_lights(scene, cx, cy, mins[2] + 0.001)
        setup_render(scene)
        # 3/4 trasera-derecha (pilotos visibles)
        add_camera(scene, (cx + dim * 1.05, cy - dim * 1.35, cz + dim * 0.42),
                   (cx, cy, cz + dim * 0.12))
        suf = "_nolights" if os.environ.get("MOD_NOLIGHTS") else ""
        render(scene, "mod_car%s.png" % suf)
        # frente (faros visibles)
        add_camera(scene, (cx, cy + dim * 1.55, cz + dim * 0.30),
                   (cx, cy, cz + dim * 0.06))
        render(scene, "mod_car_frente%s.png" % suf)
        # trasera recta (pilotos visibles de frente)
        add_camera(scene, (cx, cy - dim * 1.55, cz + dim * 0.30),
                   (cx, cy, cz + dim * 0.06))
        render(scene, "mod_car_trasera%s.png" % suf)


mode = sys.argv[-1] if "--" in sys.argv else "build"
if mode == "build":
    do_build()
else:
    do_render(mode)
