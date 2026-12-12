#!/usr/bin/env python3
"""Extraccion de las 5 celdas restantes del pack de rines DevPoly3D
(BRAVO 2026-12-12; las celdas a-e ya se integraron en el hito 2).

Fuente Sketchfab CC-BY: "Car Wheels Pack - 10 Unique Rim Designs"
DevPoly3D (uid 286627b6ee2a4c09ad3e008713f2daa6), grilla 5x2 en el
plano X-Z (columnas por x, filas por z). Cada celda = 1 set de rueda
completa (Rubber/Rims/DarkRims/BreakPlate/Break).

Salida: assets/tuning/rines/rin-devpoly-{f..j}.glb en la misma
convencion que a-e: pivote en el centro, eje del axle = X, plano Y-Z,
ancho normalizado a 0.6 m, 5 materiales originales.

  blender -b --factory-startup -P tools/cars/split_rines2.py
"""
import bpy
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = "/tmp/sf_rines/devpoly/scene.gltf"
OUT = os.path.join(ROOT, "assets", "tuning", "rines")

# centros de columna (x) y de fila (z) medidos por sonda
COLS = [-11.4, -4.0, 3.3, 10.5, 17.0]
ROW_Z = {1: 9.37, 2: 2.75}
# celdas ya integradas (col,row) -> no re-extraer
HECHAS = {(0, 1), (1, 1), (2, 2), (3, 1), (4, 2)}
LETRAS = {(0, 2): "f", (1, 2): "g", (2, 1): "h", (3, 2): "i", (4, 1): "j"}


def col_of(x):
    return min(range(5), key=lambda i: abs(x - COLS[i]))


def row_of(z):
    return 1 if z > 6.0 else 2


def export(name, faces_mats):
    import bmesh
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    bm = bmesh.new()
    mats = []
    for verts, uvs, mat in faces_mats:
        vs = [bm.verts.new(v) for v in verts]
        try:
            f = bm.faces.new(vs)
        except ValueError:
            continue
        if mat.name not in [m.name for m in mats]:
            mats.append(mat)
        f.material_index = mats.index(mat)
        uvl = bm.loops.layers.uv.verify()
        for j, loop in enumerate(f.loops):
            if j < len(uvs):
                loop[uvl].uv = uvs[j]
    bm.normal_update()
    bm.to_mesh(mesh)
    for m in mats:
        m.use_nodes = True
        for n in list(m.node_tree.nodes):
            if n.type == "TEX_IMAGE":
                m.node_tree.nodes.remove(n)
        bsdf = m.node_tree.nodes.get("Principled BSDF")
        if bsdf is None:
            bsdf = m.node_tree.nodes.new("ShaderNodeBsdfPrincipled")
            out = m.node_tree.nodes.get("Material Output")
            m.node_tree.links.new(bsdf.outputs[0], out.inputs["Surface"])
        bsdf.inputs["Metallic"].default_value = 0.0
        mesh.materials.append(m)
    xs = [v.co.x for v in obj.data.vertices]
    s = 0.6 / (max(xs) - min(xs))
    for v in obj.data.vertices:
        v.co.x *= s
        v.co.y *= s
        v.co.z *= s
    obj.data.update()
    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    zs = [v.co.z for v in obj.data.vertices]
    cx, cy, cz = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, (min(zs) + max(zs)) / 2
    for v in obj.data.vertices:
        v.co.x -= cx
        v.co.y -= cy
        v.co.z -= cz
    obj.data.update()
    path = os.path.join(OUT, name + ".glb")
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True,
                              export_format="GLB")
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    print("RIN %s tris=%d mats=%d" % (name, tris, len(mesh.materials)))


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
bpy.ops.object.select_all(action="DESELECT")
grupos = {}
for o in bpy.data.objects:
    if o.type != "MESH" or not o.data.uv_layers:
        continue
    me = o.data
    uvl = me.uv_layers[0]
    mat = next((m for m in me.materials if m is not None), None)
    for p in me.polygons:
        ws = [o.matrix_world @ me.vertices[i].co for i in p.vertices]
        key = (col_of(sum(w.x for w in ws) / len(ws)),
               row_of(sum(w.z for w in ws) / len(ws)))
        faces = grupos.setdefault(key, [])
        faces.append(([(w.x, w.y, w.z) for w in ws],
                      [tuple(uvl.data[li].uv) for li in p.loop_indices],
                      mat))

for key in sorted(LETRAS, key=lambda k: LETRAS[k]):
    if key in HECHAS:
        continue
    export("rin-devpoly-" + LETRAS[key], grupos.get(key, []))

print("SPLIT_RINES2_OK")
