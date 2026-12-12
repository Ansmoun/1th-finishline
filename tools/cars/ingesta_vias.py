#!/usr/bin/env python3
"""Ingesta de guardarrayas GLB (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_vias),
ya sondadas el 2026-12-12 (nota en docs/INVENTARIO-ASSETS-NECESARIOS.md):
  - "Parapet Guardrail Unit" teroker01
    (uid b2a5382fdfdf46c0ac403c45986abbbe), segmento 2.80x0.55x1.12 m.
  - "GuardRail and Terminal" xplanepilot
    (uid 693dee3dc6a1495f90ab0ba1f8237cb4), W-beam 4.00 m + terminal
    0.97 m, 2 mallas separadas.

El juego ya tiene guardarraya procedural en src/japon.c C3 (kRailT/
kRailY); estos GLB son SOLO alternativas instanciables con textura si el
admin las prefiere. Origen = base en el suelo, centro x=0/y=0, arriba
= +Z, materiales y UVs originales conservados.

  blender -b --factory-startup -P tools/cars/ingesta_vias.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_vias"
OUT = os.path.join(ROOT, "assets", "decor", "vias")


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


export_piece("guardarraya-parapet",
             load(os.path.join(SRC, "parapet", "scene.gltf")))
wbeam = load(os.path.join(SRC, "wbeam", "scene.gltf"))
rail = max(wbeam, key=lambda o: len(o.data.polygons))
terminal = [o for o in wbeam if o is not rail]
export_piece("guardarraya-wbeam", [rail])
export_piece("guardarraya-terminal", terminal)

print("INGESTA_VIAS_OK")
