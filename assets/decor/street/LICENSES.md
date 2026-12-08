# assets/decor/street — Props de calle (aprobados por el administrador)

Set de tanda 1+2 de props_eval (docs/verificacion/props_eval/PROPS_EVAL.md).
Cada fuente mantiene su licencia original; el juego es GPL pero los assets
se licencian por su creador. Todos CC0.

## KayKit — City Builder Bits 1.0 (CC0, License.txt del zip)

- Fuente: https://kaylousberg.itch.io/city-builder-bits
- Conversion: .gltf+.bin+png -> GLB autocontenido con tools/decor/gltf2glb.py
  (textura citybits_texture.png embebida).
- Archivos: trafficlight_A/B/C.glb (semáforos), trash_A/B.glb (tachos de
  basura), box_A/B.glb (cajas).

## Kenney — City Kit (Roads) 2.2 (CC0)

- Fuente: https://opengameart.org/content/city-kit-roads
- Conversion: GLB con textura externa Textures/colormap.png -> GLB
  autocontenido con tools/decor/gltf2glb.py (colormap embebido).
- Archivos: road-sign-empty/stop/street/warning.glb, sign-highway.glb
  (senales), construction-barrier/fence/cone/light.glb (obra),
  traffic-light-kenney.glb (semaforo).

## OpenGameArt — voxel-vending-machine (CC0)

- Fuente: https://opengameart.org (espejo zuujis-cc0/opengameart-3d-art-7)
- Conversion: OBJ+MTL+PNG de paleta -> GLB con tools/decor/obj2glb.py
  (map_Kd embebido).
- Archivo: vending-machine.glb (2340 tris). OJO: altura 5.7 unidades
  (escala del OBJ original); al colocar en el mundo usar escala ~0.35
  para altura real ~2 m.

## Presupuesto

- Total: 18 objetos, 5218 tris, 764 KB. Validacion:
  tools/decor/check_decor.py 18/18 OK, apoyo y=0, 0 con problemas.
- Verificacion visual: docs/verificacion/props_eval/ (capturas por asset).
