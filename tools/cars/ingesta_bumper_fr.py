#!/usr/bin/env python3
"""Ingesta de parachoques delantero+trasero "Front And Rear Bumper 3d"
(BRAVO 2026-12-12).

Fuente Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_bump2):
  - "Front And Rear Bumper 3d" rice129 (uid a846c978fad34ab3944acbde93dadaec).
  Trae 2 mallas (frontal y trasero) lado a lado; se separan en 2 GLB.
  Escala: ancho 12.85 -> 1.70 m (ancho de coche).

Convencion de piezas: origen = punto de montaje, centro x=0, base z=0,
material unico plano blanco pintable.

  blender -b --factory-startup -P tools/cars/ingesta_bumper_fr.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_bump2/frear/scene.gltf"
OUT = os.path.join(ROOT, "assets", "tuning", "bumpers")
SCALE = 1.70 / 12.85


def export_piece(name, ob, scale=1.0):
    allf = [[tuple(ob.data.vertices[i].co) for i in p.vertices]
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
    path = os.path.join(OUT, name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True,
                              export_format="GLB")
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    zs = [v.co.z for v in obj.data.vertices]
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    print("PIEZA %s tris=%d d=(%.3f,%.3f,%.3f)" % (
        name, tris, max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)))


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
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

front = min(obs, key=lambda o: min(v.co.y for v in o.data.vertices))
rear = max(obs, key=lambda o: max(v.co.y for v in o.data.vertices))
export_piece("bumper-front-frear", front, SCALE)
export_piece("bumper-rear-frear", rear, SCALE)
print("INGESTA_BUMPER_FR_OK")
