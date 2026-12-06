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

Import, ajustes de físicas y ruedas prestadas entre coches (ES/V1/V3 y SZ
front/rear) por CryHam dentro del propio Stunt Rally. Conversión OGRE .mesh ->
GLB hecha con un conversor propio de este proyecto. La textura difusa del
body es la variante body00_red de cada coche (la variante body00_add es una
máscara aditiva negra que no sirve de albedo).

## VDrift (data de https://svn.code.sf.net/p/vdrift/code/vdrift-data/cars/)

El proyecto VDrift es GPL v3; sus coches y texturas se distribuyen bajo la
misma licencia del proyecto salvo indicación del autor en cada directorio.

| Archivo    | Código VD | Coche real             | Autor               |
|------------|-----------|------------------------|---------------------|
| ae86.glb   | TL2       | Toyota Levin AE86      | Dick Maurer         |
| s2000.glb  | XS        | Honda S2000            | Chris Guirl         |
| e30m3.glb  | M3        | BMW E30 M3             | FlashG              |
| r32.glb    | NS        | Nissan Skyline R32     | Zachary             |
| rx7fd.glb  | M7        | Mazda RX-7 FD          | Cougar / Dick Maurer|

Formato JOE v3 parseado con el spec público (docs/JOE_format.md del propio
VDrift) y convertido a GLB con el conversor propio. Ruedas escaladas por el
tamaño de neumático de cada .car; e30m3 y rx7fd usan la rueda de TL2 (no
incluyen malla propia).

En VDrift la textura difusa del body (body00.png) lleva el color de pintura
en el canal alfa como máscara: el albedo real se hornean como
paint*(1-a) + rgb*a con el color de pintura por coche muestreado de su
thumb.png original (TL2 rojo, XS/M7 azul, NS plata, etc.). misc1 es la capa
de especular de VDrift y no se usa como albedo.

### Audio

| Archivo                        | Origen                    | Licencia |
|--------------------------------|---------------------------|----------|
| audio/ae86_engine.wav          | VDrift TL2/engine.wav     | GPL v3   |
| audio/s2000_engine.wav         | VDrift XS/engine.wav      | GPL v3   |
| audio/e30m3_engine.wav         | VDrift M3/engine.wav      | GPL v3   |
| audio/r32_engine.wav           | VDrift NS/engine.wav      | GPL v3   |
| audio/rx7fd_engine.wav         | VDrift 360/engine.wav (grupo 360/3S/F40) | GPL v3   |
| audio/brz_engine.wav           | VDrift DSN/engine.wav     | GPL v3   |
| audio/evo9_engine.wav          | VDrift ATT/engine.wav (grupo ATT/TC6) | GPL v3   |
| audio/sr_fn_engine.wav         | VDrift 350Z/engine.wav    | GPL v3   |
| audio/sr_hr_engine.wav         | VDrift DSN/engine.wav     | GPL v3   |
| audio/sr_lk4_engine.wav        | VDrift TC6/engine.wav     | GPL v3   |
| audio/sr_mo_engine.wav         | VDrift 3S/engine.wav      | GPL v3   |
| audio/sr_s8_engine.wav         | VDrift CS/engine.wav      | GPL v3   |
| audio/sr_sz_engine.wav         | VDrift 350Z/engine.wav    | GPL v3   |
| audio/sr_xz_engine.wav         | VDrift CS/engine.wav      | GPL v3   |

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

Nota: `uvflip.txt` es una nota de conversion propia del proyecto (trabajo
propio, sin material de terceros).

## Fuentes nativas VDrift (`cars/vd/<id>/`)

Mismos coches y misma licencia que la tabla VDrift de arriba (GPL v3 del
proyecto VDrift, autores por coche en dicha tabla): `body.joe`,
`glass.joe`, `interior.joe`, `oem_wheel.joe`, `body.png`, `interior.png`,
`oem_wheel.png`, `smoked.png`, `tire.png` para `ae86/`, `s2000/`,
`e30m3/`, `r32/` y `rx7fd/`. Empaquetados por
`tools/cars/pack_vd_cars.py`. `manifest.txt` es generado por ese script
(trabajo propio, sin material de terceros).
