#!/usr/bin/env python3
"""Ingesta de 5 alerones universales (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, en /tmp/sf_aler):
  - "Universal Custom Car Spoiler" JollyFox (uid bdbc8cc1ab344e59beba76c76184a11a),
    escala real (1.66x0.48x0.42 m), 508 tris.
  - "Universal Spoiler 1" the_86_guy (uid 5e118ed64b6b4cdb9b5a2931c06a0bc4),
    escala real (1.46x0.35x0.29 m), 1808 tris.
  - "Universal Spoiler 2" the_86_guy (uid d5ba2afc8faa496d95b64cb985b94a69),
    escala real (1.62x0.36x0.38 m), 3072 tris.
  - "Porsche GT3RS Spoiler" jessehuggan70 (uid fe126d37ddeb4dcb86b2be94e4dfdbf6),
    x0.138 (11.59 -> 1.60 m), 1416 tris.
  - "Big Country Labs Style Spoiler Wing" Socksthecat
    (uid a0e040a6c7aa40babe210e9e7637a846), x0.237 (6.76 -> 1.60 m), 5638 tris.

Convencion de piezas (misma de alerones Evo VI): origen = punto de
montaje, centro x=0, base z=0, profundidad centrada, material unico
plano blanco pintable.

  blender -b --factory-startup -P tools/cars/ingesta_alerones2.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_aler"
OUT = os.path.join(ROOT, "assets", "tuning", "alerones")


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
    allf = []
    for ob in obs:
        allf += [[tuple(ob.data.vertices[i].co) for i in p.vertices]
                 for p in ob.data.polygons]
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    import bmesh
    bm = bmesh.new()
    for poly in allf:
        vs = [bm.verts.new((p[0] * scale, p[1] * scale, p[2] * scale))
              for p in poly]
        try:
            bm.faces.new(vs)
        except ValueError:
            pass
    bm.normal_update()
    bm.to_mesh(mesh)
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (0.8, 0.8, 0.8, 1.0)
        bsdf.inputs["Roughness"].default_value = 0.6
        bsdf.inputs["Metallic"].default_value = 0.0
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
    print("PIEZA %s tris=%d d=(%.3f,%.3f,%.3f)" % (
        name, tris, max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)))


jobs = (
    ("jolly", "aleron-jolly", 1.0),
    ("uni1", "aleron-uni1", 1.0),
    ("uni2", "aleron-uni2", 1.0),
    ("gt3rs", "aleron-gt3rs", 1.60 / 11.589),
    ("bcl", "aleron-bcl", 1.60 / 6.758),
)
for key, name, scale in jobs:
    obs = load(os.path.join(SRC, key, "scene.gltf") if
               os.path.exists(os.path.join(SRC, key, "scene.gltf")) else
               os.path.join(SRC, key, "model.glb"))
    export_piece(name, obs, scale=scale)

print("INGESTA_ALERONES2_OK")
