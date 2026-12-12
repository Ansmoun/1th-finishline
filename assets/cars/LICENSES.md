# Licencias de los coches (assets/cars)

Todos los modelos son de código abierto convertidos a GLB para este proyecto.
El proyecto acepta GPL v3 precisamente para poder usarlos.

## Stunt Rally (data/cars de https://github.com/StuntRally/stunt-rally)

| Archivo        | Código SR | Autor            | Licencia      | Origen                                        |
|----------------|-----------|------------------|---------------|-----------------------------------------------|
| evo9.glb       | ES        | VeTi             | CC-BY-SA      | blendswap.com/blends/view/15406 (lancer-evo-9)|
| brz.glb        | SX        | Socksthecat      | CC-BY 4.0     | sketchfab: subaru-brz-varis                   |
| sr_xz.glb      | XZ        | Neubi            | CC0           | blendswap.com/blends/view/19869               |
| sr_sz.glb      | SZ        | cobe571          | CC-BY         | blendswap.com/blends/view/22108               |
| sr_s8.glb      | S8        | lubomircenovsky  | CC-BY-SA 3.0  | blendswap.com/blends/view/47523               |
| sr_fn.glb      | FN        | Neubi            | CC-BY-SA      | blendswap.com/blends/view/15406               |
| sr_lk4.glb     | LK4       | clarabox         | CC0           | blendswap.com/blends/view/18708               |
| sr_hi.glb      | HI        | ANDREO12         | CC-BY 4.0     | sketchfab: hyundai-i20                        |
| sr_y7.glb      | Y7        | hasapeta         | CC-BY         | blendswap.com/blends/view/74455               |
| sr_360.glb     | 360       | Tyler Fric       | GPL v3 (VDrift) | import VDrift via Stunt Rally 2.1           |
| sr_3S.glb      | 3S        | Kevin Miller / Dick Maurer | GPL v3 (VDrift) | import VDrift via Stunt Rally 2.1   |
| sr_CT.glb      | CT        | vis-art.de / Dick Maurer   | GPL v3 (VDrift) | import VDrift via Stunt Rally 2.1   |
| sr_FM.glb      | FM        | scrawl           | CC-BY-SA      | blendswap.com/blends/view/13845               |
| sr_N1.glb      | N1        | Super Racing (UPG13000), import CryHam | GPL v3 | Stunt Rally 2.1                  |
| sr_S1.glb      | S1        | Super Racing (UPG15000), import CryHam | GPL v3 | Stunt Rally 2.1                  |
| sr_TC6.glb     | TC6       | Ny               | GPL v3 (VDrift) | import VDrift via Stunt Rally 2.1           |

Import, ajustes de físicas y ruedas prestadas entre coches (ES/V1/V3 y SZ
front/rear) por CryHam dentro del propio Stunt Rally. Conversión OGRE .mesh ->
GLB hecha con un conversor propio de este proyecto. El albedo del body se
compone como el shader de SR (materials/main.shader): body00_add.rgb*alpha +
body00_red.r*carColour*(1-alpha), con carColour por coche.

## Retirados

Los 5 coches de VDrift (ae86/TL2, s2000/XS, e30m3/M3, r32/NS, rx7fd/M7, GPL v3)
y los 2 descartados por tematica (sr_mo/MO monster truck, CC-BY 4.0;
sr_hr/HR Hummer H1, CC-BY; ambos retirados por decision del admin 2026-12-08).
fueron retirados del catálogo por decisión del admin (2026-12-08): solo se
mantienen coches de Stunt Rally.

### Audio

| Archivo                     | Origen                  | Licencia |
|-----------------------------|-------------------------|----------|
| audio/*_engine.wav (10)     | SVN de vdrift-data      | GPL v3   |

Los wavs de motor provienen del SVN de vdrift-data (GPL); la antigua
version procedural de tools/gen_engine_wav.py quedo como utilidad
historica (CC0, sin material de terceros).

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

## Sketchfab (CC-BY, toon pipeline propio)

| Archivo       | Modelo                   | Autor     | Licencia  | Origen                                          |
|---------------|--------------------------|-----------|-----------|-------------------------------------------------|
| r34_toon.glb  | Nissan Skyline R34 GT-R  | Lexyc16   | CC-BY 4.0 | sketchfab.com/3d-models/ff8fb2251dfa4bb9979e7022c5a6666c |
| ae86_toon.glb | Toyota Corolla AE86 Trueno | Lexyc16 | CC-BY 4.0 | sketchfab.com/3d-models/fe02fba6302e450ea8424591493341ea |
| gt86.glb      | Toyota GT86 Stock       | Racing Carz U3D | CC-BY 4.0 | sketchfab.com/3d-models/c4732cfe6f65408eb387668b7a36f768 |
| rx8_toon.glb  | Mazda RX-8              | rSquare    | CC-BY 4.0 | sketchfab.com/3d-models/6ad688c8f3c24d439d56cc24c62fdbea |
| elise_toon.glb | Lotus Elise Series 2   | ImperialBlue3D | CC-BY | sketchfab.com/3d-models/963cb603918245b189717983c5036845 |
| dc2_toon.glb  | Honda Integra Type R DC2 (1998) | supercarmodels | CC-BY | sketchfab.com/3d-models/8d01854cdd6d47a3961d6fc671582a3f |
| rsx_toon.glb  | Acura RSX               | SidewalkNZ | CC-BY | sketchfab.com/3d-models/58d53d51116347bd8f687204d808e92c |
| fto_toon.glb  | Mitsubishi FTO GPX      | niev       | CC-BY | sketchfab.com/3d-models/c8bae21837a9423ca2d060cd7580254f |
| s13_toon.glb  | Nissan Silvia S13 K's   | supercarmodels | CC-BY | sketchfab.com/3d-models/0b6b09fccbcb46f0875699b4e5fece3b |
| s15_toon.glb  | Nissan Silvia S15 Spec-R | supercarmodels | CC-BY | sketchfab.com/3d-models/86513ca79930451f8f73b1019451c583 |
| alto2_toon.glb | Suzuki Alto Works 2017 | supercarmodels | CC-BY | sketchfab.com/3d-models/0fda9e9048524ddba8f13e64de958f70 |
| beat_toon.glb  | Honda Beat PP1          | supercarmodels | CC-BY | sketchfab.com/3d-models/66e802c0bf7c4bda8fc3bc177fcc5ccb |
| s14lx_toon.glb | Nissan 200SX Silvia S14 | Lexyc16   | CC-BY 4.0 | sketchfab.com/3d-models/f2a917a924734a89a020e7f970e55e7c |
| fc_toon.glb    | Mazda RX-7 FC3S         | Lexyc16   | CC-BY 4.0 | sketchfab.com/3d-models/8ac0df459f514950ab83ac37109a06ab |
| mx5_toon.glb   | Mazda MX-5 NA           | Lexyc16   | CC-BY 4.0 | sketchfab.com/3d-models/d51fcd44b74f4daf8012c41e0400c041 |
| nsx_toon.glb   | Honda NSX 1990          | Lexyc16   | CC-BY 4.0 | sketchfab.com/3d-models/1cc15628a00a4739a6b6c01128927c8d |
| p930_toon.glb  | Porsche 911 (930) Turbo 1975 | Lexyc16 | CC-BY 4.0 | sketchfab.com/3d-models/de1ffd344c41481892511f7fd332c136 |
| evo9h_toon.glb | Mitsubishi Lancer Evolution IX 2006 | heynic (vecarz) | CC-BY 4.0 | sketchfab.com/3d-models/c2b6b2d2cb384b2581913eda244de796 |
| evo6h_toon.glb | Mitsubishi Lancer Evolution 6 | heynic (www.vecarz.com) | CC-BY 4.0 | sketchfab.com/3d-models/c3d5dcd8ff724bc88c46760d92fc5188 |
| s2k_toon.glb   | Honda S2000 | JUSTGAME | CC-BY 4.0 | sketchfab.com/3d-models/35b2e59eddd24c74a9544db7d789a13c |
| r32dh_toon.glb | Nissan Skyline R32 GT-R 1989 | David_Holiday | CC-BY 4.0 | sketchfab.com/3d-models/d739b0650f6b49e7a3b80d46106ed749 |

Toon pipeline del proyecto (tools/blender_toon/car_pipeline.py): orientacion,
corte de ruedas fusionadas, recolor blanco selectivo, decimado. El AE86 trae
su vinilo "tofu shop" limpiado por recolor blanco (decision de vinilos del
admin). Ruedas de tuning Kenney CC0 se montan encima (creditos arriba).
