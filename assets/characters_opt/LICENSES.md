# Licencias — assets/characters_opt

Variantes OPTIMIZADAS (P1 de PLAN-PRODUCTO) de los `.vrm` de
`assets/characters/`, generadas por ALFA con `tools/chars/vrm_optimize.py`
(decimate por rejilla a presupuesto de tris + reduccion de texturas a 1024
(lo16000) / 512 (lo6000), siempre PNG por limitacion de raylib con JPEG).

**Son los MISMOS modelos de VRoid Hub con sus mismas licencias**: la fuente,
el autor y la ficha de cada uno viven en
`docs/personajes/vroid_hub/CREDITS.md` (credito obligatorio en pantalla).
Nada nuevo entra en esta carpeta sin pasar por esa verificacion.

Los originales NO se tocan (invariantes); estas variantes son derivados para
uso in-world/LOD. Regenerables en cualquier momento:

    python3 tools/chars/vrm_optimize.py
