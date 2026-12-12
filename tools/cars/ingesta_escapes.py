#!/usr/bin/env python3
"""Ingesta de escapes universales (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_esc):
  - "Exhaust TG001" terllok (uid dd706ea7b23546fa9250a006fbc95424),
    escala real (0.13x0.44x0.13 m).
  - "Drift/Sport Exhaust" corych (uid a225264a80324db4958695aecf72e344),
    escala cm (485 cm de largo) -> x0.01.
  - "Muffler" anrico.opperman (uid 12ead37382b047328896c3995db4e480),
    escala mm (11 mm) -> x100.

Convencion de piezas (misma de bumpers/alerones/interior): origen = punto
de montaje, centro x=0, base z=0, profundidad centrada, material unico
plano blanco pintable.

  blender -b --factory-startup -P tools/cars/ingesta_escapes.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_esc"
OUT = os.path.join(ROOT, "assets", "tuning", "escapes")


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


obs = load(os.path.join(SRC, "tg001", "scene.gltf"))
export_piece("escape-tg001", obs, scale=1.0)

obs = load(os.path.join(SRC, "drift", "scene.gltf"))
export_piece("escape-drift", obs, scale=0.01)

obs = load(os.path.join(SRC, "muffop", "scene.gltf"))
export_piece("escape-muffler", obs, scale=100.0)

print("INGESTA_ESCAPES_OK")
