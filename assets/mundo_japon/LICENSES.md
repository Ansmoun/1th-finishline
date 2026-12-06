# Licencias — assets/mundo_japon (mundo abierto Japon/Akagi)

Estado 2026-12-06 (auditoria Q5 de ALFA). Regenerables con
`tools/mundo_japon/` (modulo de BRAVO; ver `docs/TECNICAS.md`).

| Archivo | Origen | Licencia |
|---|---|---|
| `roads.bin` `rails.bin` `buildings.bin` `fine.bin` `tiles.bin` `overview.u16` `tiles/` | Generados por `tools/mundo_japon/` (trabajo propio del proyecto, datos OSM/altura de fuentes abiertas segun TECNICAS) | Trabajo propio |
| `ground.png` `ground_town.png` `road.png` `wall.png` `tree.png` `veg.png` `signs.png` | Generados proceduralmente por el proyecto (texturas por codigo, `textures_lib`) | Trabajo propio (CC0 1.0) |
| `meta.json` `japon_meta.h` `preview.png` | Generados por el proyecto | Trabajo propio (CC0 1.0) |

NOTA Q5: verificar en `docs/TECNICAS.md` la fuente exacta de la altura/OSM
usada por `tools/mundo_japon/` y anotarla aqui si proviene de un servicio con
terminos propios (© OpenStreetMap contributors, ODbL, si se uso OSM).
