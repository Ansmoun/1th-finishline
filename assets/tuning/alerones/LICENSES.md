# Licencias — alerones de tuning GLB (hito 2, separados)

8 alerones en coordenadas de pieza: origen en la base de los soportes,
centrado en X, arriba = +Y, largo del coche = Z. El juego los ancla al
maletero con medidas del bbox de cada coche (tuning.c, variantes 5-12).
CADA opcion del taller monta exactamente 1 aleron (orden del admin
2026-12-12 pm; antes los kits venian con varias alas y soportes
entremezclados en una sola malla).

| Archivo                    | Pieza                                  | Autor        | Licencia  | Origen                                                    |
|----------------------------|----------------------------------------|--------------|-----------|-----------------------------------------------------------|
| aleron-gt-bajo.glb         | "Big Country Labs Style Spoiler Wing"  | Socksthecat  | CC-BY 4.0 | sketchfab.com/3d-models/a0e040a6c7aa40babe210e9e7637a846  |
| aleron-gt-cuello.glb       | "Big Country Labs Style Spoiler Wing"  | Socksthecat  | CC-BY 4.0 | sketchfab.com/3d-models/a0e040a6c7aa40babe210e9e7637a846  |
| aleron-gt-plano.glb        | "Big Country Labs Style Spoiler Wing"  | Socksthecat  | CC-BY 4.0 | sketchfab.com/3d-models/a0e040a6c7aa40babe210e9e7637a846  |
| aleron-gt-medio.glb        | "Big Country Labs Style Spoiler Wing"  | Socksthecat  | CC-BY 4.0 | sketchfab.com/3d-models/a0e040a6c7aa40babe210e9e7637a846  |
| aleron-gt-alto.glb         | "Big Country Labs Style Spoiler Wing"  | Socksthecat  | CC-BY 4.0 | sketchfab.com/3d-models/a0e040a6c7aa40babe210e9e7637a846  |
| aleron-devpoly-a.glb       | "Ultimate Car Spoiler Pack"            | DevPoly3D    | CC-BY 4.0 | sketchfab.com/3d-models/61834dfc0ef444e8a41e10477dd5318c  |
| aleron-devpoly-b.glb       | "Ultimate Car Spoiler Pack"            | DevPoly3D    | CC-BY 4.0 | sketchfab.com/3d-models/61834dfc0ef444e8a41e10477dd5318c  |
| aleron-devpoly-c.glb       | "Ultimate Car Spoiler Pack"            | DevPoly3D    | CC-BY 4.0 | sketchfab.com/3d-models/61834dfc0ef444e8a41e10477dd5318c  |

- Descarga: 2026-12-12 via API de Sketchfab con token del admin (sesion BRAVO).
- Separacion: tools/cars/split_alerones.py (componentes conexas por isla,
  1 ala + 1 par de soportes por GLB, base rebasada a z=0). Sondas de cada
  GLB: centro_x = 0.000, base z = 0.000, 80-3436 tris.
- BCL (5638 tris crudos, 238 islas): el kit traia 1 ala + 7 pares de
  soportes a distintas alturas. Las 5 variantes GT combinas el ala con
  cada par; "GT alto" usa los soportes altos del kit con el ala recolocada
  sobre ellos (el kit no traia ala a esa altura: reconstruccion a validar
  por el admin en la lamina).
- DevPoly (412 tris crudos, 26 islas): 3 disenos separados por columna |x|.
  Los fragmentos sin pareja quedaron fuera; el pack original trae 19
  variantes en fila (solo 3 reconstruibles limpio).

- Veredicto estetico por lamina: ia-read/laminas-sesion-2026-12-12/
  (hoja_tuning.png y siguientes de la sesion).

## Lancer VI (2026-12-12 tarde)

| Archivo                    | Pieza                                  | Autor        | Licencia  | Origen                                                    |
|----------------------------|----------------------------------------|--------------|-----------|-----------------------------------------------------------|
| aleron-evo6-a.glb          | "Body kit Mitsubishi Lancer VI Spoiler" | Oppenheimer | CC-BY 4.0 | sketchfab.com/3d-models/d0946ffef98a4f50bb7db2142308dea5  |
| aleron-evo6-b.glb          | "Body kit Mitsubishi Lancer VI Spoiler" | Oppenheimer | CC-BY 4.0 | sketchfab.com/3d-models/d0946ffef98a4f50bb7db2142308dea5  |
| aleron-evo6-c.glb          | "Body kit Mitsubishi Lancer VI Spoiler" | Oppenheimer | CC-BY 4.0 | sketchfab.com/3d-models/d0946ffef98a4f50bb7db2142308dea5  |
| aleron-evo6-d.glb          | "Body kit Mitsubishi Lancer VI Spoiler" | Oppenheimer | CC-BY 4.0 | sketchfab.com/3d-models/d0946ffef98a4f50bb7db2142308dea5  |

- 4 alas del kit de Oppenheimer separadas por malla (Wing1-Wing4), escala
  x0.39 (ancho 1.25-1.52 m), base z=0, centro x=0, material plano blanco
  pintable. 4172-11292 tris por pieza. Lamina: ia-read/laminas-tuning-2026-12-12/.

## Universales (2026-12-12 tarde, 2a tanda)

| Archivo                    | Pieza                                  | Autor        | Licencia  | Origen                                                    |
|----------------------------|----------------------------------------|--------------|-----------|-----------------------------------------------------------|
| aleron-jolly.glb           | "Universal Custom Car Spoiler"         | JollyFox     | CC-BY 4.0 | sketchfab.com/3d-models/bdbc8cc1ab344e59beba76c76184a11a  |
| aleron-uni1.glb            | "Universal Spoiler 1"                  | the_86_guy   | CC-BY 4.0 | sketchfab.com/3d-models/5e118ed64b6b4cdb9b5a2931c06a0bc4  |
| aleron-uni2.glb            | "Universal Spoiler 2"                  | the_86_guy   | CC-BY 4.0 | sketchfab.com/3d-models/d5ba2afc8faa496d95b64cb985b94a69  |
| aleron-gt3rs.glb           | "Porsche GT3RS Spoiler"                | jessehuggan70 | CC-BY 4.0 | sketchfab.com/3d-models/fe126d37ddeb4dcb86b2be94e4dfdbf6 |

- jolly/uni1/uni2 a escala real; gt3rs x0.138 (1.60 m de ancho).
  508-3072 tris. Misma convencion Z-up que evo6 (base z=0, centro x=0).
- Ingesta: tools/cars/ingesta_alerones2.py. Laminas: hoja_alerones2.png.
- Nota: aleron-bcl descartado como duplicado del kit BCL ya separado
  (aleron-gt-*).
