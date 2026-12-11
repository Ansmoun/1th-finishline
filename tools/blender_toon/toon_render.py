#!/usr/bin/env python3
"""Lamina A/B del evo9: ORIGINAL (GLB tal cual) vs PROPUESTA TOON (P2-TOON
F2 posterizacion de luz + F3 contornos). Ejecutar headless:

  blender -b --factory-startup -P toon_render.py

Renderiza en el CWD: evo9_original.png, evo9_toon.png, evo9_toon_nolines.png
(esta ultima solo para verificacion por datos de que Freestyle dibuja lineas).
Veredicto estetico: SOLO del admin (el sandbox es renderer por software y el
agente no tiene vision fiable).
"""
import math
import os
import sys

import bpy

GLB = os.environ.get("EVO9_GLB", "assets/cars/evo9.glb")
OUT_DIR = os.environ.get("TOON_OUT", ".")


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def find_base_image(mat):
    """Imagen de albedo del material glTF original (o None)."""
    if not mat:
        return None
    nt = getattr(mat, "node_tree", None)
    if not nt:
        return None
    principled = next((n for n in nt.nodes if n.type == "BSDF_PRINCIPLED"), None)
    if principled:
        inp = principled.inputs.get("Base Color")
        if inp and inp.is_linked:
            src = inp.links[0].from_node
            if src.type == "TEX_IMAGE" and src.image:
                return src.image
            # a traves de mixes (SR body shader compone albedo)
            seen, stack = set(), [src]
            while stack:
                n = stack.pop()
                if n in seen:
                    continue
                seen.add(n)
                if n.type == "TEX_IMAGE" and n.image:
                    return n.image
                for i in n.inputs:
                    if i.is_linked:
                        stack.append(i.links[0].from_node)
    for n in nt.nodes:
        if n.type == "TEX_IMAGE" and n.image:
            return n.image
    return None


def build_scene(toon):
    reset()
    scene = bpy.context.scene

    bpy.ops.import_scene.gltf(filepath=GLB)
    meshes = [o for o in scene.objects if o.type == "MESH"]

    # bbox combinada
    mins = [1e9] * 3
    maxs = [-1e9] * 3
    for o in meshes:
        for corner in o.bound_box:
            w = o.matrix_world @ __import__("mathutils").Vector(corner)
            for i in range(3):
                mins[i] = min(mins[i], w[i])
                maxs[i] = max(maxs[i], w[i])
    cx, cy, cz = ((mins[i] + maxs[i]) / 2 for i in range(3))
    dim = max(maxs[i] - mins[i] for i in range(3))

    # frente por datos: centroid de las ruedas FR/FL (nombres del GLB) vs centro
    import mathutils
    fr = [o for o in meshes if any(k in o.name.upper() for k in ("_FR", "_FL"))]
    rr = [o for o in meshes if any(k in o.name.upper() for k in ("_RR", "_RL"))]
    front_dir = __import__("mathutils").Vector((0.0, -1.0, 0.0))
    if fr and rr:
        f = __import__("mathutils").Vector((0, 0, 0))
        for o in fr:
            f += o.matrix_world.to_translation()
        f /= len(fr)
        r = __import__("mathutils").Vector((0, 0, 0))
        for o in rr:
            r += o.matrix_world.to_translation()
        r /= len(rr)
        front_dir = (f - r)
        front_dir.z = 0.0
        front_dir.normalize()

    if toon:
        for o in meshes:
            for slot in o.material_slots:
                orig = slot.material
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

    # suelo shadow catcher (solo sombra; borde fuera de frame)
    bpy.ops.mesh.primitive_plane_add(size=400, location=(cx, cy, mins[2] + 0.001))
    catcher = bpy.context.object
    catcher.is_shadow_catcher = True

    # luces: sol clave calido + contra frío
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

    # cielo degradado (ventana-pantalla: tarde japonesa)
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
    ramp.color_ramp.elements[0].color = (0.98, 0.87, 0.70, 1)   # horizonte calido
    ramp.color_ramp.elements[1].color = (0.23, 0.42, 0.72, 1)   # cenit azul
    bg = wn.new("ShaderNodeBackground")
    bg.inputs["Strength"].default_value = 1.0
    wl.new(tc.outputs["Window"], sep.inputs["Vector"])
    wl.new(sep.outputs["Y"], ramp.inputs["Fac"])
    wl.new(ramp.outputs["Color"], bg.inputs["Color"])
    wl.new(bg.outputs["Background"], wn["World Output"].inputs["Surface"])

    # camara 3/4 con track-to
    tgt = bpy.data.objects.new("tgt", None)
    scene.collection.objects.link(tgt)
    tgt.location = (cx, cy, cz + dim * 0.12)
    cam = bpy.data.cameras.new("cam")
    cam.lens = 50
    co = bpy.data.objects.new("cam", cam)
    scene.collection.objects.link(co)
    co.location = (cx + dim * 1.05, cy - dim * 1.35, cz + dim * 0.42)
    con = co.constraints.new("TRACK_TO")
    con.target = tgt
    con.track_axis = "TRACK_NEGATIVE_Z"
    con.up_axis = "UP_Y"
    if os.environ.get("TOON_VIEW", "34") == "front":
        co.location = (cx + front_dir.x * dim * 1.55,
                       cy + front_dir.y * dim * 1.55,
                       cz + dim * 0.30)
        tgt.location = (cx, cy, cz + dim * 0.06)
    else:
        co.location = (cx + dim * 1.05, cy - dim * 1.35, cz + dim * 0.42)
        tgt.location = (cx, cy, cz + dim * 0.12)
    scene.camera = co
    print('CAM-PROBE loc=', tuple(round(v,2) for v in co.location), 'tgt=', tuple(round(v,2) for v in tgt.location))

    # render
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 64
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = 800
    scene.render.resolution_y = 500

    if toon:
        scene.render.use_freestyle = True
        vl = bpy.context.view_layer
        fs = vl.freestyle_settings
        ls = fs.linesets.new("ToonLines") if not fs.linesets else fs.linesets[0]
        ls.select_silhouette = True
        ls.select_contour = True
        ls.select_crease = True
        ls.select_border = False
        ls.select_edge_mark = False
        ls.select_material_boundary = False
        ls.select_by_visibility = True
        ls.visibility = "VISIBLE"
        fs.crease_angle = math.radians(140)
        fls = bpy.data.linestyles.new("ToonStyle")
        ls.linestyle = fls
        fls.color = (0.02, 0.02, 0.03)
        fls.thickness = 3.0

    return scene


def render(scene, name, freestyle=None):
    if freestyle is not None:
        scene.render.use_freestyle = freestyle
    scene.render.filepath = os.path.join(OUT_DIR, name)
    bpy.ops.render.render(write_still=True)
    print("RENDER OK:", name)


mode = sys.argv[-1] if "--" in sys.argv else "all"
if mode in ("original", "all"):
    s = build_scene(toon=False)
    render(s, "evo9_original.png", freestyle=False)
if mode in ("toon", "all"):
    s = build_scene(toon=True)
    render(s, "evo9_toon.png", freestyle=True)
if mode in ("nolines", "all"):
    s = build_scene(toon=True)
    render(s, "evo9_toon_nolines.png", freestyle=False)
