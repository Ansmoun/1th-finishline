#!/usr/bin/env python3
"""Ingesta de clutter para taller/calle (BRAVO 2026-12-12).

Fuentes Sketchfab CC-BY (descarga del admin, glTF zip en /tmp/sf_clut):
  - "Racetrack tire stack standard (v2)" mira9
    (uid 65cc7bcf581646a3bc42cf31d0580bcb), escala real (0.72x0.72x0.94 m).
  - "Rusty and Oil Stained Oil Barrel" sunboxgames
    (uid c879b42696634752892c7f5e747c4ae4), escala real (0.72x0.64x1.00 m).
  - "Toolbox" roughdominator (uid 7cbe6ce8acc4422dbdd2c00ae5f6d370),
    x0.61 (1.63 -> 1.00 m de alto, tamano de mueble de taller).
  - "Pile of Trash and Garbage - 3 Piece Set" sunboxgames
    (uid a441c0d002bc49a59237f8003b5a7eb8), escala real; 3 pilas separadas.
  - "Game Ready Japanese Small Vertical Neon Sign" alexbescg
    (uid 5849c107ecb7472bb1eef028f5b97f0d), x0.0292 (102.8 -> 3.0 m de alto).

Convencion de props: origen = base en el suelo, centro x=0/y=0, arriba
= +Z, material/textura original conservada cuando trae.

  blender -b --factory-startup -P tools/cars/ingesta_clutter.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_clut"
OUT = os.path.join(ROOT, "assets", "decor", "clutter")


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
    for ob in obs:
        me = ob.data
        if not me.uv_layers:
            continue
        uvl = me.uv_layers[0]
        uv_layer = bm.loops.layers.uv.verify()
        mat = None
        for src_m in me.materials:
            if src_m is not None:
                mat = src_m
                break
        for p in me.polygons:
            vs = []
            uvs = []
            for i in p.vertices:
                vs.append(bm.verts.new((me.vertices[i].co[0] * scale,
                                        me.vertices[i].co[1] * scale,
                                        me.vertices[i].co[2] * scale)))
            for li in p.loop_indices:
                uvs.append(uvl.data[li].uv)
            try:
                f = bm.faces.new(vs)
            except ValueError:
                continue
            if mat is not None and mesh.materials.get(mat.name) is None:
                mesh.materials.append(mat)
            if mat is not None:
                f.material_index = list(mesh.materials).index(mat)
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


export_piece("pila-llantas", load(os.path.join(SRC, "tires", "scene.gltf")))
export_piece("bidon-rustido", load(os.path.join(SRC, "barrel", "scene.gltf")))
export_piece("caja-herramientas",
             load(os.path.join(SRC, "toolbox", "scene.gltf")), scale=0.61)
trash = load(os.path.join(SRC, "trash", "scene.gltf"))
for i, ob in enumerate(sorted(trash, key=lambda o: min(v.co.x for v in o.data.vertices))):
    export_piece("basura-%02d" % (i + 1), [ob])
export_piece("letrero-neon", load(os.path.join(SRC, "neon", "scene.gltf")),
             scale=3.0 / 102.772)

print("INGESTA_CLUTTER_OK")
