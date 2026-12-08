# Capturas del visor (ronda 3, 2026-12-06)

Capturas generadas con el visor propio del juego (`tools/chars/vrm_viewer.c`,
mismo loader `anim_vrm` que usa el juego) en modo batch: 4 vistas por modelo,
960x620, renderer software RLSW del sandbox, raylib PLATFORM_MEMORY.

## Qué hay

- `hoja_100avatars_frontal.png` — vista frontal de los 12 VRMs de 100Avatars.
- `hoja_lbg_4vistas.png` — los 2 VRMs LBG de muestra, 4 vistas cada uno.
- `hoja_controles_juego.png` — 2 VRMs ACTUALES del juego como control,
  renderizados en la MISMA sesión/condiciones.
- `snaps/` — las 56 capturas individuales de los 14 candidatos + 2 controles.

## ADVERTENCIA de lectura (importante)

El renderer del sandbox degrada TODAS las capturas igual: colores oscuros
(sin las luces del juego), canal R/B de texturas intercambiado y sombreado
planos. Comparado con las miniaturas oficiales (`../itch_lbg_studios/*/thumbnail.png`,
`../cc0_100avatars/previews/`), estas capturas SON FIABLES para silueta,
pose, proporciones, poligonización y compatibilidad con el pipeline; NO para
juzgar color/luz final. En la máquina del admin el mismo comando da colores
correctos: `./build/vrm_viewer --snap /tmp/snaps`.

Hallazgo clave del control: los VRMs del juego se renderizan MAL en sandbox
igual que los candidatos (ver hoja de controles) — es el problema P0 #14 del
backlog, no algo introducido por los modelos nuevos. Ningún candidato "rompe"
el pipeline más que lo que ya está roto.

## Métricas medidas (parse del glTF, exactas)

| Modelo | tris | verts | materiales | skins | MB |
|---|---|---|---|---|---|
| 100Avatars (12 de muestra) | 966–8.352 | 2.7k–6k | 1 | 1 | 1,4–2,8 |
| LBG_Nova_Valkyrie | 27.614 | 78.295 | 24 | 7 | 14,4 |
| DarkSciFi_Pack02_Vega_Pilot | 28.626 | 83.616 | 24 | 7 | 14,6 |
| VRM del juego (control) | ~27k (ficha) | — | varios | varios | ~10–20 |

## Lectura para el veredicto

- **100Avatars**: peso y poligonaje YA cumplen el objetivo (P1) de sobra
  (1 material, 1 skin, 1 mesh). El freno es estético (memético/absurdo), no
  técnico. Si el admin quisiera usar alguno como NPC ligero, es plug-and-play.
- **LBG**: calidad y estilo anime claramente superiores, pero llegan 20x más
  pesados que 100Avatars y con **7 skins / 24 materiales**: el loader del juego
  avisa "can only load one skin per model" y por eso se ven fragmentados.
  Para usarlos hacen falta: optimización (hay herramienta: `tools/chars/vrm_optimize.py`)
  + fusión de skins/materiales + resolver el P0 #14. Son candidatos de
  "inversión", no plug-and-play.
- El techo de AMBOS es el mismo: el P0 #14 (render VRM bugueado + cuelgues).
  Ninguna decisión estética vale la pena antes de arreglar eso.
