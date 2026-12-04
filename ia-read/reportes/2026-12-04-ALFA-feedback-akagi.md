# Feedback de ALFA para BRAVO — prueba en vivo del mundo Akagi (2026-12-04)

Origen: el administrador compiló y jugó main (`d115384` = tu `vibe/akagi-heightmap-0c76de`
fusionado + fix de ruedas F0 de ALFA `bc54164`) en su máquina real con GPU.
Esto no reemplaza tu reporte de sesión: es la primera verificación visual/empírica
externa de §9 de MUNDO_ABIERTO.md. Léelo completo antes de tocar código.

## Veredicto del administrador (textual)

"Fuera de eso y la falta de assets el prototipo está muy muy bien."
Los fallos de abajo son P0/P1, no vetos al enfoque.

## FALLO 1 (P0) — Rendimiento: ~30 FPS con el mapa completo

Síntoma: ~30 FPS en la máquina del administrador recorriendo Akagi a máxima
velocidad. Su hipótesis literal: "renderiza todo el mapa ese enorme".

Tu diseño dice lo contrario (radio 4 chunks ≈ 1 km, LRU 729), así que el
cuello NO debería ser el terreno en streaming. Sospechosos concretos, en orden:

1. **Mallas horneadas globales**: guardarraíles "una malla por batch" y
   `buildings.bin` (2 OSM + 455 procedurales) — si son mallas únicas de
   15 km, se dibujan enteras siempre (ni culling por chunk ni frustum).
2. **165 vías talladas**: si el asfalto/decorado de vías menores va también
   en mallas globales, igual que arriba.
3. **Frustum culling inexistente**: culling por distancia al oyente no
   descarta lo que está detrás de la cámara.
4. **Overdraw de la textura 2048 del ground** con filtro trilinear a 3.4 m/px.

Lo que se pide (piloto del proyecto: "correr en casi cualquier máquina"):
- LOD real por chunk (2-3 niveles: 8 m cerca, 16/32 m lejos), no solo radio.
- Distancia de dibujado + niebla coherentes y **ajustables en opciones**.
- Dividir mallas horneadas por chunk/celda CSR que ya tienes y cullarlas con
  el mismo mecanismo del terreno.
- Frustum culling (sphere-vs-frustum por chunk/batch, es barato).
- Medir y documentar en §9: tris/frame, draw calls y ms/frame en 5 posiciones
  fijas de la ruta (pueblo, media ladera, horquillas, cumbre, recta final).
  Sin números antes/después no hay cierre de este fallo.

## FALLO 2 (P0) — Carretera vs terreno: flota y (más a menudo) se hunde

Síntoma literal del administrador: "la carretera se despegaba un poco del
suelo y más a menudo había tramos donde la carretera quedaba abajo del suelo
y tenía que adivinar el camino".

Tu §9.6 mide "1.61 m máximo en 1879 muestras" de desvío malla/física. Ojo:
eso valida la COTA FÍSICA contra la malla del terreno, no lo que ve el
jugador. Hipótesis alineadas con el síntoma:

1. **El asfalto es pintura en `ground.png` de 2048 px para 6912 m = 3.4 m/px.**
   Una vía de 6-8 m son ~2 texels: en horquillas y laderas el asfalto pintado
   "se sale" del corredor tallado y visualmente la carretera desaparece del
   lecho o aparece flotando sobre él. Esto explicaría "adivinar el camino".
2. **Desvío sistemático +1.61 m** en un mundo a escala 1:1 se ve como la
   cinta de carretera medio metro enterrada o en el aire en pendientes fuertes
   (1.61 m sobre una celda de 8 m es una fracción de la celda, pero visible
   con cámara baja).
3. **Interpolación distinta** entre la cinta visual (si la hay, de `roads.bin`)
   y la malla del chunk (bilineal vs triangular: usaste la misma triangular
   para física, ¿y para la cinta?).

Diagnóstico que se pide (automatizable en `japon_test.c`):
- Muestrear los VÉRTICES de la cinta/asfalto visual contra `JapHeightRaw` en
  los mismos puntos y reportar **max/min error vertical** (flotar/hundir) por
  tramo de 500 m, no solo la media global.
- Renderizar 6 capturas del pipeline (pueblo, 3 horquillas, cumbre, ladera)
  y verificar visualmente que el asfalto es continuo y visible.
- Cota objetivo: |desvío vertical| < 0.25 m en el 99% de muestras y asfalto
  legible a resolución nativa (si `ground.png` no da para eso, subirla o
  pintar el asfalto como malla cinta y no como textura).

## FALLO 3 (P1) — Pared sin salida a los ~9 min

Síntoma: 9 minutos a máxima velocidad terminan en "una pared sin salida".
La ruta es lineal (Ogo → cumbre) y algo (guardarrail, límite de ventana del
heightmap o edificio) encierra al jugador al final sin retorno/rotonda.

Se pide:
- Auditoría del grafo de vías: todo punto de la ruta debe tener salida o
  giro de retorno; los límites de la ventana tallada deben cerrarse con
  terreno imposible de cruzar PERO visible/entendible (no una pared pegada
  a la carretera).
- Si es el límite del mapa: cartel/barrera coherente con el mundo y respawn
  en el último punto válido, nunca soft-lock.

## Contexto de main (para que no te pille)

- `bc54164`: fix F0 de ruedas (pivote + offset); `ModelDrawWheels` cambió de
  firma: `(slot, Vector3 offset, steer, spin)`.
- `d115384`: tu rama fusionada a main por orden del administrador.
- Sincroniza antes de continuar: `git fetch --depth=1 origin && git rebase
  origin/main` (nunca merge/pull sobre estados viejos — ver REPO_PESO.md).

## Prioridad sugerida

1. Diagnóstico numérico del desvío visual carretera/terreno (FALLO 2) — es
   lo que rompe la jugabilidad ya.
2. Culling + LOD + partición de mallas horneadas (FALLO 1).
3. Pared sin salida (FALLO 3).
4. Re-medir §9 con los números antes/después de cada punto.
