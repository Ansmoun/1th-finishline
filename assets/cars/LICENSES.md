# Licencias de los coches (assets/cars)

Todos los modelos son de código abierto convertidos a GLB para este proyecto.
El proyecto acepta GPL v3 precisamente para poder usarlos.

## Stunt Rally (data/cars de https://github.com/StuntRally/stunt-rally)

| Archivo        | Código SR | Autor            | Licencia      | Origen                                        |
|----------------|-----------|------------------|---------------|-----------------------------------------------|
| evo9.glb       | ES        | VeTi             | CC-BY-SA      | blendswap.com/blends/view/15406 (lancer-evo-9)|
| brz.glb        | SX        | Socksthecat      | CC-BY 4.0     | sketchfab: subaru-brz-varis                   |
| sr_xz.glb      | XZ        | Neubi            | CC0           | blendswap.com/blends/view/19869               |
| sr_mo.glb      | MO        | aleksandr.yatsenco | CC-BY 4.0    | sketchfab: drunk-monster-truck               |
| sr_sz.glb      | SZ        | cobe571          | CC-BY         | blendswap.com/blends/view/22108               |
| sr_hr.glb      | HR        | thiagohenrinrique | CC-BY         | blendswap.com/blends/view/66599               |
| sr_s8.glb      | S8        | lubomircenovsky  | CC-BY-SA 3.0  | blendswap.com/blends/view/47523               |
| sr_fn.glb      | FN        | Neubi            | CC-BY-SA      | blendswap.com/blends/view/15406               |
| sr_lk4.glb     | LK4       | clarabox         | CC0           | blendswap.com/blends/view/18708               |
| sr_hi.glb      | HI        | ANDREO12         | CC-BY 4.0     | sketchfab: hyundai-i20                        |
| sr_y7.glb      | Y7        | hasapeta         | CC-BY         | blendswap.com/blends/view/74455               |

Import, ajustes de físicas y ruedas prestadas entre coches (ES/V1/V3 y SZ
front/rear) por CryHam dentro del propio Stunt Rally. Conversión OGRE .mesh ->
GLB hecha con un conversor propio de este proyecto. El albedo del body se
compone como el shader de SR (materials/main.shader): body00_add.rgb*alpha +
body00_red.r*carColour*(1-alpha), con carColour por coche.

## Retirados

Los 5 coches de VDrift (ae86/TL2, s2000/XS, e30m3/M3, r32/NS, rx7fd/M7, GPL v3)
fueron retirados del catálogo por decisión del admin (2026-12-08): solo se
mantienen coches de Stunt Rally.

### Audio

Los wavs de motor son placeholders procedurales generados por
tools/gen_engine_wav.py (CC0, sin material de terceros).

Loop PCM 16-bit estéreo 44100 Hz reproducido con pitch por RPM en
src/audio_sys.c. Los 14 samples provienen del SVN de vdrift-data (GPL).
Auditoría por md5 (2026-12-05): VDrift reusa ~6 sonidos distintos entre
36+ coches, de ahí los grupos compartidos; ningún WAV del juego es ya
sintético (tools/gen_engine_wav.py queda como utilidad histórica).

## Notas

- Los 14 GLB usan texturas PNG embebidas (raylib 6 no compila JPG por
  defecto).
- Cada coche mantiene su material de carrocería separado del resto, requisito
  para el futuro sistema de vinilos con PNGs del jugador.
- Si se añade un coche nuevo aquí, actualizar esta tabla.
