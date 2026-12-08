# Prototipo v2: casas minka sobre huellas OSM reales

Respuesta a las dos críticas del prototipo shophouse v1 ("falta detalle",
"techos a medias"). Generador: `tools/decor/build_osm_house.py`.

## Qué cambia respecto a v1

- La huella NO es una caja: es un polígono real de OpenStreetMap
  (city_cell_*.json, 741 casas candidatas medidas). La cumbrera corre
  paralela al muro más largo real de la casa.
- El techo se construye arista por arista sobre la huella (expandida
  0.45 m = alero): gabled (cumbrera completa, frontón vertical) o hipped
  (cumbrera acortada 22% por lado = faldón de cadera).
- Detalle añadido: líneas de teja cada ~0.33 m en todos los faldones,
  capuchón de cumbrera (ongi) con remates, friso + sofito cerrando el
  alero, esquinales de madera en las esquinas reales, ventanas con marco
  de madera y derrame, puerta con genkan (escalón), zócalo de cimentación.
- Winding: RLSW hace backface culling y ilumina por normal; todas las
  caras se emiten con orientación automática hacia fuera (oquad). Los
  muros inward quedaban negros — hallazgo documentado para TECNICAS.

## Variantes (huellas reales)

| variante | way OSM   | vértices | área    | plantas | techo  | tris |
|----------|-----------|----------|---------|---------|--------|------|
| minka_a  | 126783290 | 4        | 97.5 m² | 1       | gabled | 540  |
| minka_b  | 740443604 | 6        | 131 m²  | 2       | gabled | 572  |
| minka_c  | 1055932717| 8        | 161 m²  | 1       | hipped | 756  |

check_decor: 3/3 OK, 1,868 tris total (presupuesto 3000/objeto OK).
Capturas: 3 vistas por variante (front34/front/side).

REGLA DEL ADMIN: los GLB NO se suben al repo hasta su aprobacion; solo
capturas PNG. Los GLB viven en /tmp hasta el veredicto.

## Verificación

- check_decor.py 3/3 OK (y=0 apoyo, un prim por material, tris OK).
- Inspección numérica de normales: muros hacia fuera (4/2 tris ambiguos
  = remates, no muros).
- Conteo de píxeles por color: muros crema x6 vs iteración anterior,
  madera x2 — la iluminación quedó correcta.
- Visor (análisis visual): minka_b SÍ muestra muros claros, ventanas en
  ambas plantas, techo a dos aguas con cumbrera y alero, sin caras
  negras. minka_a muestra puerta con escalón y muros claros.

## Pendiente del administrador

- Veredicto visual de las 3 variantes (¿detalle suficiente?, ¿techos ya
  no "a medias"?).
- Si OK: extender a generar por clasificación masiva (741 casas) y
  conectar con buildings.bin v2 (campo style).

## Feedback del admin (pendiente de resolver)

- Disenos "no mal pero muy genericos": falta texturado (los GLB son
  baseColorFactor plano).
- "Techos buggeados": revisar visualmente con zoom antes de la proxima
  iteracion (sospechas: lineas de teja en faldones irregulares, remates
  de cumbrera sobre huellas no rectangulares).
