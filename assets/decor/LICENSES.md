
# assets/decor — Decoración

Objetos extraídos de Stunt Rally `data/objects/` (https://github.com/stuntrally/stuntrally)
y convertidos a GLB con el conversor propio (`tools/cars/convert_decor.py`).
La licencia de cada objeto viene documentada en `data/objects/_readme.txt` del
propio Stunt Rally; se copia aquí la fuente original por objeto.

| Archivo              | Objeto original | Autor          | Licencia   | Fuente |
|----------------------|-----------------|----------------|------------|--------|
| cone.glb             | cone.mesh       | timzero4       | CC-BY      | https://www.blendswap.com/blends/misc-objects/road-block-set/ |
| wood_block.glb       | wood_block.mesh | B65ISP         | CC0        | https://www.blendswap.com/blends/architecture/wood-parts/ |
| crate.glb            | crate.mesh      | mtalhalodhi    | CC0        | https://www.blendswap.com/blends/misc-objects/wooden-crate/ |
| crate_1.glb          | Crate_1.mesh    | Quandtum       | CC0        | https://opengameart.org/content/game-crates |
| pallet.glb           | pallet.mesh     | (sin autor en _readme.txt) | CC0 | — |
| concrete_bar.glb     | concrete_bar.mesh | cr0wb4r      | CC-BY-SA   | https://www.blendswap.com/blends/game-engine/low-poly-worn-construction-barrier/ |
| big_tire.glb         | big_tire.mesh   | Clint Bellanger | CC-BY 3.0 | https://opengameart.org/content/big-tire |
| barrel_oil_red.glb   | barrel_oil_red.mesh | farsmok    | CC-BY 4.0  | https://sketchfab.com/3d-models/oil-barrel-ec37cc2a844f4f0ca0873d85a8b3b976 |
| tree_dead_01.glb     | tree_dead_01.mesh | Jagobo       | CC-BY 4.0  | https://sketchfab.com/3d-models/mountain-trees-b914384f931d4b3585bd4f0bf48f0da3 |
| box.glb              | Kenney            | Kenney       | CC0        | https://kenney.nl |
| cone-flat.glb        | Kenney            | Kenney       | CC0        | https://kenney.nl |
| cone_kenney.glb      | Kenney            | Kenney       | CC0        | https://kenney.nl |

## Notas

- Presupuesto total del set: ~5.7k tris, ~2.5 MB con texturas a 512 px.
- Convención del juego: up = +Y (los GLB ya vienen orientados así desde Ogre);
  cada objeto apoya en y=0 en su variante de colocación natural (cono, valla)
  o tiene su origen en el centro (cajas, bidón, neumático).
- Verificación visual: docs/verificacion/decor_v1/ (3 vistas por objeto).
- Los objetos sign_post/sign_bumps/sign_slippery de SR se descartaron: no
  figuran en el _readme.txt de licencias de data/objects.
- box.glb, cone-flat.glb y cone_kenney.glb provienen de la decoracion Kenney
  ya presente en el repo (sesion previa); cone.glb es el cono SR que sustituye
  al Kenney previo con el mismo nombre.

## houses/ — Casas japonesas v3

| Archivo | Origen | Autor | Licencia | Fuente |
|---------|--------|-------|----------|--------|
| noka.glb | Generado proceduralmente con `tools/blender/minka3.py` (Blender/bpy, huella OSM real, texturas horneadas) | BRAVO (IA de este repo) | Licencia del proyecto (GPL) | tools/blender/minka3.py |
| kaya.glb | Generado proceduralmente con `tools/blender/minka3.py` | BRAVO (IA de este repo) | Licencia del proyecto (GPL) | tools/blender/minka3.py |
| machiya.glb | Generado proceduralmente con `tools/blender/minka3.py` | BRAVO (IA de este repo) | Licencia del proyecto (GPL) | tools/blender/minka3.py |
