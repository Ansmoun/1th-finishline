#!/usr/bin/env python3
"""Minka v3 en Blender headless (bpy 5.0.1): 3 casas, 3 composiciones,
3 estilos, con TEXTURAS procedurales horneadas (nada de color plano).

Estilos (guia: meguri-japan / akiyajapan / folko.com.au):
  1. noka    - granja de llanura: muro half-timber (shin-kabe) con
              infill shikkui blanco, vigas teñidas benigara, tejado
              kawara a dos aguas, engawa (veranda) con en-bashira y
              hisashi (alero secundario), zocalo de piedra.
  2. kaya    - granja de montaña: tejado kayabuki (paja) grueso y
              empinado con aleros volados y amarras de cumbrera,
              tablas oscuras de madera, zocalo alto de piedra,
              ventanas shoji pequeñas.
  3. machiya - casa urbana de mercader: 2 pisos, baja con celosia
              koshi de madera, alta con shikkui (mushiko-kabe),
              kirizuma kawara, tablones verticales laterales.

Tecnica (docs/TECNICAS.md 2 + smoke test): materiales procedurales en
coordenadas Object, UV cubica, bake DIFFUSE COLOR con Cycles CPU,
view_transform Standard (trampa AgX), export GLB con texturas embebidas.

Uso: LD_LIBRARY_PATH=/tmp/syslibs/usr/lib/x86_64-linux-gnu:/tmp/syslibs/usr/lib \
     /tmp/blenv/bin/python tools/blender/minka3.py <outdir> [noka|kaya|machiya]
"""
import math
import os
import sys

import bpy
import mathutils

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                "..", "decor"))
from build_osm_house import load_footprint, to_frame, polygon_area  # noqa

DATA_DIR = os.environ.get("JPN_DATA_DIR", "/workspace/akagi-cache")
SIZE = {"noka": (126783290, 1), "kaya": (1055932717, 1),
        "machiya": (740443604, 2)}


def new_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 48
    sc.render.resolution_x = 720
    sc.render.resolution_y = 540
    sc.view_settings.view_transform = 'Standard'
    world = bpy.data.worlds.new("w")
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.55, 0.60, 0.65, 1)
    bg.inputs[1].default_value = 0.8
    sun = bpy.data.objects.new("sun", bpy.data.lights.new("s", 'SUN'))
    sc.collection.objects.link(sun)
    sun.data.energy = 3.5
    sun.rotation_euler = (0.7, 0.25, 0.6)
    fill = bpy.data.objects.new("fill", bpy.data.lights.new("f", 'SUN'))
    sc.collection.objects.link(fill)
    fill.data.energy = 0.9
    fill.rotation_euler = (1.9, -0.2, -0.8)
    return sc


def obj_from(name, verts, faces, mat):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    mesh.validate(verbose=False)
    ob = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(ob)
    if mat:
        ob.data.materials.append(mat)
    return ob


def solidify(ob, t):
    m = ob.modifiers.new("sol", 'SOLIDIFY')
    m.thickness = t
    m.offset = -1
    m.use_rim = True
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.modifier_apply(modifier="sol")


def shade_smooth_auto(ob, angle=0.9):
    for p in ob.data.polygons:
        p.use_smooth = True
    m = ob.modifiers.new("ao", 'EDGE_SPLIT')
    m.split_angle = angle
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.modifier_apply(modifier="ao")


def ring_prism(name, ring, y0, y1, mat, thick=0.0):
    verts = [(x, z, y0) for x, z in ring] + [(x, z, y1) for x, z in ring]
    n = len(ring)
    faces = []
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, n + j, n + i))
    ob = obj_from(name, verts, faces, mat)
    ob.location = (0, 0, 0)
    if thick:
        solidify(ob, thick)
    return ob


def box(name, x0, x1, y0, y1, z0, z1, mat):
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    f = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4),
         (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    return obj_from(name, v, f, mat)


def gable_roof(name, ring, ye, rise, mat, thick, over, kind="kawara"):
    """Tejado a dos aguas sobre el OBB del anillo, con grosor real."""
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    x0, x1 = min(xs) - over, max(xs) + over
    y0, y1 = min(ys) - over, max(ys) + over
    zc = (y0 + y1) / 2.0
    yr = ye + rise
    verts = [
        (x0, y0, ye), (x1, y0, ye), (x1, zc, yr), (x0, zc, yr),
        (x1, y1, ye), (x0, y1, ye),
    ]
    faces = [(0, 1, 2, 3), (5, 4, 2, 3)]
    ob = obj_from(name, verts, faces, mat)
    solidify(ob, thick)
    ob.data.materials.clear()
    ob.data.materials.append(mat)
    return ob, (x0, x1, y0, y1, zc, yr)


def gable_fill(name, ring, ye, rise, over, mat):
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    for side, x in ((-1, min(xs)), (1, max(xs))):
        y0, y1 = min(ys) - over, max(ys) + over
        zc = (y0 + y1) / 2.0
        yr = ye + rise
        t = 0.10 * side
        verts = [(x + t, y0, ye), (x + t, y1, ye), (x + t, zc, yr)]
        ob = obj_from(name, verts, [(0, 2, 1)], mat)
        solidify(ob, 0.08)
    return None


def barge_boards(name, ring, ye, rise, over, mat):
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    x = max(xs) + over - 0.04
    y0, y1 = min(ys) - over, max(ys) + over
    zc = (y0 + y1) / 2.0
    yr = ye + rise
    for (ya, za) in ((y0, ye), (y1, ye)):
        p0 = (x, ya, za)
        p1 = (x, zc, yr)
        d = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
        l = math.sqrt(sum(c * c for c in d)) or 1.0
        n = [c / l for c in d]
        b = 0.09
        w = 0.05
        ux = (0, 0, 1)
        vx = (0, -n[2] * b, n[1] * b)
        quad = []
        for s0, s1 in ((0, 1), (1, 0)):
            pass
        pts = [
            (p0[0], p0[1] + vx[1] * 0 - w, p0[2] + b),
            (p1[0], p1[1] - w, p1[2] + b),
            (p1[0], p1[1] - w, p1[2]),
            (p0[0], p0[1] - w, p0[2]),
        ]
        ob = obj_from(name, pts, [(0, 1, 2, 3)], mat)
        solidify(ob, w * 2)
    return None


def ridge_cap(x0, x1, zc, yr, w, h, mat):
    return box("ridge", x0 - 0.05, x1 + 0.05, zc - w, zc + w,
               yr - 0.02, yr + h, mat)


def kaya_bindings(x0, x1, zc, yr, mat, step=1.4):
    x = x0 + 0.6
    while x < x1 - 0.3:
        box("bind", x - 0.05, x + 0.05, zc - w_(), zc + w_(),
            yr - 0.1, yr + 0.28, mat)
        x += step
    return None


def w_():
    return 0.55


def build_mats(house):
    mats = {}

    def P(new_nodes, rough, name):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        nt = m.node_tree
        b = nt.nodes["Principled BSDF"]
        for out, inp in new_nodes:
            nt.links.new(out, b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = rough
        b.inputs["Metallic"].default_value = 0.0
        tc = None
        return m, nt, b, tc

    if house == "noka":
        m, nt, b, _ = P([], 0.85, "kawara")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        br = nt.nodes.new("ShaderNodeTexBrick")
        br.offset = 0.5
        br.squash = 1.0
        br.inputs["Scale"].default_value = 2.0
        br.inputs["Brick Width"].default_value = 0.64
        br.inputs["Row Height"].default_value = 0.34
        br.inputs["Color1"].default_value = (0.215, 0.245, 0.29, 1)
        br.inputs["Color2"].default_value = (0.165, 0.19, 0.23, 1)
        br.inputs["Mortar"].default_value = (0.055, 0.065, 0.075, 1)
        br.inputs["Mortar Size"].default_value = 0.018
        mp = nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Scale"].default_value = (1.0, 1.0, 1.0)
        nt.links.new(tc.outputs["Object"], mp.inputs["Vector"])
        nt.links.new(mp.outputs["Vector"], br.inputs["Vector"])
        nt.links.new(br.outputs["Color"], b.inputs["Base Color"])
        mats["roof"] = m

        m, nt, b, _ = P([], 0.9, "shikkui")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        no = nt.nodes.new("ShaderNodeTexNoise")
        no.inputs["Scale"].default_value = 9.0
        no.inputs["Detail"].default_value = 6.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.74, 0.71, 0.65, 1)
        ramp.color_ramp.elements[1].color = (0.90, 0.885, 0.85, 1)
        nt.links.new(tc.outputs["Object"], no.inputs["Vector"])
        nt.links.new(no.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["wall"] = m

        m, nt, b, _ = P([], 0.72, "wood")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        wv = nt.nodes.new("ShaderNodeTexWave")
        wv.wave_type = 'BANDS'
        wv.bands_direction = 'Z'
        wv.inputs["Scale"].default_value = 3.0
        wv.inputs["Distortion"].default_value = 6.0
        wv.inputs["Detail"].default_value = 3.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.16, 0.10, 0.06, 1)
        ramp.color_ramp.elements[1].color = (0.30, 0.19, 0.11, 1)
        nt.links.new(tc.outputs["Object"], wv.inputs["Vector"])
        nt.links.new(wv.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["wood"] = m

        m, nt, b, _ = P([], 0.95, "stone")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        no = nt.nodes.new("ShaderNodeTexNoise")
        no.inputs["Scale"].default_value = 9.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.30, 0.29, 0.28, 1)
        ramp.color_ramp.elements[1].color = (0.56, 0.55, 0.53, 1)
        nt.links.new(tc.outputs["Object"], no.inputs["Vector"])
        nt.links.new(no.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["stone"] = m

        m = bpy.data.materials.new("shoji")
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (0.88, 0.86, 0.78, 1)
        b.inputs["Roughness"].default_value = 0.95
        mats["paper"] = m

    if house == "kaya":
        m, nt, b, _ = P([], 0.95, "kaya-thatch")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        no = nt.nodes.new("ShaderNodeTexNoise")
        no.inputs["Scale"].default_value = 28.0
        no.inputs["Detail"].default_value = 8.0
        mp = nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Scale"].default_value = (6.0, 6.0, 0.35)
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.33, 0.24, 0.10, 1)
        ramp.color_ramp.elements[1].color = (0.55, 0.44, 0.22, 1)
        nt.links.new(tc.outputs["Object"], mp.inputs["Vector"])
        nt.links.new(mp.outputs["Vector"], no.inputs["Vector"])
        nt.links.new(no.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["roof"] = m

        m, nt, b, _ = P([], 0.75, "boards")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        wv = nt.nodes.new("ShaderNodeTexWave")
        wv.wave_type = 'BANDS'
        wv.bands_direction = 'X'
        wv.inputs["Scale"].default_value = 0.85
        wv.inputs["Distortion"].default_value = 2.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.115, 0.075, 0.045, 1)
        ramp.color_ramp.elements[1].color = (0.20, 0.135, 0.08, 1)
        nt.links.new(tc.outputs["Object"], wv.inputs["Vector"])
        nt.links.new(wv.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["wall"] = m
        mats["wood"] = m

        m, nt, b, _ = P([], 0.95, "stone2")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        no = nt.nodes.new("ShaderNodeTexNoise")
        no.inputs["Scale"].default_value = 7.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.33, 0.32, 0.31, 1)
        ramp.color_ramp.elements[1].color = (0.47, 0.46, 0.44, 1)
        nt.links.new(tc.outputs["Object"], no.inputs["Vector"])
        nt.links.new(no.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["stone"] = m

        m = bpy.data.materials.new("shoji2")
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (0.86, 0.84, 0.74, 1)
        b.inputs["Roughness"].default_value = 0.95
        mats["paper"] = m

    if house == "machiya":
        m, nt, b, _ = P([], 0.85, "kawara2")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        br = nt.nodes.new("ShaderNodeTexBrick")
        br.offset = 0.5
        br.inputs["Scale"].default_value = 2.2
        br.inputs["Brick Width"].default_value = 0.58
        br.inputs["Row Height"].default_value = 0.31
        br.inputs["Color1"].default_value = (0.23, 0.26, 0.30, 1)
        br.inputs["Color2"].default_value = (0.18, 0.205, 0.24, 1)
        br.inputs["Mortar"].default_value = (0.06, 0.07, 0.08, 1)
        br.inputs["Mortar Size"].default_value = 0.02
        mp = nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Scale"].default_value = (1.0, 1.0, 1.0)
        nt.links.new(tc.outputs["Object"], mp.inputs["Vector"])
        nt.links.new(mp.outputs["Vector"], br.inputs["Vector"])
        nt.links.new(br.outputs["Color"], b.inputs["Base Color"])
        mats["roof"] = m

        m, nt, b, _ = P([], 0.9, "mushiko")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        no = nt.nodes.new("ShaderNodeTexNoise")
        no.inputs["Scale"].default_value = 10.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.72, 0.695, 0.64, 1)
        ramp.color_ramp.elements[1].color = (0.88, 0.87, 0.84, 1)
        nt.links.new(tc.outputs["Object"], no.inputs["Vector"])
        nt.links.new(no.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["wall"] = m

        m, nt, b, _ = P([], 0.68, "wood-machiya")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        wv = nt.nodes.new("ShaderNodeTexWave")
        wv.wave_type = 'BANDS'
        wv.bands_direction = 'Z'
        wv.inputs["Scale"].default_value = 4.0
        wv.inputs["Distortion"].default_value = 5.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.13, 0.085, 0.05, 1)
        ramp.color_ramp.elements[1].color = (0.26, 0.17, 0.10, 1)
        nt.links.new(tc.outputs["Object"], wv.inputs["Vector"])
        nt.links.new(wv.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["wood"] = m

        m, nt, b, _ = P([], 0.95, "stone3")
        tc = nt.nodes.new("ShaderNodeTexCoord")
        no = nt.nodes.new("ShaderNodeTexNoise")
        no.inputs["Scale"].default_value = 8.0
        ramp = nt.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (0.36, 0.355, 0.345, 1)
        ramp.color_ramp.elements[1].color = (0.50, 0.49, 0.475, 1)
        nt.links.new(tc.outputs["Object"], no.inputs["Vector"])
        nt.links.new(no.outputs["Fac"], ramp.inputs["Fac"])
        nt.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
        mats["stone"] = m

        m = bpy.data.materials.new("shoji3")
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (0.87, 0.85, 0.76, 1)
        b.inputs["Roughness"].default_value = 0.95
        mats["paper"] = m

    return mats


def merge_by_material(objs, tag):
    groups = {}
    for o in objs:
        mname = o.data.materials[0].name if o.data.materials else "none"
        groups.setdefault(mname, []).append(o)
    merged = []
    for mname, grp in sorted(groups.items()):
        if len(grp) == 1:
            merged.append(grp[0])
            continue
        bpy.ops.object.select_all(action='DESELECT')
        for o in grp:
            o.select_set(True)
        bpy.context.view_layer.objects.active = grp[0]
        bpy.ops.object.join()
        grp[0].name = "%s_%s" % (tag, mname)
        merged.append(grp[0])
    return merged


def uv_and_bake(ob, name, size=512):
    mat = ob.data.materials[0].copy()
    ob.data.materials[0] = mat
    nt = mat.node_tree
    b = nt.nodes["Principled BSDF"]
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.cube_project(cube_size=max(ob.dimensions) or 2.0)
    bpy.ops.object.mode_set(mode='OBJECT')
    img = bpy.data.images.new(name + "_bake", size, size)
    img.colorspace_settings.name = 'sRGB'
    node = nt.nodes.new("ShaderNodeTexImage")
    node.image = img
    for n in nt.nodes:
        n.select = (n == node)
    nt.nodes.active = node
    sc = bpy.context.scene
    old = sc.cycles.samples
    sc.cycles.samples = 8
    bpy.ops.object.bake(type='DIFFUSE', pass_filter={'COLOR'},
                        use_clear=True, margin=4)
    sc.cycles.samples = old
    for l in list(nt.links):
        if l.to_node == b and l.to_socket.name == "Base Color":
            nt.links.remove(l)
    nt.links.new(node.outputs["Color"], b.inputs["Base Color"])


def render_view(sc, objs, name, outdir, dirs):
    ctr = mathutils.Vector((0, 0, 0))
    for o in objs:
        ctr = ctr + o.location
    bb_min = [1e9] * 3
    bb_max = [-1e9] * 3
    for o in objs:
        for c in o.bound_box:
            wc = o.matrix_world @ mathutils.Vector(c)
            for k in range(3):
                bb_min[k] = min(bb_min[k], wc[k])
                bb_max[k] = max(bb_max[k], wc[k])
    ctr = mathutils.Vector([(bb_min[k] + bb_max[k]) / 2 for k in range(3)])
    cam = bpy.data.cameras.new("cam")
    cam.lens = 40
    half = math.tan(cam.angle / 2)
    d = mathutils.Vector(dirs).normalized()
    rad = 0.0
    corners = [mathutils.Vector((bb_min[0] if i & 1 else bb_max[0],
                                 bb_min[1] if i & 2 else bb_max[1],
                                 bb_min[2] if i & 4 else bb_max[2]))
               for i in range(8)]
    for c in corners:
        v = c - ctr
        rad = max(rad, (v - v.dot(d) * d).length)
    dist = rad / half * 1.12 + 0.5
    cam_o = bpy.data.objects.new("cam", cam)
    sc.collection.objects.link(cam_o)
    cam_o.location = ctr + d * dist
    look = ctr - cam_o.location
    cam_o.rotation_euler = look.to_track_quat('-Z', 'Y').to_euler()
    sc.camera = cam_o
    sc.render.filepath = os.path.join(outdir, name)
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam_o)
    bpy.data.cameras.remove(cam)


def export(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB',
                              export_yup=True)


def shoji_window(name, x, y, z0, z1, w, mats, along='x'):
    """Panel shoji con marco de madera y celosia koshi."""
    if along == 'x':
        box(name + "_f", x - w / 2 - 0.07, x + w / 2 + 0.07,
            y - 0.03, y + 0.05, z0 - 0.07, z1 + 0.07, mats["wood"])
        box(name + "_p", x - w / 2, x + w / 2, y + 0.02, y + 0.06,
            z0, z1, mats["paper"])
    else:
        box(name + "_f", y - 0.03, y + 0.05, x - w / 2 - 0.07,
            x + w / 2 + 0.07, z0 - 0.07, z1 + 0.07, mats["wood"])
        box(name + "_p", y + 0.02, y + 0.06, x - w / 2, x + w / 2,
            z0, z1, mats["paper"])


def koshi_lattice(x0, x1, y, z0, z1, mats, step=0.14, vertical=True):
    x = x0
    while x <= x1:
        box("koshiv", x - 0.022, x + 0.022, y - 0.01, y + 0.07,
            z0, z1, mats["wood"])
        x += step
    if vertical:
        z = z0
        while z <= z1:
            box("koshih", x0, x1, y + 0.04, y + 0.09, z - 0.022,
                z + 0.022, mats["wood"])
            z += step * 2.2


def build_noka(ring, outdir, tag):
    mats = build_mats("noka")
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    cx = (min(xs) + max(xs)) / 2
    cy = (min(ys) + max(ys)) / 2
    objs = []
    base_r = [(p[0] - cx, p[1] - cy) for p in ring]
    base = ring_prism("base", base_r, 0.0, 0.42, mats["stone"])
    solidify(base, -0.0)
    walls = ring_prism("walls", base_r, 0.42, 2.85, mats["wall"])
    solidify(walls, 0.12)
    objs += [base, walls]
    n = len(base_r)
    for i in range(n):
        a = base_r[i]
        b = base_r[(i + 1) % n]
        mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
        l = math.hypot(b[0] - a[0], b[1] - a[1]) or 1.0
        nx, ny = -(b[1] - a[1]) / l, (b[0] - a[0]) / l
        if (mx - cx) * nx + (my - cy) * ny < 0:
            nx, ny = -nx, -ny
        objs.append(box("post", mx - 0.07, mx + 0.07, my - 0.07,
                        my + 0.07, 0.42, 2.85, mats["wood"]))
        objs.append(box("lintel", 0, 0, 0, 0, 0, 0, mats["wood"])
                    if False else
                    box("lintel",
                        min(a[0], b[0]), max(a[0], b[0]),
                        min(a[1], b[1]) - 0.04, max(a[1], b[1]) + 0.04,
                        2.72, 2.85, mats["wood"]))
    roof, dims = gable_roof("roof", base_r, 2.95, 1.55, mats["roof"],
                            0.13, 0.5)
    objs.append(roof)
    x0, x1, y0, y1, zc, yr = dims
    ridge = ridge_cap(x0, x1, zc, yr, 0.19, 0.14, mats["roof"])
    objs.append(ridge)
    gable_fill("gable", base_r, 2.85, 1.55, 0.5, mats["wall"])
    for o in list(bpy.data.objects):
        if o.name.startswith("gable"):
            objs.append(o)
    barge_boards("barge", base_r, 2.85, 1.55, 0.5, mats["wood"])
    for o in list(bpy.data.objects):
        if o.name.startswith("barge"):
            objs.append(o)
    fy = max(ys) - cy
    eng = box("engawa", min(xs) - cx + 0.1, max(xs) - cx - 0.1,
              fy - 0.95, fy + 0.15, 0.42, 0.55, mats["wood"])
    objs.append(eng)
    ex = min(xs) - cx + 0.6
    while ex < max(xs) - cx - 0.3:
        objs.append(box("enb", ex - 0.05, ex + 0.05, fy - 0.88,
                        fy - 0.78, 0.55, 2.35, mats["wood"]))
        ex += 2.4
    hs = box("hisashi", min(xs) - cx - 0.35, max(xs) - cx + 0.35,
             fy - 1.35, fy + 0.2, 2.35, 2.42, mats["roof"])
    solidify(hs, 0.10)
    objs.append(hs)
    wx = min(xs) - cx + 1.6
    shoji_window("win1", wx, fy + 0.02, 1.15, 2.15, 1.15, mats, 'x')
    for o in list(bpy.data.objects):
        if o.name.startswith("win1"):
            objs.append(o)
    shoji_window("win2", wx + 3.2, fy + 0.02, 1.15, 2.15, 1.15, mats, 'x')
    for o in list(bpy.data.objects):
        if o.name.startswith("win2"):
            objs.append(o)
    dx = (min(xs) + max(xs)) / 2 - cx + 0.4
    objs.append(box("door", dx - 0.5, dx + 0.5, fy + 0.02, fy + 0.08,
                    0.55, 2.0, mats["wood"]))
    objs = merge_by_material(objs, tag)
    for o in objs:
        uv_and_bake(o, o.name)
    export(objs, os.path.join(outdir, tag + ".glb"))
    for d, v in (("front34", (0.8, 0.75, 0.5)), ("front", (0, 1, 0.28)),
                 ("side", (1.0, 0.35, 0.28))):
        render_view(bpy.context.scene, objs,
                    "%s_%s.png" % (tag, d), outdir, v)
    return objs


def build_kaya(ring, outdir, tag):
    mats = build_mats("kaya")
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    cx = (min(xs) + max(xs)) / 2
    cy = (min(ys) + max(ys)) / 2
    base_r = [(p[0] - cx, p[1] - cy) for p in ring]
    objs = []
    base = ring_prism("base", base_r, 0.0, 0.55, mats["stone"])
    walls = ring_prism("walls", base_r, 0.55, 2.75, mats["wall"])
    solidify(walls, 0.12)
    objs += [base, walls]
    roof, dims = gable_roof("roof", base_r, 2.80, 2.35, mats["roof"],
                            0.42, 0.85)
    objs.append(roof)
    x0, x1, y0, y1, zc, yr = dims
    import mathutils as mu
    cyl = bpy.data.meshes.new("ridgec")
    seg = 12
    rr = 0.34
    verts = []
    for k in range(seg):
        a = 2 * math.pi * k / seg
        verts.append((x0 - 0.15, zc + rr * math.cos(a),
                      yr - 0.1 + rr * math.sin(a)))
    for k in range(seg):
        a = 2 * math.pi * k / seg
        verts.append((x1 + 0.15, zc + rr * math.cos(a),
                      yr - 0.1 + rr * math.sin(a)))
    faces = []
    for k in range(seg):
        j = (k + 1) % seg
        faces.append((k, j, seg + j, seg + k))
    rc = obj_from("ridgec", verts, faces, mats["roof"])
    shade_smooth_auto(rc)
    objs.append(rc)
    bx = x0 + 0.7
    while bx < x1 - 0.2:
        objs.append(box("bind", bx - 0.06, bx + 0.06, zc - 0.62,
                        zc + 0.62, yr - 0.16, yr + 0.3, mats["wood"]))
        bx += 1.5
    gable_fill("gable", base_r, 2.75, 2.35, 0.85, mats["wall"])
    for o in list(bpy.data.objects):
        if o.name.startswith("gable"):
            objs.append(o)
    fy = max(ys) - cy
    shoji_window("win1", min(xs) - cx + 1.5, fy + 0.02, 1.2, 2.0, 0.9,
                 mats, 'x')
    for o in list(bpy.data.objects):
        if o.name.startswith("win1"):
            objs.append(o)
    dx = cx + 0.3
    objs.append(box("door", dx - 0.45, dx + 0.45, fy + 0.02, fy + 0.08,
                    0.55, 1.95, mats["wood"]))
    objs = merge_by_material(objs, tag)
    for o in objs:
        uv_and_bake(o, o.name)
    export(objs, os.path.join(outdir, tag + ".glb"))
    for d, v in (("front34", (0.8, 0.75, 0.5)), ("front", (0, 1, 0.28)),
                 ("side", (1.0, 0.35, 0.28))):
        render_view(bpy.context.scene, objs,
                    "%s_%s.png" % (tag, d), outdir, v)
    return objs


def build_machiya(ring, outdir, tag):
    mats = build_mats("machiya")
    xs = [p[0] for p in ring]
    ys = [p[1] for p in ring]
    cx = (min(xs) + max(xs)) / 2
    cy = (min(ys) + max(ys)) / 2
    base_r = [(p[0] - cx, p[1] - cy) for p in ring]
    objs = []
    base = ring_prism("base", base_r, 0.0, 0.45, mats["stone"])
    g1 = ring_prism("floor1", base_r, 0.45, 2.85, mats["wall"])
    solidify(g1, 0.12)
    objs += [base, g1]
    fy = max(ys) - cy
    x0f = min(xs) - cx + 0.2
    x1f = max(xs) - cx - 0.2
    koshi_lattice(x0f, x1f, fy + 0.04, 0.75, 2.45, mats)
    for o in list(bpy.data.objects):
        if o.name.startswith("koshi"):
            o.data.materials.clear()
            o.data.materials.append(mats["wood"])
            objs.append(o)
    g2 = ring_prism("floor2", base_r, 2.85, 5.45, mats["wall"])
    solidify(g2, 0.12)
    objs.append(g2)
    objs.append(box("hairail", x0f, x1f, fy - 0.04, fy + 0.10,
                    2.72, 2.90, mats["wood"]))
    wx = x0f + 1.2
    while wx < x1f - 0.6:
        shoji_window("upwin", wx, fy + 0.02, 3.35, 4.55, 0.85, mats, 'x')
        wx += 2.2
    for o in list(bpy.data.objects):
        if o.name.startswith("upwin"):
            objs.append(o)
    objs.append(box("door", cx - 0.5, cx + 0.5, fy + 0.02, fy + 0.08,
                    0.55, 2.1, mats["wood"]))
    roof, dims = gable_roof("roof", base_r, 5.55, 1.35, mats["roof"],
                            0.13, 0.5)
    objs.append(roof)
    x0, x1, y0, y1, zc, yr = dims
    objs.append(ridge_cap(x0, x1, zc, yr, 0.18, 0.13, mats["roof"]))
    gable_fill("gable", base_r, 5.45, 1.35, 0.5, mats["wall"])
    for o in list(bpy.data.objects):
        if o.name.startswith("gable"):
            objs.append(o)
    objs = merge_by_material(objs, tag)
    for o in objs:
        uv_and_bake(o, o.name)
    export(objs, os.path.join(outdir, tag + ".glb"))
    for d, v in (("front34", (0.8, 0.75, 0.5)), ("front", (0, 1, 0.28)),
                 ("side", (1.0, 0.35, 0.28))):
        render_view(bpy.context.scene, objs,
                    "%s_%s.png" % (tag, d), outdir, v)
    return objs


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else "/tmp/minka3"
    os.makedirs(outdir, exist_ok=True)
    wanted = [a for a in sys.argv[2:]
              if a in ("noka", "kaya", "machiya")] or list(SIZE)
    sc = new_scene()
    for tag in wanted:
        way_id, levels = SIZE[tag]
        pts, tags = load_footprint(way_id)
        ring = to_frame(pts)
        if polygon_area(ring) < 0:
            ring.reverse()
        if tag == "noka":
            objs = build_noka(ring, outdir, tag)
        elif tag == "kaya":
            objs = build_kaya(ring, outdir, tag)
        else:
            objs = build_machiya(ring, outdir, tag)
        tris = sum(len(o.data.polygons) for o in objs)
        print("%s: %d caras, %d objetos, %s"
              % (tag, tris, len(objs),
                 tags.get("building", "?")))
        for o in objs:
            bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()
