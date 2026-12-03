# Licencias de los assets

## Coches

Todos los modelos son CC0 o royalty-free salvo nota. No se requiere
atribucion, pero se documenta el origen de cada pack.

| Pack | Origen | Licencia | Notas |
|---|---|---|---|
| `cosmo/` | [Cosmo - Low Poly Cars](https://cosmo-art.itch.io/low-poly-cars) | CC0 | 12 modelos GLB del pack; todos PASA en el dictamen |
| `ggbot/` | [GGBotNet - PSX Style Cars](https://ggbot.itch.io/psx-style-cars) | CC0 | Solo `Car06` (coche oxidado) sobrevivio el dictamen; el resto usa una textura gris plana sin detalle |
| `boggle/` | [boggle - PSX Car 2 Seater Coupe](https://boggle.itch.io/2-seater-coupe) | Sin licencia explicita en la pagina (gratuito) | Coupe PSX; se conservan `Coupe.glb` (media pieza, util como decoracion) y `Coupe_crystal_white.glb` (completo); el color de carroceria se aplica por codigo (tecla C), las variantes de color se eliminaron |

Descartados tras el dictamen (VEREDICTOS.md): designersoup2 y kokori
(colores planos por `baseColorFactor`, sin texturas), nepenthe (igual, ademas
ilegible en el visor), las 30 variantes grises de ggbot y las 3 variantes
de color de boggle. Anteriores: kenney, quaternius, rgsdev y designersoup
Vol 1 (estilo chibi). Los modelos de decoracion dictaminados PASA (conos y
caja de Kenney) viven en `assets/decor/`.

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

Coches de boggle no tienen licencia explicita en su pagina: solo usarlos
para prototipar o pedir permiso al autor antes de una version
distribuible.

El dictamen completo modelo por modelo esta en `VEREDICTOS.md`.
