# PATCH-bitácora: visor VRM sin texturas a partir del 2º modelo (pool RLSW)

## Síntoma
En `vrm_viewer`, al ciclar modelos (teclas A/D) o en batch (`--snap` sobre
`assets/characters_opt`), el primer modelo sale bien y a partir del segundo
los personajes salen **blanco/gris plano sin texturas**. En un batch de los
34 VRM de characters_opt: 1602 `WARNING: TEXTURE: Failed to load texture`.

## Causa raíz (verificada con sondas)
Dos hechos encadenados:

1. **`UnloadModel()` de raylib NO libera las texturas de los materiales.**
   Es contrato explícito de raylib ("the user is responsible for freeing
   models shaders and textures", rmodels.c `UnloadModel`): solo hace
   `RL_FREE(maps)`; las texturas las libera `UnloadMaterial()`, que el visor
   nunca llamaba. Cada carga de VRM filtraba todos sus slots de textura.

2. **El pool de texturas del renderer software es de 128** (`RLSW_MAX_TEXTURES`,
   rlsw.h). El loader glTF de raylib sube cada map SIN deduplicar (albedo +
   normal + emissive + metal/rough por material): un VRM HQ sube ~50 texturas
   por carga. Tras 2-3 cargas el pool se agota (`swGenTextures` ->
   `SW_OUT_OF_MEMORY`) y TODA textura siguiente falla -> modelos sin textura.
   En GL real no hay pool de 128, por eso en escritorio el defecto era
   invisible y solo aparecía en sandbox (RLSW).

Nota: `tools/portraits_sheet.c` ya documentó este mismo pool y lo esquivaba
con "un proceso por VRM". El visor cicla modelos en un proceso, así que ahí
el defecto era inevitable.

## Fix aplicado (en repo)
`tools/chars/vrm_viewer.c` (`CargarActual`): antes de `UnloadModel`, liberar
cada textura de cada map de cada material con `rlUnloadTexture` (saltándose
el id de la textura por defecto). `UnloadModel` sigue haciendo el `RL_FREE`
de maps; NO se usa `UnloadMaterial` aquí (sería doble free del array maps).

## Verificación
- Batch `vrm_viewer --base assets/characters_opt --snap` (34 VRM x 4 vistas):
  fallos de textura **1602 -> 0**.
- A/B numérico del MISMO asset (8861982719771861728__lo6000, último del
  batch, el peor caso pre-fix): píxeles no-fondo saturación media **0.0 ->
  44.3** (p90 0 -> 243) = con texturas.
- `build.sh` PLATFORM_MEMORY: 0 warnings; smoke 25 s exit 124.
- `vrm_metrics`/`vrm_bench` no afectados (un modelo por proceso / sin pool).
