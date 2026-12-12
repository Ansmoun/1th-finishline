#!/usr/bin/env python3
"""Ingesta de bumpers/parachoques y alerones Lancer VI (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_bump):
  - "Silvia S14 Supermade front bumper" yan555_ (uid 25b6332ec4444f4fbda02807a5b07b74)
  - "Body kit car Mitsubishi Lancer VI Bumper" Oppenheimer (uid 89b4c0ed6de849228faba8641cc36d5a)
  - "Body kit Mitsubishi Lancer VI Spoiler" Oppenheimer (uid d0946ffef98a4f50bb7db2142308dea5)
  - "Rear bumper of the electric car Dubina Evo" anton.dubina (uid 80e335ec581243688dc27faceb5a01a6)
  - "2014-15 Toyota Innova G/V Luxury 2.0 Rear Kit" iwak.rebus (uid db9ede68aaec4b2a90f065aa1acffd5f)

Convencion de piezas (misma de alerones): origen = punto de montaje,
centro x=0, base z=0, profundidad centrada; material unico plano blanco
(pintable por tinte del motor). El S14 viene a 50k tris -> decimado 0.30.

  blender -b --factory-startup -P tools/cars/split_bumpers.py
"""
import bpy
import bmesh
import os
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_bump"
OUT_B = os.path.join(ROOT, "assets", "tuning", "bumpers")
OUT_A = os.path.join(ROOT, "assets", "tuning", "alerones")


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


def export_piece(name, verts_faces, out_dir, scale=1.0, decim=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    bm = bmesh.new()
    for poly in verts_faces:
        vs = [bm.verts.new((p[0] * scale, p[1] * scale, p[2] * scale))
              for p in poly]
        try:
            bm.faces.new(vs)
        except ValueError:
            pass
    bm.normal_update()
    bm.to_mesh(mesh)
    mesh.materials.clear()
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (0.8, 0.8, 0.8, 1.0)
        bsdf.inputs["Roughness"].default_value = 0.6
        bsdf.inputs["Metallic"].default_value = 0.0
    mesh.materials.append(m)
    if decim:
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_add(type="DECIMATE")
        obj.modifiers["Decimate"].ratio = decim
        bpy.ops.object.modifier_apply(modifier="Decimate")
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    lo = min((obj.matrix_world @ __import__("mathutils").Vector(c)).z
             for c in obj.bound_box)
    xs0 = [v.co.x for v in obj.data.vertices]
    ys0 = [v.co.y for v in obj.data.vertices]
    cx = (min(xs0) + max(xs0)) / 2
    cy = (min(ys0) + max(ys0)) / 2
    for v in obj.data.vertices:
        v.co.z -= lo
        v.co.y -= cy
        v.co.x -= cx
    obj.data.update()
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True,
                              export_format="GLB")
    zs = [v.co.z for v in obj.data.vertices]
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    print("PIEZA %s tris=%d d=(%.3f,%.3f,%.3f) x[%.3f..%.3f] z[%.3f..%.3f]"
          % (name, tris, max(xs) - min(xs), max(ys) - min(ys),
             max(zs) - min(zs), min(xs), max(xs), min(zs), max(zs)))


def polys_of(ob):
    return [[tuple(ob.data.vertices[i].co) for i in p.vertices] for p in ob.data.polygons]


def main():
    # --- S14 Supermade (1 malla, 50k -> decimado 0.30, escala x1.56)
    obs = load(os.path.join(SRC, "s14supermade", "scene.gltf"))
    ob = obs[0]
    print("S14 tris=%d" % len(ob.data.polygons))
    export_piece("bumper-s14-supermade", polys_of(ob), OUT_B,
                 scale=1.56, decim=0.30)

    # --- Lancer VI: 3 bumpers delanteros (8.84 ancho -> x0.20 = 1.77 m)
    obs = load(os.path.join(SRC, "evo6bumper", "scene.gltf"))
    for i, ob in enumerate(sorted(obs, key=lambda o: o.name)):
        export_piece("bumper-evo6-%s" % "abc"[i], polys_of(ob), OUT_B,
                     scale=0.20)

    # --- Lancer VI: 4 alerones (3.88 ancho -> x0.39 = 1.51 m)
    obs = load(os.path.join(SRC, "evo6spoiler", "scene.gltf"))
    for i, ob in enumerate(sorted(obs, key=lambda o: o.name)):
        export_piece("aleron-evo6-%s" % "abcd"[i], polys_of(ob), OUT_A,
                     scale=0.39)

    # --- Trasero universal Dubina (2.08 ancho -> x0.83 = 1.73 m)
    obs = load(os.path.join(SRC, "rear_dubina", "scene.gltf"))
    allf = []
    for ob in obs:
        allf += polys_of(ob)
    export_piece("bumper-rear-universal", allf, OUT_B, scale=0.83)

    # --- Rear kit universal Innova (43.4 ancho -> x0.04 = 1.74 m)
    obs = load(os.path.join(SRC, "rear_innova", "scene.gltf"))
    allf = []
    for ob in obs:
        allf += polys_of(ob)
    export_piece("rear-kit-universal", allf, OUT_B, scale=0.04)


main()
print("SPLIT_BUMPERS_OK")
