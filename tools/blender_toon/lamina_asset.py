#!/usr/bin/env python3
"""Lamina generica por asset GLB (BRAVO, sesion 2026-12-12 pm).

Renderiza 4 vistas (3/4 frontal, lateral, 3/4 trasero, elevada) del GLB
con Cycles CPU y escribe los tiles en /tmp/lamina_tiles/<id>_V.png.
La composicion de la lamina la hace tools/lamina_compose.py (PIL, fuera
de Blender). Generica para coche, rin, aleron, prop o casa: encuadre por
bbox, sin supuestos de escala.

Uso:
  blender -b --factory-startup -P tools/blender_toon/lamina_asset.py -- \
      IN.glb ID [modo]
  modo: car (4 vistas) | prop (3 vistas, sin elevada)

Vistas para el veredicto del admin: nada se decide a ojo en el sandbox.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, aid = argv[0], argv[1]
mode = argv[2] if len(argv) > 2 else "car"
SAMPLES = int(os.environ.get("LAMINA_SAMPLES", "24"))
RES = int(os.environ.get("LAMINA_RES", "400"))
OUT_TILES = os.environ.get("LAMINA_TILES", "/tmp/lamina_tiles")

bpy.ops.wm.read_factory_settings(use_empty=True)
scn = bpy.context.scene
scn.render.engine = "CYCLES"
scn.cycles.samples = SAMPLES
scn.cycles.use_denoising = True
scn.cycles.device = "CPU"
scn.render.resolution_x = RES * 2
scn.render.resolution_y = RES

bpy.ops.import_scene.gltf(filepath=src)
scn = bpy.context.scene

world = bpy.data.worlds.new("W")
scn.world = world
world.use_nodes = True
bg = world.node_tree.nodes["Background"]
bg.inputs[0].default_value = (0.55, 0.62, 0.72, 1.0)
bg.inputs[1].default_value = 1.0

sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
sun.data.energy = 4.0
sun.rotation_euler = (math.radians(50), 0, math.radians(35))
scn.collection.objects.link(sun)
fill = bpy.data.objects.new("Fill", bpy.data.lights.new("Fill", "SUN"))
fill.data.energy = 1.4
fill.rotation_euler = (math.radians(60), 0, math.radians(-120))
scn.collection.objects.link(fill)

def bbox():
    lo = Vector((1e9, 1e9, 1e9))
    hi = Vector((-1e9, -1e9, -1e9))
    for ob in scn.objects:
        if ob.type != "MESH":
            continue
        for c in ob.bound_box:
            w = ob.matrix_world @ Vector(c)
            lo = Vector(map(min, lo, w))
            hi = Vector(map(max, hi, w))
    return lo, hi

lo, hi = bbox()
if hi.x < lo.x:
    raise SystemExit("sin mallas: " + src)
center = (lo + hi) / 2
size = max((hi - lo).length, 0.001)

bpy.ops.mesh.primitive_plane_add(size=size * 8, location=(center.x, center.y, lo.z - (hi - lo).z * 0.02))
floor = bpy.context.object
fm = bpy.data.materials.new("floor")
fm.use_nodes = True
fm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.45, 0.45, 0.47, 1)
floor.data.materials.append(fm)

cam_data = bpy.data.cameras.new("Cam")
cam = bpy.data.objects.new("Cam", cam_data)
scn.collection.objects.link(cam)
scn.camera = cam
cam_data.clip_end = size * 60

views = [
    ("34f", 38.0, 9.0),
    ("side", 90.0, 4.0),
    ("34r", 142.0, 9.0),
    ("hi", 38.0, 38.0),
]
if mode == "prop":
    views = views[:3]

os.makedirs(OUT_TILES, exist_ok=True)
for name, yaw_d, pitch_d in views:
    yaw, pitch = math.radians(yaw_d), math.radians(pitch_d)
    d = size * 1.35
    cam.location = (center.x + math.cos(yaw) * math.cos(pitch) * d,
                    center.y + math.sin(yaw) * math.cos(pitch) * d,
                    center.z + math.sin(pitch) * d)
    direction = center - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    scn.render.filepath = os.path.join(OUT_TILES, "%s_%s.png" % (aid, name))
    bpy.ops.render.render(write_still=True)
print("TILES_OK", aid, mode)
