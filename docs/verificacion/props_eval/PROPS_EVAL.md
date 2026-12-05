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

## Pendiente para tanda 2 (props japoneses)

- **Torii, linternas dōrō, vending machines, sakura**: los mejores packs
  (Sketchfab CC-0 filter, api.poly.pizza) exigen login OAuth/API key para
  descargar. El pack de itch.io con los 31 modelos exactos (reodesuxz,
  "Low Poly Japanese Town Pack") está descartado por su licencia
  "no redistribution" (incompatible con incluir GLBs en repo GPL).
- Alternativa en estudio: OGA búsqueda está bloqueada desde el sandbox
  (200 con formulario vacío); solo descarga directa de URLs conocidas.
  Vía abierta: pedir al administrador una API key de poly.pizza (gratuita)
  o descargar manualmente de Sketchfab los CC-0 elegidos.

## Verificación

- Renders: `gcc propsnap.c + libraylib.a` sin X server, 22 objetos KayKit +
  20 props Kenney, 3 vistas c/u (se incluyen 2 vistas KayKit / 1 Kenney).
- `japon_test`: TODO OK (0 fallos) en el push de esta tanda.
