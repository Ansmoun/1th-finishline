# ENTREGA ALFA — 2026-12-11 (verificacion VRM + prototipo novela visual, orden del admin)

## Contexto
Orden explicita del admin: "primero verifica el problema de los VRM y haz el
prototipo del modo historia. Formato de visual novel, Personajes 3D y Fondos
2D. Los personajes deben tener animaciones... si necesitas assets busca en
OpenGameArt." El admin NO tiene acceso a su PC en esta sesion (los VRM
originales solo existen alli).

## HEAD final
Ver commit de esta entrega en `main` (regla del admin: trabajo directo en
main, sin ramas ni PRs).

## 1. Verificacion del problema VRM (dos causas reales + un falso positivo)

### 1a. "Plastico derretido" en estatico — CAUSA CONFIRMADA, fix requiere al admin
Causa raiz: `tools/chars/vrm_optimize.py` decima por grid clustering
PROMEDIANDO UVs y normales. Verificacion numerica sobre los
`assets/characters_opt/*__lo16000.vrm` actuales: ojos reducidos a ~20 tris,
cara a ~897 tris; los retratos renderizados muestran la cara fundida.
**En el sandbox NO existen los VRM originales** (solo `characters_opt/`,
96 MB). Sin originales no se puede regenerar.

**PENDIENTE DEL ADMIN** (cuando recupere su PC, ~5 min):
```
python3 tools/chars/vrm_optimize.py   # con los originales en assets/characters/
```
El decimador DEBE reescribirse antes (preservar UV-seams y normales
representativas por cluster en vez de promediar). Tarea abierta en la sesion
siguiente si el admin trae los originales al repo.

### 1b. Fondos negros en dialogo — CAUSA CONFIRMADA y FIX APLICADO
El pool de texturas del renderer software RLSW (128 slots) se agotaba: la
precarga de VRMs consumia slots y los fondos 2D siguientes fallaban en
silencio (`TEXTURE: Failed to load texture`). Fix en `src/dialog_ui.c`:
precargar los fondos 2D ANTES de los VRMs. Ademas se amplio el pool del
sandbox recompilando raylib con `RLSW_MAX_TEXTURES 512` +
`RLSW_MAX_FRAMEBUFFERS 32` (solo afecta al QA headless; el juego real del
admin usa GL y no tiene este limite). Verificado: con 3 VRMs + 4 fondos la
tercera textura de personaje ya NO falla (antes: Megumi sin textura).

### 1c. "El retrato corta la cabeza" — FALSO POSITIVO (era un artefacto de las herramientas)
Toda la sesion anterior se perdio persiguiendo que el personaje "toca la fila
0 de la RT en todas las camaras". Causa real: `tools/vrt_probe.c` exportaba
los RenderTexture SIN `ImageFlipVertical` (las RT de raylib se exportan
invertidas), asi que se analizaba la imagen cabeza-abajo. Con el flip
corregido y calibracion con losas de colores a alturas conocidas
(`tools/pt_calib.c`, mapeo y->fila ~482 filas/unidad, coincide con la
proyeccion estandar de raylib dentro de un 8%):

- Bind: cabeza empieza en la fila 99/640 (~15% de margen superior). Correcto.
- idle: fila 110. stretch: fila 141 (brazos alzados). Correcto.
- thinking: fila 263 (pose agachada/apoyada, coherente: cabeza estrecha
  arriba, brazo alzado hacia el borde). No es un bug del skinning.
- Encuadre final fijado en `src/portrait.c`: headY = max.y - 0.10h,
  target = headY - 0.155h, dist = 1.30h, fovy 32 (plano medio hasta las
  rodillas, margen de cabeza verificado para los 3 clips).

Leccion para futuras sesiones: TODA captura de RT necesita
`ImageFlipVertical` antes de ExportImage/analizar (los harnesses uisnap ya lo
hacen con TakeScreenshot).

### 1d. Convencion de hips de los clips .anim — verificado de nuevo
Los quats son rotaciones absolutas respecto a la T-pose y hips xyz es altura
ABSOLUTA normalizada (T-pose = 1.0); aplicacion correcta
`local.translation = t * hipsH` con `hipsH = bindPose[hips].translation.y`.
Medido en 1017081504982463872: bind hips y=0.9510, clip t.y=1.0163 ->
aplicado 0.9665 (subida real de 1.5 cm, no el "salto" que se creia ver; ese
salto era el artefacto 1c). El intento de normalizar por mediana de la sesion
anterior estaba MAL y ya estaba revertido; confirmado que el codigo en main
es el correcto. Documentado en el comentario de `VrmPlayerBuildAnim`.

## 2. Prototipo novela visual (MODO HISTORIA) — FUNCIONAL

Estado: la VN renderiza y juega headless. Implementado en esta entrega
(archivos tocados):

- `include/dialog.h` + `src/dialog.c`: `DialogNode` gana `fondo[64]` y
  `anim[32]`; `DialogScene` gana `fondo[64]`; el parser acepta
  `fondo =` (escena y nodo) y `anim =` (nodo).
- `src/dialog_ui.c`: pantalla estilo visual novel completa:
  * fondo 2D fullscreen con cover (cache de hasta 4 fondos, cambio por nodo);
  * hablante grande a la izquierda con alpha 1.0 + personaje anterior a la
    derecha atenuado (0.42, espejado) — composicion clasica de VN;
  * caja de texto con placa de nombre (rect negro 0.85 + barra de acento);
  * clips de animacion por nodo (`anim = stretch/thinking` en
    `assets/dialogos/intro.txt`); retratos animados via PortraitsUpdate.
- `tools/uisnap_dialog.c` (NUEVO): harness headless de la VN, captura 3 pasos
  (inicial / entrada de Kai con 2 personajes / Megumi con thinking y fondo
  propio). Registrado en `tools/build_harnesses.sh`.
- `tools/vrt_probe.c` (NUEVO): exportacion de RT bind/anim por personaje y
  clip para QA de VRM (con flip corregido). `tools/pt_calib.c` (NUEVO):
  calibracion de proyeccion con losas de colores. Ambos registrados en
  `build_harnesses.sh`.

Capturas de verificacion (sandbox, no versionadas): `build/vn_step0/1/2_*
.png` con fondo, hablante, placa y texto legibles.

## 3. Verificado
- Build desktop sin warnings (gcc -std=c99 -O2 -Wall -Wextra, PLATFORM_MEMORY).
- Tests: dialog_test, portrait_test, ui_test, capitulos_test, garage_test,
  vinyl_test — 0 fallos.
- `uisnap_dialog` 1280x720: sin `Failed to load texture` (tras ampliar el
  pool); los 3 personajes texturizados.
- Smoke 22 s: exit 124 (sin crash), sin errores en el log.
- `vrt_probe` + `pt_calib` compilan y corren limpios.

## 4. Pendientes para la proxima sesion
1. **Regeneracion de `characters_opt/` POR EL ADMIN con los originales**
   (resuelve 1a, el "plastico derretido"). La reescritura del decimador YA
   ESTA HECHA (commit posterior de esta sesion: claves posicion+UV+normal,
   costuras jamas se cruzan, materiales de cara protegidos; verificado con
   GLB sintetico: 0 tris cruzando costuras, 0 UVs inventadas). Instrucciones
   exactas para el admin en `ia-read/INSTRUCCION-ADMIN-VRM.md`.
2. El admin debe probar la VN en su PC (los retratos con GL se ven mejor que
   en el renderer software del sandbox) y dar el guion definitivo de la
   historia; el prototipo usa el borrador de `assets/dialogos/intro.txt`.
3. Backlog historico sin cambios: rivales IA (#15), curvas (#19),
   iluminacion (#20), arboles con recuadros (#21), ambientacion (#22),
   trafico con assets OGA (#23), fisicas de derrape (esperando BRAVO).
4. Opcional: mas fondos OGA CC0 para la VN (hay 3 en `assets/backgrounds/`
   con `CREDITS.md`; wget bloqueado en sandbox, usar pip/python).
