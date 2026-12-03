# Licencias de los assets

## Coches

Todos los modelos son CC0 o royalty-free salvo nota. No se requiere
atribucion, pero se documenta el origen de cada pack.

| Pack | Origen | Licencia | Notas |
|---|---|---|---|
| `cosmo/` | [Cosmo - Low Poly Cars](https://cosmo-art.itch.io/low-poly-cars) | CC0 | 12 modelos GLB originales del pack; unico pack seleccionado en la primera revision |
| `ggbot/` | [GGBotNet - PSX Style Cars](https://ggbot.itch.io/psx-style-cars) | CC0 | 8 coches PSX (OBJ) con variantes de color convertidos a GLB con texturas embebidas; incluye policia y taxi |
| `kokori/` | [Kokori - Anime-Style Tofu Car](https://kokori-studio.itch.io/anime-style-tofu-car) | CC0 (LICENSE-kokori.txt) | Coche repartidor de tofu estilo anime/Initial D, colores por material |
| `designersoup2/` | [designersoup - Low Poly Car Pack Vol 2](https://designersoup.itch.io/designersoups-low-poly-car-pack-vol-2) | Royalty-free (LICENSE-designersoup2.txt) | 5 coches JDM/clasicos (Toro86, Stuttgart996, Tois08 GT, Smarty, Multiplx); materiales solidos por pieza |
| `nepenthe/` | [Nepenthe - JDM Style LowPoly Car Pack](https://nep3nthe.itch.io/jdm-style-lowpoly-car-pack-nepenthe) | Sin licencia explicita en la pagina (name your own price) | 5 coches JDM low-poly; evaluar antes de usar en produccion |
| `boggle/` | [boggle - PSX Car 2 Seater Coupe](https://boggle.itch.io/2-seater-coupe) | Sin licencia explicita en la pagina (gratuito) | Coupe japones PSX con 5 variantes de color embebidas |

Descartados tras la revision (estilo demasiado chibi/cartoon para la
vision del juego): kenney, quaternius, rgsdev y designersoup Vol 1. Los
modelos de decoracion dictaminados PASA (conos y caja de Kenney) viven
en `assets/decor/`.

Conversiones hechas con assimp 5.4 (`assimp export entrada.fbx salida.glb`),
texturas embebidas cuando el original las tenia.

## Pistas

| Asset | Origen | Licencia | Notas |
|---|---|---|---|
| `assets/tracks/alpine-1.glb` | [TORCS](https://sourceforge.net/projects/torcs/) pista `alpine-1` | **GPL-2.0** | Montana con desnivel real; convertida de `.acc`/`.rgb` a GLB con texturas embebidas |
| `assets/tracks/alpine-2.glb` | [TORCS](https://sourceforge.net/projects/torcs/) pista `alpine-2` | **GPL-2.0** | Variante mas corta de la misma familia |

**ADVERTENCIA**: las pistas alpinas son arte derivado de TORCS, que es
GPL-2.0. Mientras se distribuyan dentro del juego, el juego debe
distribuirse como GPL-2.0 (o compatible). Si el proyecto quiere otra
licencia en el futuro, estas pistas tendrian que reemplazarse por
assets CC0/CC-BY propios.

Coches de nepenthe y boggle no tienen licencia explicita en su pagina:
solo usarlos para prototipar o pedir permiso al autor antes de una
version distribuible.
