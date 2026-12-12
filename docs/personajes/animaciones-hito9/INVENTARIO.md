# Inventario de animaciones para personajes VRM (Hito 9, 2026-12-12)

Búsqueda de fuentes CC con licencia verificable para clips humanoides
(idle, caminar, correr, conducir) compatibles con el pipeline
`anim_vrm.c` + `tools/chars/vrma_convert.py` (formato `.vrma` → `.anim`
binario VRMA1, 22 huesos humanoides). **NO se integra nada**: clips y
sondas quedan aquí como candidatas; integración y catálogo final son de
ALFA (dueño de `anim_vrm.c` y `assets/animations/`).

## Panorama de fuentes (verificado 2026-12-12)

| Fuente | Licencia | Qué da | Veredicto |
|---|---|---|---|
| pixiv/three-vrm (packages/three-vrm-animation/examples) | MIT (repo) | 1 clip de prueba (`test.vrma`, formato de referencia del implementador de la spec) | Utilizable como referencia de formato; 1 solo hueso animado, no útil como juego |
| cnedmb-spec/AI-Tour-Guide | MIT (repo) | `idle.vrma` JSON-draft con buffers data-URI, 121 frames @30 fps, 9 huesos | **Candidato válido** (idle alternativo) |
| Enigma-EE/Cipher_Stage | MIT (repo) | VRMAs GLB con 52 canales, humanoid map completo (chest/head/hips/fingers...) | **Candidatos válidos** (idle 11.6 s + thumbs up 3.8 s) |
| yv-was-taken/desktop-waifu (los 8 clips ya en `assets/animations/`) | MIT (repo), PERO clips derivados de Mixamo | 8 clips en producción | MISMO riesgo que ya se documentó: Mixamo ToS no permite redistribución de los clips crudos; MIT del repo solo cubre el código. Sustituir a medio plazo |
| vrm-c/bvh2vrma | MIT | Conversor OFICIAL BVH→VRMA del consorcio VRM (web/TS) | Vía limpia para convertir mocap libre; no trae clips |
| CMU Graphics Lab Motion Capture Database (mocap.cs.cmu.edu) | Uso libre declarado por CMU (sin restricciones, BVH) | Miles de clips humanoides (walk/run/idle) | **Fuente recomendada a futuro**: convertir con bvh2vrma y revisar mapeo; requiere QA de retarget (rest pose y ejes) |
| Mixamo (Adobe) | ToS: uso en proyectos propios, NO redistribución | Enorme catálogo | NO redistribuir clips crudos ni re-empaquetados: es lo que la orden manda evitar |
| Quaternius "Ultimate Animated Character Pack" | CC0 | glTF animados (skeleton NO VRM) | Solo con retarget completo (coste alto); anotado como fallback |

Nota de licencia honesta: el MIT del repo anfitrión cubre el CÓDIGO; los
`.vrma` incluidos en esos repos heredan la cadena de procedencia de sus
autores (UniVRM/VRoid o Mixamo). Los 3 clips candidatos elegidos usan el
mapa humanoide estándar de la spec VRM Animation (no Mixamo crudo), y los
repos los distribuyen públicamente como parte de su proyecto MIT. El
riesgo residual es menor que el de desktop-waifu (clips con nombres y
rejilla literal de Mixamo), pero el reemplazo a largo plazo limpio es
CMU mocap → bvh2vrma.

## Clips descargados y verificados por sonda (en este directorio)

| Clip | Origen | Formato | Sonda de conversión (`vrma_convert.py`) | Sonda de aplicación (`anim_debug` vs `assets/characters/2892192094985798905.vrm`) |
|---|---|---|---|---|
| `aitourguide_idle.vrma/.anim` | cnedmb-spec/AI-Tour-Guide (MIT) | JSON draft, data-URI | 121 frames @30 fps, 9 huesos con canal, 4.0 s | keyframes=121 boneCount=107, mapeo completo hasta rightToes, max deforme mesh0 = 0.943 |
| `cipher_standingidle.vrma/.anim` | Enigma-EE/Cipher_Stage (MIT) | GLB VRMA 1.0 | 348 frames @30 fps, 21 huesos, 11.6 s | keyframes=348 boneCount=107, max deforme mesh0 = 0.148 |
| `cipher_thumbsup.vrma/.anim` | Enigma-EE/Cipher_Stage (MIT) | GLB VRMA 1.0 | 114 frames @30 fps, 21 huesos, 3.8 s | keyframes=114 boneCount=107, max deforme mesh0 = 0.464 |
| `threevrm_test.vrma/.anim` | pixiv/three-vrm (MIT) | GLB VRMA 1.0 (con expressions+lookAt) | 91 frames @30 fps, 1 hueso, 3.0 s | carga y mapea OK; utilidad = referencia de formato |

Las 4 salidas `.anim` llevan el header `VRMA1` correcto (fps 30, 22
huesos, el mapa exacto que consume `anim_vrm.c`) y ninguna produce NaN
en `boneMatrices`.

## BUG corregido en el pipeline (impacta a ALFA)

`tools/chars/vrma_convert.py` solo leía GLB cuando el chunk era `b"BIN"`,
pero el chunk viene rellenado a 4 bytes como `b'BIN\x00'`: los VRMAs GLB
(Cipher, three-vrm y cualquier export moderno de UniVRM) fallaban con
"buffer of at least 4 bytes... actual size is 0". Corregido quitando el
padding (`ctype.rstrip(b"\x00")`). Los 8 clips antiguos de
`assets/animations/` no usaban esa ruta (gzip-JSON), por eso no se había
detectado.

## Nota de integración para ALFA

1. Los `.anim` de este directorio se pueden copiar a `assets/animations/`
   y añadir a la tabla de `assets/animations/LICENSES.md` si el veredicto
   del admin es favorable (idle: `cipher_standingidle` 11.6 s es el más
   rico; `aitourguide_idle` es el más ligero).
2. `cipher_thumbsup` (3.8 s, no loop) es candidato a gesto puntuale
   (celebración/gesto), disparado por evento, no en loop.
3. El clip `threevrm_test` NO sirve de juego (1 hueso), solo de test de
   formato GLB para `vrma_convert.py` (recomiendo añadirlo a la batería
   de pruebas del conversor).
4. Camino limpio a futuro: CMU mocap BVH → `vrm-c/bvh2vrma` (MIT) → QA de
   retarget con `anim_debug` → sustituir progresivamente los 8 clips de
   Mixamo de desktop-waifu.
