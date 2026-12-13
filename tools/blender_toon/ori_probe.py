"""Sonda de orientacion sobre GLB finales: auto_yaw del pipeline aplicado al
GLB ya en frame motor. Calibracion con coches verificados (tozzo98, r34, s15,
impreza06, nsx, p930, rsx, fto) + sospechosos por audit_lights + nuevos.

Uso: blender -b -P ori_probe.py -- <glb> [<glb>...]
"""
import os
import sys

import bpy
import numpy as np

HERE = os.getcwd()
sys.path.insert(0, os.path.join(HERE, 'tools', 'blender_toon'))

src = open(os.path.join(HERE, 'tools', 'blender_toon',
                        'batch_pipeline.py')).read()
src = src.replace('\nmain()', '\n# main() desactivado al importar')
bp = {'__file__': os.path.join(HERE, 'tools', 'blender_toon',
                               'batch_pipeline.py'),
      '__name__': 'batch_pipeline_import'}
exec(compile(src, 'batch_pipeline_import', 'exec'), bp)
auto_yaw = bp['auto_yaw']
cp = bp['cp']

argv = sys.argv[sys.argv.index('--') + 1:]
print('COCHE;motivo;yaw_sugerido')
for path in argv:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    allv = np.vstack([cp.world_verts(ob) for ob in meshes])
    ext = allv.max(0) - allv.min(0)
    ymin = float(allv[:, 1].min())
    yaw, motivo = auto_yaw(meshes, ext, ymin)
    print('%s;%s;%d' % (os.path.basename(path), motivo, yaw))
