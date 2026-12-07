# Candidatos de personaje (material de decision)

Generados en sandbox. NO son verificacion acumulada: son opciones para el
veredicto del administrador; se borran o reemplazan con cada ronda.

## Ronda 1: `vroid_recolor/` (pipeline VRM aprobado, veredicto pendiente)

Base: AvatarSample_A (oficial VRoid, licencia de uso libre con edicion).

- `base_original.png`: personaje tal cual sale de la herramienta (castano,
  chaqueta beige).
- `variante_rubi.png`: recolor de textura multiplicativo (pelo a rubio -> salio
  castano claro por el sombreado horneado; proxima pasada con recolor HSV).
- `variante_rosa.png`: recolor multiplicativo exitoso (pelo rosa, ropa oscura).

Metodo: las texturas del VRM son editables por material (5 texturas por
variante, PIL/numpy sobre los pixeles embebidos). Esto mismo es el mecanismo de
personalizacion de color in-game (tinte/variantes de textura).

Limite reconocido: recolor solos no bastan; el administrador pide personajes
genuinamente distintos. De ahi la ronda 2.

## Ronda 2: `m3_modular/` (opcion B probada; LICENCIA SIN RESOLVER)

Base: piezas modulares del pack `memelotsqui/character-assets` (usado por
CharacterStudio / M3-org, codigo MIT). 2 familias de personaje, cada prenda,
peinado y accesorio es un VRM separado que comparte un rig identico (198 huesos,
diferencia maxima 0.0 entre piezas).

Ensamblado headless verificado en sandbox (ver `docs/TECNICAS.md` sección 7):
- char1: cuerpo + ojos + coleta + hoodie + cargo + zapatillas.
- char2: cuerpo + ojos + dreds + tanktop + falda + botas + media chaqueta.

Estilo: anime 3D streetwear, mid-poly (cuerpo completo ~5.800 verts), rig
estandar compatible con VRM/Mixamo.

**BLOQUEO:** el pack de assets NO tiene licencia declarada (ni
`memelotsqui/character-assets` ni `m3-org/loot-assets`; GitHub la reporta como
null). Sin licencia es "todos los derechos reservados": NO se puede vendorizar
en el juego GPL. Estos renders son solo material de decision visual. Si esta
via se elige, hay que pedir permiso/licitencia al autor o encontrar un pack
modular equivalente con licencia libre (CC0/CC-BY).

## Ronda 3 (2026-12-06): dos fuentes externas descargadas en sandbox

### `cc0_100avatars/` — 100Avatars de Polygonal Mind (CC-BY 4.0)

12 VRMs de muestra + 49 previews + hojas de contacto, de un catalogo de 500.
Veredicto IA: low-poly memorico/absurdo, encaje estetico BAJO con mid-poly
anime PS2; valor real como banco de pruebas del pipeline VRM (P4 #14).
Detalle en su README.

### `itch_lbg_studios/` — LBG Studios via itch.io (CC0 1.0)

8 avatares anime cyber-fantasy/dark sci-fi (docs + thumbnails de los 8,
2 VRMs de muestra completos, hoja de contacto). Primera descarga itch.io
exitosa desde sandbox; receta documentada en `docs/TECNICAS.md` §1.5.
Veredicto IA: encaje estetico PARCIAL (estilo anime mid-poly compatible,
tematica ajena al touge). Mejor banco de pruebas VRM disponible hasta ahora.

## Capturas del visor (`capturas_viewer/`)

Capturas reales de los 14 VRMs candidatos generadas con `vrm_viewer` (loader
del juego), 4 vistas por modelo + 2 controles del juego en idénticas
condiciones sandbox. Métricas exactas por modelo (tris/skins/materiales) y
advertencias de lectura en su README. Conclusión IA: 100Avatars cumplen
presupuesto (P1) de sobra pero frenan por estética; LBG tienen el estilo
anime mejor pero llegan con 7 skins/24 materiales que exigen optimización;
el techo común sigue siendo el P0 #14.

## LIMPIEZA 2026-12-07 (orden del admin)

Todas las rondas quedaron DESCARTADAS por el triage de 2026-12-07
(`../TRIAGE-2026-12-07.md`): referencial vigente = Sierra + ALLMIND (los 2
controles del juego). Borrados del repo: modelos 100Avatars, itch_lbg_studios
completo, renders m3_modular (ronda 2, licencia sin resolver), vroid_recolor
(ronda 1), previews y biblioteca itch_cc0. Queda solo este README, la licencia
CC-BY, hojas de contacto y las capturas de los 2 controles. Las descargas
crudas viven fuera del repo (releases si se necesitan de nuevo).
