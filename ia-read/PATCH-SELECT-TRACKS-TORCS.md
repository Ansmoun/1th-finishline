# PATCH SUGERIDO — select.c: tarjetas de Aalborg y Ole Road (Hito 6)

**Autor:** BRAVO (assets) · **Fecha:** 2026-12-12 · **Para:** ALFA
(dueño de `src/select.c`)

`track.c` ya tiene los índices 10/11 (Aalborg, Ole Road) AL FINAL del
array, con el comentario de que la tarjeta llega como patch. select.c
mapea `kCards[i] ↔ kTracks[i]` por posición, así que basta con subir
`SELECT_TRACK_N` y añadir las 2 tarjetas AL FINAL (en medio rompería el
mapeo de las existentes).

Datos medidos (tm_check / acc2glb del Hito 6, `docs/` del hito):
- Aalborg: vuelta 2.58 km, 27 mallas, 12.305 triángulos, 12 mallas de
  valla con colisión (cabecera de aalborg.rail), circuito entre árboles.
- Ole Road-1: vuelta 6.28 km, 14 mallas, 15.849 triángulos, 8 mallas de
  valla con colisión (cabecera de ole-road-1.rail), costera de montaña.
- Thumbs ya en el repo: `assets/tracks/aalborg_thumb.png`,
  `assets/tracks/ole-road-1_thumb.png`.

## Patch (src/select.c)

```c
-#define SELECT_TRACK_N 10
+#define SELECT_TRACK_N 12
```

y al final de `kCards[]` (tras la tarjeta JAPON S6, cerrando el array):

```c
     /* Hito 6: mismas posiciones que kTracks[10]/[11] de track.c */
     { "AALBORG (TORCS)", "assets/tracks/aalborg_thumb.png", "Dificultad: MEDIA",
       { "Origen: pista aalborg de TORCS",
         "Vuelta jugable: 2.58 km",
         "27 mallas fundidas  -  12.305 triangulos",
         "Vallas con colision: 12 mallas",
         "Circuito entre arboles  -  asfalto seco" } },
     { "OLE ROAD (TORCS)", "assets/tracks/ole-road-1_thumb.png", "Dificultad: MEDIA-ALTA",
       { "Origen: pista ole-road-1 de TORCS",
         "Vuelta jugable: 6.28 km",
         "14 mallas fundidas  -  15.849 triangulos",
         "Vallas con colision: 8 mallas",
         "Costera de montana  -  asfalto seco" } },
```

Notas:
- Los saves/records indexan pista por posición; añadir al FINAL no
  remapea nada (mismo criterio que track.c).
- Si el carrusel asume thumbs cuadradas o hace fade por índice, no hay
  nada extra: los thumbs son del mismo pipeline que las alpinas.
