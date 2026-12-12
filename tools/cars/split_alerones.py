#!/usr/bin/env python3
"""Separador de alerones GLB (BRAVO, orden admin 2026-12-12 pm).

Los kits de DevPoly3D y BCL venian como UNA malla con varios alerones y
soportes entremezclados, y tuning.c los montaba TODOS a la vez. Este
script separa cada aleron a su propio GLB (1 ala + 1 par de soportes,
origen en la base de los soportes, z=0), verificando por sondas:

  blender -b --factory-startup -P tools/cars/split_alerones.py

Salida: assets/tuning/alerones/aleron-gt-{alto,medio,bajo,cuello,plano}.glb
        assets/tuning/alerones/aleron-devpoly-{a,b,c}.glb
Reporte numerico por stdout; el veredicto estetico es del admin.
"""
import bpy
import bmesh
import os
import sys
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "assets", "tuning", "alerones")


def islands_of(ob):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    seen = set()
    out = []
    for v in bm.verts:
        if v.index in seen:
            continue
        stack = [v]
        comp = [v]
        seen.add(v.index)
        while stack:
            w = stack.pop()
            for e in w.link_edges:
                o = e.other_vert(w)
                if o.index not in seen:
                    seen.add(o.index)
                    stack.append(o)
                    comp.append(o)
        faces = []
        fs = set()
        for v in comp:
            for p in v.link_faces:
                if p.index not in fs:
                    fs.add(p.index)
                    faces.append((tuple((ob.matrix_world @ vv.co).copy() for vv in p.verts),
                                  p.material_index))
        if not faces:
            continue
        ws = [ob.matrix_world @ v.co for v in comp]
        lo = Vector((min(w.x for w in ws), min(w.y for w in ws), min(w.z for w in ws)))
        hi = Vector((max(w.x for w in ws), max(w.y for w in ws), max(w.z for w in ws)))
        out.append({"faces": faces, "lo": lo, "hi": hi,
                    "tris": sum(len(poly) - 2 for poly, _mi in faces),
                    "cx": (lo.x + hi.x) / 2})
    return out


def export_variant(name, islands, mat, shift_z=True):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    bm = bmesh.new()
    for isl in islands:
        dz = isl.get("dz", 0.0)
        for poly, _mi in isl["faces"]:
            vs = [bm.verts.new((w[0], w[1], w[2] + dz)) for w in poly]
            try:
                f = bm.faces.new(vs)
                f.material_index = 0
            except ValueError:
                pass
    bm.normal_update()
    bm.to_mesh(mesh)
    mesh.materials.clear()
    mesh.materials.append(mat)

    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    lo = min((obj.matrix_world @ Vector(c)).z for c in obj.bound_box)
    for v in obj.data.vertices:
        v.co.z -= lo
    obj.data.update()

    path = os.path.join(OUT, name + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True, export_format="GLB")
    lo2 = min((obj.matrix_world @ Vector(c)).z for c in obj.bound_box)
    hi2 = max((obj.matrix_world @ Vector(c)).z for c in obj.bound_box)
    xs = [v.co.x for v in obj.data.vertices]
    print("VARIANT %s tris=%d z=%.3f..%.3f centro_x=%.3f" % (
        name, len(obj.data.polygons), lo2, hi2, sum(xs) / len(xs)))
    return path


def run(src, variants):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=src)
    ob = [o for o in bpy.data.objects if o.type == "MESH"][0]
    mat = ob.data.materials[0] if ob.data.materials else None
    isl = islands_of(ob)
    for vname, fn in variants:
        sel = []
        for i in isl:
            r = fn(i, isl)
            if r is None or r is False:
                continue
            if r is True:
                sel.append(dict(i))
            else:
                d = dict(i)
                d["dz"] = r
                sel.append(d)
        if not sel:
            print("VARIANT %s VACIA" % vname)
            continue
        export_variant(vname, sel, mat)


def main():
    bcl = os.path.join(OUT, "aleron-bcl-gt.glb")
    dev = os.path.join(OUT, "aleron-devpoly-gt.glb")

    def blade(i, isl):
        return (i["hi"].x - i["lo"].x) > 1.2

    def struts_at(z0, z1):
        def fn(i, isl):
            h = i["hi"].z - i["lo"].z
            if blade(i, isl):
                return True
            if h <= 0.05:
                return None
            if i["lo"].z >= z0 - 0.01 and i["hi"].z <= z1 + 0.01:
                return True
            return None
        return fn

    def blade_at(z):
        def fn(i, isl):
            if blade(i, isl):
                return z - i["lo"].z
            return None
        return fn

    # BCL: ala unica + un par de soportes por variante. El kit trae 2 pares
    # de soportes altos (z 0.71-0.95 y 1.04-1.34) SIN ala propia a esa
    # altura: para "gt-alto" el ala se recoloca sobre los soportes
    # (reconstruccion documentada; la pinta la lamina y decide el admin).
    def alto_pair(i, isl):
        h = i["hi"].z - i["lo"].z
        if blade(i, isl):
            return 0.950 - i["lo"].z
        if h > 0.05 and i["lo"].z >= 0.70 and i["hi"].z <= 0.96:
            return True
        return None

    variants_bcl = [
        ("aleron-gt-bajo", struts_at(0.00, 0.24)),
        ("aleron-gt-cuello", struts_at(0.02, 0.39)),
        ("aleron-gt-plano", struts_at(0.21, 0.45)),
        ("aleron-gt-medio", struts_at(0.36, 0.72)),
        ("aleron-gt-alto", alto_pair),
    ]
    run(bcl, variants_bcl)

    # DevPoly: 3 columnas de diseño por |x| del centro de cada isla.
    def col(a, b):
        def fn(i, isl):
            return a <= abs(i["cx"]) <= b
        return fn

    variants_dev = [
        ("aleron-devpoly-a", col(0.10, 0.50)),
        ("aleron-devpoly-b", col(0.50, 0.775)),
        ("aleron-devpoly-c", col(0.775, 0.95)),
    ]
    run(dev, variants_dev)


main()
print("SPLIT_OK")
