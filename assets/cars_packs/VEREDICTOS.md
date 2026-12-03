# Veredicto de coches (revision 3)

Dictamen del usuario sobre los packs de la segunda tanda. PASA = entra al
juego; NO PASA = eliminado del repo.

## Resultado

| Modelo | Veredicto | Notas |
|---|---|---|
| `boggle/boggle__Coupe.glb` | PASA | Literalmente medio coche, barato; util como decoracion o pieza |
| `boggle/boggle__Coupe_crystal_white.glb` | PASA | Modelo completo; textura basica pero funcional |
| `boggle/boggle__Coupe_laser_blue.glb` | NO PASA | Variante de color redundante: el color se edita por codigo |
| `boggle/boggle__Coupe_noble_green.glb` | NO PASA | Igual |
| `boggle/boggle__Coupe_sunrise_red.glb` | NO PASA | Igual |
| `cosmo/*` (12 modelos) | PASA | Armor, coupe, fenyr, ghini, italia, jeep, kamaro, lamb, mobil, police, rally, van; luces blancas cosmeticas |
| `designersoup2/*` (5 modelos) | NO PASA | Sin textura: usan `baseColorFactor` (colores planos por material), no es fallo del visor |
| `ggbot/Car06` | PASA | Coche oxidado; util pendiente de definir |
| `ggbot/*` (30 modelos) | NO PASA | Textura gris plana multiplicada por factor 0.6, sin detalle |
| `kokori/TofuCar` | NO PASA | Sin textura y spawnea demasiado alto |
| `nepenthe/*` (5 modelos) | NO PASA | Sin textura (baseColorFactor); el modelo ni se veia en el visor |

## Nota tecnica

Los "sin textura" no son un fallo del visor: los GLB de designersoup2,
kokori y nepenthe no contienen ninguna imagen; su color vive en el
`baseColorFactor` de cada material (colores planos). Los ggbot si traen
textura, pero es un plano gris multiplicado por 0.6. Las variantes de
color de boggle son el mismo modelo con otra textura: el color se
aplica ahora por codigo (tecla C en el juego), asi que las variantes
se eliminaron.
