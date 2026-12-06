> **DIRECCIÓN CANCELADA (ACTUALIZACION-2026-12-05).** Descargar packs de tuning de otros
> proyectos fue descartado: las piezas visuales serán propias (Wings 3D / procedurales).
> Solo referencia histórica. Plan vigente: `docs/PLAN-PRODUCTO.md`.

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

## Integración (COMPLETADA, 2026-12-05)

1. Car Kit 3.1 descargado vía python3 urllib (canal directo, peso trivial);
   CC0 verificado dos veces (página OGA + License.txt interno).
2. Las 8 llantas GLB en `assets/tuning/llantas/` (+ `Textures/colormap.png`,
   12 KB, referenciado por los GLB) y procedencia en su `LICENSES.md`.
3. `TuningCycleWheels` en src/tuning.c (tecla U en el garaje; 0 = originales,
   1-8 = sets Kenney): cache estático de los 8 GLB cargados una vez, escala
   horneada en los vértices al diámetro original medido por rueda, pivote
   `wheelCtr[k]`/`wheelFront[k]` intactos; los sub-Modelos originales se
   respaldan y restauran con memcpy (NUNCA Unload de buffers compartidos con
   el padre); solo los meshes horneados (copias independientes) pasan por
   UnloadMesh. Liberación en `ModelUnloadAll` vía `TuningResetWheels`.
   NOTA post-auditoría: los sets de tractor son MUY anchos — el ancho X
   horneado se limita al de la rueda original (tope +15%) para que el
   neumático no atraviese la carrocería; verificado <=1.00x en los 14 coches.
   Catálogo visual por set en `docs/verificacion/tuning/catalogo/`.
4. Verificación con harness (`build/wheeltest`, fuera del repo): ciclo 0→8→0
   sin crash, capturas por set, dif de píxeles entre sets ≠ 0 (cambios
   localizados en la zona de ruedas) y restauración byte-idéntica al set 0
   (md5 igual). Build 0 warnings, smoke del juego 25 s sin crash.
