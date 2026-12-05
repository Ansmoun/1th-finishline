# props_eval — Evaluación de candidatos de decoración (solo capturas)

Tanda 1 (2026-12-05, BRAVO). Ningún GLB/gltf de esta tanda entró al juego ni
a `assets/`: son CANDIDATOS. Cada asset va con captura renderizada para que
el administrador evalúe el look sin descargar el modelo.

Método: renders con `tools/decor/propsnap.c` (raylib software RLSW, ventana
oculta, sin X server). Las capturas están corregidas: Y-flip (TECNICAS §4) e
intercambio R/B (TECNICAS §3) — los colores de los PNG son los reales.
Vistas: `_front34` (3/4) y `_front` (frontal). Fondo verde = rejilla de suelo.

## Pack 1: KayKit — City Builder Bits 1.0 (RECOMENDADO)

- Fuente: https://kaylousberg.itch.io/city-builder-bits ( itch.io, descarga gratuita )
- Licencia: **CC0** (License.txt del zip: "Creative Commons Zero")
- 41 modelos, glTF+bin+textura compartida (`citybits_texture.png`), estilo
  mid-poly vibrante — el look de DIRECCIÓN §1bis, claramente superior al
  Kenney plano.
- Presupuesto medido (total pack sin la base modular): 26,753 tris;
  edificios 444-1,885 tris cada uno, street props 18-636 tris.
- Capturas: `kaykit_city_bits/`

Recomendación por objeto:

| Asset | Tris | Uso propuesto | Nota |
|-------|------|---------------|------|
| building_A..H | 444-1,885 | Pueblo (Matsuida/town tiles) | La pieza clave: 8 edificios modulares vibrantes. `*_withoutBase` integra mejor con nuestro terreno (sin placa de podio); ver comparación `building_A` vs `building_A_withoutBase` |
| streetlight | 176 | Farolas del pueblo y arcén | Limpias, escala buena |
| trafficlight_A/B/C | 444-636 | Cruces del pueblo | C es la más vertical (la más cercana al estilo japonés) |
| bench | — | Mobiliario urbano | — |
| dumpster | 126 | Tras de edificios | — |
| firehydrant | 180 | Opcional | Es hidrante americano; en Japón hay postes de bocas de agua — decidir |
| trash_A/B | 18 | Papeleras | Ultra baratos |
| watertower | 146 | Silueta del pueblo | — |
| bush | 72 | Relleno | Tenemos ya los Quaternius (mejores) |
| box_A/B | — | Traseras de tiendas | — |
| car_* (5) | 1,194-1,256 | NO propuesto | Ya tenemos catálogo propio de 14 coches |
| road_* (6) | 58-172 | NO propuesto | Nuestras carreteras son procedurales (pipeline §5) |
| base | — | NO propuesto | Podio modular, no aplica |

## Pack 2: Kenney — City Kit (Roads) 2.2 (CONTRASTE, no recomendado)

- Fuente: https://opengameart.org/content/city-kit-roads
- Licencia: **CC0**
- Capturas: `kenney_roads/` (solo vista 3/4 de los 20 props que habían
  pasado el validador)
- **Cumple la regla del administrador**: ver las capturas lado a lado con
  KayKit confirma el look "Kenney plano/chibi" (proporciones cortas,
  colormap plano). Se aparca como última opción salvo piezas puntuales que
  el administrador apruebe (p.ej. señales de carretera si KayKit no cubre).

## Tanda 2 (2026-12-05): edificación Gunma + props japoneses

### Aesthetic brief Gunma (búsqueda documental)

Qué define los edificios de la zona (referencias: minka, onsen towns,
shōtengai Shōwa, Tomioka):

- **Minka rural**: 1-2 plantas, tejado a dos aguas de teja kawara o paja,
  frontón gable con composición de vigas (Gunma tiene variante propia con
  adorno suzume-odori en el caballete), vigas de madera vistas.
- **Ryokan/shophouse Taishō-Shōwa** (Ikaho, Shibu): fachada estrecha de
  madera con celosías, 2-3 plantas escalonadas siguiendo la cuesta.
- **Shōtengai Shōwa**: locales de 2 plantas, fachada de estuco/teja crema o
  ocre, toldos, letreros con kanji, toldos verticales, mucho cableado aéreo
  (postes eléctricos densos), vending machines en la acera.
- **Ladrillo rojo Meiji** (Tomioka Silk Mill): hito puntual, no base.
- Paleta: techos gris-azul oscuro (kawara), muros crema/beige/ madera oscura,
  acentos rojo torii / rojo ladrillo, verde arrozales.

### Resultado de la búsqueda en el catálogo CC0 de OGA

Vía nueva abierta: espejos `zuujis-cc0/opengameart-3d-art-1..28` en GitHub
(2.770 assets CC0 de OGA, navegables por MANIFEST.tsv sin la web de OGA).
Recorrido completo por keyword (japan, shrine, torii, temple, house, town...):

- **NO EXISTEN casas/edificios japoneses en el catálogo CC0 de OGA.**
  Todo el stock de edificación es occidental/medieval (KayKit, Kenney,
  victoriano, soviético, maya...). Por eso Kenney/KayKit "matan Gunma":
  son lo que hay.
- **Encontrado y aprobable**: `voxel-vending-machine` (CC0, OBJ+MTL+PNG de
  paleta). Convertido con `obj2glb.py` (nuevo: soporte de textura map_Kd
  embebida en el GLB). Capturas: `oga/vending_machine_*.png` — cuerpo gris
  oscuro, puerta roja, productos de colores dentro. 2.340 tris. RECOMENDADO.
- Descartados: `modular-temple-3d-models` (es un templo de puzzle-láser
  fantasy, no japonés), `cozy-town` (solo .blend, sin Blender en sandbox),
  `vending-machines-low-poly-style` y `arcade-machine-pack` (solo FBX, sin
  conversor FBX en sandbox).
- Kenney re-renderizado CON textura (las capturas tanda 1 salían blancas
  porque el GLB referencia `Textures/colormap.png` externa y no la copié al
  lado; corregido en `kenney_roads/` — sigue siendo look plano/chibi).

### Vías para los EDIFICIOS japoneses (decisión del administrador)

1. **(RECOMENDADA) Generación procedural de shophouses shōwa**: escribimos
   un generador tipo `build_townhouses.py` que emite GLBs paramétricos
   (fachada estrecha, 1-2 plantas, kawara a dos aguas, toldo, letrero,
   paleta Gunma del brief). Licencia limpia, presupuesto de tris controlado,
   coherente con el pipeline §5 (todo lo del terreno ya es procedural).
2. API key gratuita de poly.pizza (desbloquea el archivo Google Poly:
   hay torii, linternas y casas japonesas CC-0 con descarga GLB directa).
3. Descarga manual del administrador en Sketchfab (filtro CC0) y me pasas
   los archivos: los convierto/valido/licencio igual que el resto.

### Pendiente (props japoneses puntuales)

- Torii, linternas dōrō, sakura: mismas vías 2/3 de arriba. El pack de
  itch.io (reodesuxz, 31 modelos exactos) sigue descartado por su licencia
  "no redistribution".

## Aprobados por el administrador (tanda 1)

- KayKit: `box_A/box_B` (cajas), señales de tráfico, barreras de obra y
  semáforos — conceptos aprobados; pendiente decisión final de qué entrará.
- Edificios y decorativos KayKit/Kenney: RECHAZADOS (muy flat, matan Gunma).

## Verificación

- Renders: `gcc propsnap.c + libraylib.a` sin X server, 22 objetos KayKit +
  20 props Kenney, 3 vistas c/u (se incluyen 2 vistas KayKit / 1 Kenney).
- Tanda 2: vending machine renderizada con textura; Kenney re-render con
  colormap. `obj2glb.py` ampliado (map_Kd embebido). `japon_test`: TODO OK
  (0 fallos) en cada push.
