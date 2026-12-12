#!/usr/bin/env python3
"""Ingesta de props de calle JP (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_env):
  - "Utility Pole (PBR)" SLASH-RENDAR
    (uid 92f4d3b0ef38472d8c1c62a28fe15135), x0.02 (454.5 -> 9.09 m).
  - "Japanese Traffic Light" afx_cgmotion
    (uid 3e35c76a6ee24d759e39edc2f90677e1), escala real (7.0 m).
  - "Japan post box" exiS7-Gs (uid ed30f71494e44801bb18cb5aeddcddf6),
    escala real (2.81 m).
  - "Japanese Street Props" alienkatgames
    (uid fc52f80909ba466c8b786bb2dada5dab), kit de 29 mallas; se separa
    por prefijo de nombre (antes de "_<material>_0") en props individuales.

Convencion de props: origen = base en el suelo, centro x=0/y=0, arriba
= +Z, materiales y UVs originales conservados.

  blender -b --factory-startup -P tools/cars/ingesta_calle.py
"""
import bpy
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_env"
OUT = os.path.join(ROOT, "assets", "decor", "calle")


def load(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    bpy.ops.object.select_all(action="DESELECT")
    obs = [o for o in bpy.data.objects if o.type == "MESH"]
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]
    for o in obs:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return obs


def export_piece(name, obs, scale=1.0):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    import bmesh
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.verify()
    for ob in obs:
        me = ob.data
        if not me.uv_layers:
            continue
        uvl = me.uv_layers[0]
        for p in me.polygons:
            vs = [bm.verts.new((me.vertices[i].co[0] * scale,
                                me.vertices[i].co[1] * scale,
                                me.vertices[i].co[2] * scale))
                  for i in p.vertices]
            uvs = [uvl.data[li].uv for li in p.loop_indices]
            try:
                f = bm.faces.new(vs)
            except ValueError:
                continue
            for src_m in me.materials:
                if src_m is not None:
                    if mesh.materials.get(src_m.name) is None:
                        mesh.materials.append(src_m)
                    f.material_index = list(mesh.materials).index(src_m)
                    break
            for j, loop in enumerate(f.loops):
                if j < len(uvs):
                    loop[uv_layer].uv = uvs[j]
    bm.normal_update()
    bm.to_mesh(mesh)
    if not mesh.materials:
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        bsdf = m.node_tree.nodes.get("Principled BSDF")
        if bsdf:
            bsdf.inputs["Base Color"].default_value = (0.8, 0.8, 0.8, 1.0)
        mesh.materials.append(m)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    from mathutils import Vector
    lo = min((obj.matrix_world @ Vector(c)).z for c in obj.bound_box)
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    cx = (min(xs) + max(xs)) / 2
    cy = (min(ys) + max(ys)) / 2
    for v in obj.data.vertices:
        v.co.z -= lo
        v.co.x -= cx
        v.co.y -= cy
    obj.data.update()
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True,
                              export_format="GLB")
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    zs = [v.co.z for v in obj.data.vertices]
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    print("PIEZA %s tris=%d d=(%.3f,%.3f,%.3f) mats=%d" % (
        name, tris, max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs),
        len(mesh.materials)))


def slug(s):
    s = s.strip().lower()
    s = re.sub(r"[^a-z0-9]+", "-", s).strip("-")
    return s


export_piece("poste-electrico", load(os.path.join(SRC, "pole", "scene.gltf")),
             scale=9.09 / 454.532)
export_piece("semaforo-jp", load(os.path.join(SRC, "semJP", "scene.gltf")))
export_piece("buzon-jp", load(os.path.join(SRC, "buzon", "scene.gltf")))

kit = load(os.path.join(SRC, "propsJP", "scene.gltf"))
grupos = {}
for ob in kit:
    m = re.match(r"(.+?)_[A-Za-z0-9# ]+_0$", ob.name)
    pref = m.group(1) if m else ob.name
    grupos.setdefault(slug(pref), []).append(ob)
for pref, obs in sorted(grupos.items()):
    export_piece("calle-" + pref, obs)

print("INGESTA_CALLE_OK")
