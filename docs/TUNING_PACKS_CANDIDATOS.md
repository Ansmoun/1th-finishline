# Packs de tuning libres — candidatos verificados (M5)

Verificación de ALFA (2026-12-05) para la tarea "si existen packs de tuning
libres con licencia verificable, descargarlos (por el canal Drive si son
pesados)". Fuentes comprobadas contra la página del propio autor/agregador
(el veredicto de estilo/estética siempre es del admin).

## Recomendado: Kenney — Car Kit

- URL: https://kenney.nl/assets/car-kit (también en
  https://opengameart.org/content/car-kit, uploader Kenney)
- Licencia: **CC0 1.0** (declarada en la página del pack y en el propio zip).
- Contenido: 45+ modelos low-poly (sedan, van, ambulance, ...) **incluye 8
  modelos de llanta SEPARADOS**, pensados para integrarlos aparte — exacto
  para la regla M5 de "llantas reemplazables por packs de tuning".
- Formatos: FBX, OBJ y **glTF/GLB** (importable directo con raylib, mismo
  pipeline que los coches; sin conversión).
- Peso del pack completo: ~4.8 MB comprimido (las llantas sueltas son
  GLB de decenas de KB).
- Integración sugerida: extraer solo las llantas GLB que se usen, un
  activo vigente = una copia en historial (docs/REPO_PESO.md §2). El pack
  completo va por el canal Drive si el admin quiere todo.

## Alternativa: Quaternius — Cars Pack

- URL: https://quaternius.com/packs/cars.html (espejo en
  https://quaternius.itch.io/lowpoly-cars y
  https://poly.pizza/bundle/Cars-Bundle-FE5IWe6OMk)
- Licencia: **CC0** en la página del pack (8 coches, FBX/OBJ/Blend).
- **CUIDADO**: Quaternius migró los packs NUEVOS a la Quaternius Asset
  License (QAL, 2026-08-28), que NO permite redistribuir los assets tal
  cual. Verificar la licencia EN LA PÁGINA del pack en el momento de
  descargar: solo usar packs que digan CC0 ese día. El Cars Pack dice CC0
  a la fecha de esta verificación.
- Nota: los coches son low-poly estilizados, no réplicas stock; útil como
  piezas (parachoques, spoilers no vienen separados — es coche entero), su
  valor aquí es menor que el Car Kit de Kenney. Las llantas NO vienen
  separadas en este pack.

## Descartados / no aplicables

- **Kenney Racing Pack / Racing Kit**: 2D top-down y tiles de pista; sin
  llantas 3D. No aplica.
- **Sketchfab (CC0 wheel packs)**: descarga requiere login; candidato para
  que el administrador los baje manualmente por el canal Drive si quiere
  llantas de mayor detalle. Buscar filtro "Downloadable + CC0" +
  "wheel/rim/tire".

## Plan de integración propuesto (pendiente de aprobar con el admin)

1. Descargar Car Kit (Kenney) y extraer las 8 llantas GLB → canal Drive o
   directo (peso trivial).
2. Auditor con `tools/cars/check_glb.py` + carga en `car_audit.c` (las
   llantas Kenney tienen pivote central; verificar escala vs ruedas VDrift
   y normalizar en conversión).
3. Alta como opciones de rueda en el sistema de tuning (M3 unidad 2),
   reutilizando `ModelDrawWheels` (firma `slot, offset, steer, spin`;
   pivote correcto T(-ctr)→rot→T(ctr), PRIMORDIAL #7).
4. CC0: sin obligación de crédito; aun así añadir fila de procedencia en
   `assets/cars/LICENSES.md` (trazabilidad, política del repo).
