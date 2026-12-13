# Licencias — assets/animations

Clips de animación en formato binario `VRMA1` (ver `src/anim_vrm.c`), generados
con `tools/chars/vrma_convert.py` a partir de clips `.vrma` (VRM Animation).

## Origen

- Fuente: https://github.com/yv-was-taken/desktop-waifu (`public/animations/`)
- Licencia del proyecto origen: **MIT** (los clips derivan de capturas de
  Mixamo re-exportadas como VRM Animation por ese proyecto).
- Descargados el 2026-12-05 por ALFA (M2, animaciones externas — los `.vrm` de
  `assets/characters/` NO se modifican).

## Clips incluidos

| Archivo | Clip original | Uso previsto |
|---|---|---|
| `run.anim` | Running | correr |
| `idle.anim` | neutral_idle | idle de pie |
| `talking.anim` | talking | diálogo hablando |
| `thinking.anim` | thinking | diálogo pensando |
| `jump.anim` | Cross Jumps | salto |
| `joy.anim` | Joyful Jump | celebración |
| `stretch.anim` | Arm Stretching | estiramiento |
| `shake.anim` | Stroke Shaking Head | negación / gesto de cabeza |

## Convención de conversión (documentada, no arbitraria)

Los VRMA de Mixamo/UniVRM traen las rotaciones en un marco distinto al esqueleto
T-pose de VRoid (cuyos huesos humanoides tienen rotación local identidad y hips
a Y≈0.95 en escala normalizada). El conversor hornea en cada frame:

1. **Rotaciones**: cada quaternion del clip se conjuga por Rx(-90°) =
   `(-√0.5, 0, 0, √0.5)` → `q' = fq * q * conj(fq)`. Se aplica por REPLACEMENT
   (no multiplicación sobre la pose de bind), porque la rotación de bind de los
   huesos humanoides VRoid es identidad.
2. **Traslación de hips**: el valor del clip se aplica como REPLACEMENT
   escalado por la altura T-pose de los hips del modelo (`hipsH`), calculada en
   `VrmPlayerBuildAnim()` (`src/anim_vrm.c`).

Ambas decisiones se verificaron visualmente con `tools/chars/vrm_viewer`
(Xorg + llvmpipe): pose de carrera correcta, personaje sobre la grilla, sin
deformaciones. Regenerar cualquier clip exige `--frame=rxm90` (default).

## Notas

- `run.anim` es un clip corto (0.5 s @ 30 fps) pensado para loopear.
- Los clips conservan 22 canales de huesos humanoides estándar VRM; el mapeo a
  los nombres `J_Bip_*` de VRoid está en `VrmBoneStdToNodeName()` y puede
  sobreescribirse por modelo con un archivo `.bonemap`.

NOTA 2026-12-13 (BRAVO): `shake.anim` deja el modelo tumbado (pies ~1.26 m,
cabeza bajo la cadera) en la sonda numerica vrm_anim_test: la pose base del
clip no aterriza sobre el rig VRoid con ninguna conjugacion global probada
(none/rxm90 inversa/rx180/ry90/rz90). No se usa en ningun dialogo (grep
assets/dialogos = solo stretch/thinking/idle/talking). Pendiente: regenerar
desde el .vrma fuente de desktop-waifu (public/animations/, MIT).
