# assets/decor/nature — Naturaleza (Quaternius)

Set "Ultimate Nature Pack" de Quaternius, descargado de OpenGameArt.
OBJ+MTL originales convertidos a GLB 2.0 con el conversor propio
(`tools/decor/obj2glb.py`, Y-up, un prim por material).

| Pack | Autor | Licencia | Fuente |
|------|-------|----------|--------|
| Ultimate Nature Pack (27 objetos) | Quaternius | CC0 1.0 Universal | https://opengameart.org/content/low-poly-nature-pack-1 |

Licencia confirmada en el archivo de licencia incluido dentro del propio zip
(`ultimate_nature_pack_by_quaternius_1.zip`, texto CC0 1.0 de creativecommons.org).

## Objetos incluidos (27 GLB)

- Arboles verdes: PineTree_1..5, CommonTree_1..5
- Arboles otono: PineTree_Autumn_1..2, CommonTree_Autumn_1..2
- Rocas: Rock_1..4, Rock_Moss_1..2
- Arbustos: Bush_1..2, BushBerries_1..2
- Otros: TreeStump, WoodLog, Grass

## Notas

- Presupuesto total del set: 33,054 tris / 3.6 MB, sin texturas
  (colores por vertice-material via baseColorFactor, cero PBR).
- Convencion del juego: up = +Y, todos los objetos apoyan en y=0
  (tolerancia 0.05; verificado con `tools/decor/check_decor.py`).
- Tris por objeto: rocas 70-128, arbustos 192-892, arboles 1352-2952.
  Los arboles son near-field (pocas instancias); el far decor sigue siendo
  billboard (s_decor + tree.png).
- Uso previsto: decoracion del mundo abierto de Gunma (estetica de montana
  japonesa). NO aplica a coches/personajes (dominio ALFA).
