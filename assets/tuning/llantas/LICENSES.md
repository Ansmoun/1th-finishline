# Licencias — llantas de tuning (M5)

8 llantas sueltas extraidas de **Kenney Car Kit** (solo los GLB `wheel-*`,
sin coches ni otros assets del pack).

- **Licencia:** CC0 1.0 (dominio publico; sin atribucion obligatoria). La
  licencia se verifico dos veces: pagina de descarga en OpenGameArt y el
  `License.txt` interno del zip. Documentamos la procedencia por politica
  del repo aunque CC0 no la exija.
- **Autor:** Kenney (kenney.nl)
- **Fuente:** https://opengameart.org/content/car-kit y
  https://kenney.nl/assets/car-kit
- **Pack:** Car Kit version 3.1 (`kenney_car-kit_3.1.zip`, 4.8 MB)
- **Formato:** GLB (glTF binario), 27-37 KB por llanta (~251 KB en total)
- **Fecha de descarga:** 2026-12-05 (canal: descarga directa via python3
  urllib; ver ia-read/PRIMORDIAL.md punto 0)
- **Geometria verificada:** 8/8 cargan en raylib 6.5-dev; 1 malla c/u,
  332-428 tris, 2 materiales, pivote en el origen, eje del axle = X
  (plano de la rueda Y-Z) — misma convencion que `ModelDrawWheels`, no
  hace falta rotacion, solo escala horneada (diametro Y-Z + ancho X
  limitado al de la rueda original) + pivote original del coche.
- **Integracion:** `TuningCycleWheels` en src/tuning.c (tecla U en el
  garaje; 0 = originales, 1-8 = estos sets).

## Archivos cubiertos

`wheel-default.glb`, `wheel-dark.glb`, `wheel-racing.glb`, `wheel-truck.glb`,
`wheel-tractor-front.glb`, `wheel-tractor-back.glb`,
`wheel-tractor-dark-front.glb`, `wheel-tractor-dark-back.glb` y
`Textures/colormap.png` (textura original del pack Kenney Car Kit, CC0).
