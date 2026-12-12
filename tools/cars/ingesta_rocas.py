#!/usr/bin/env python3
"""Ingesta de acantilados low-poly (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_rocas):
  - "Cliff" bumstrum (uid 082da1166a814c6e9c9e6c1b38159e4e), x0.01
    (2534x2747x1031 cm -> 25.3x27.5x10.3 m).
  - "Low Poly Rock Cliffs" navebackwards
    (uid f43822b6eead40a2b977e8d0fa8ec757), kit de 6 acantilados
    (Cliff01-06) a escala real, separados por malla.
  - "Low Poly Cliff" berkay.tari (uid e8b18bbc821a471e8f5fd6425dc27616),
    escala real (11.3x13.7x9.0 m).

Origen = base en el suelo, centro x=0/y=0, arriba = +Z, materiales y
UVs originales conservados.

  blender -b --factory-startup -P tools/cars/ingesta_rocas.py
"""
import bpy
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_rocas"
OUT = os.path.join(ROOT, "assets", "decor", "rocas")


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


export_piece("acantilado-a", load(os.path.join(SRC, "cliff1", "scene.gltf")),
             scale=0.01)
export_piece("acantilado-b", load(os.path.join(SRC, "cliff2", "scene.gltf")))
kit = load(os.path.join(SRC, "cliffs", "scene.gltf"))
for i, ob in enumerate(sorted(kit, key=lambda o: min(v.co.y for v in o.data.vertices))):
    m = re.search(r"Cliff(\d+)", ob.name)
    n = m.group(1) if m else str(i + 1)
    export_piece("acantilado-c" + n, [ob])

print("INGESTA_ROCAS_OK")
