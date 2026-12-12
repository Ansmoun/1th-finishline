#!/usr/bin/env python3
"""Ingesta de capos con toma de aire (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_hood):
  - "Rodriguez0258 Hood Scoop" KaiRod (uid fe81c578badf4e5d9dfebbe8cee08c25).
  - "0259 Hood Scoop" 142026 (uid 8f94e8036fbf438aae625d0e94337cbe).
  - "Putch0273 Hood Scoop" 134703 (uid ee9590ff2b62498282376c062232e2b1).

Las tres traen planos de suelo basura (bbox plano, dz ~ 0) que se
descartan. Escala normalizada: la dimension maxima de la geometria
util -> 1.2 m (capo o toma grande). Veredicto de tamano final para el
admin via laminas.

Convencion de piezas (misma de bumpers/alerones/interior/escapes):
origen = punto de montaje, centro x=0, base z=0, material unico plano
blanco pintable.

  blender -b --factory-startup -P tools/cars/ingesta_capos.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_hood"
OUT = os.path.join(ROOT, "assets", "tuning", "capos")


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


def drop_planes(obs):
    main = max(obs, key=lambda ob: len(ob.data.polygons))
    mx = [v.co.x for v in main.data.vertices]
    my = [v.co.y for v in main.data.vertices]
    mz = [v.co.z for v in main.data.vertices]
    ref = max(max(mx) - min(mx), max(my) - min(my), max(mz) - min(mz))
    keep = []
    for ob in obs:
        xs = [v.co.x for v in ob.data.vertices]
        ys = [v.co.y for v in ob.data.vertices]
        zs = [v.co.z for v in ob.data.vertices]
        d = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
        m = max(d)
        if m <= 0 or min(d) < 0.01 * m or (ob is not main and m > 1.4 * ref):
            print("PLANO_DESCARTADO %s d=(%.3f,%.3f,%.3f)" % (ob.name, *d))
            continue
        keep.append(ob)
    return keep


def main_scale(obs, target=1.2):
    m = 0.0
    for ob in obs:
        xs = [v.co.x for v in ob.data.vertices]
        ys = [v.co.y for v in ob.data.vertices]
        zs = [v.co.z for v in ob.data.vertices]
        m = max(m, max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
    return target / m if m > 0 else 1.0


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


for key, name in (("scoop_a", "capo-scoop-a"),
                  ("scoop_b", "capo-scoop-b"),
                  ("scoop_c", "capo-scoop-c")):
    obs = drop_planes(load(os.path.join(SRC, key, "scene.gltf")))
    s = main_scale(obs)
    print("ESCALA %s x%.4f" % (key, s))
    export_piece(name, obs, scale=s)

print("INGESTA_CAPOS_OK")
