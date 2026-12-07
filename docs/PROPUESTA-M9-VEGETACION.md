# M9 — Vegetación y decor por región: estado y candidatos (IA+HUMANO)

Estado 2026-12-07. M9 es IA+HUMANO: la parte IA está implementada y verificada
en tres tramos; este documento lista lo hecho y los candidatos que esperan
veredicto visual del admin.

## 1. Implementado y verificado (IA)

### Árboles 3D (B2/#21 + variedad de esta sesión)
- 14 modelos Quaternius CC0 (`assets/decor/nature/`), alturas objetivo
  8-10.5 m, bbox medidos con probe (pinos nat 2.7-3.6 m, frondosos 2.5-2.8 m,
  otoñales hasta 2360 tris).
- Colocación data-driven (src/japon.c ~4474 `Tree3DCandidate`): clusters de
  ruido (bosques), cota 560-1520 m, pendiente < 0.50, margen 11-80 m de vía,
  nunca núcleo urbano. Especie por altitud: sugi (pino) arriba, mixto en
  media ladera, frondosos abajo.
- **Parches otoñales** (nuevo): campo de ruido propio
  (`GNoise2(x*0.0045+17.3, z*0.0045+62.9) > 0.60`) que sustituye la especie
  por CommonTree_Autumn 1-2 (abajo) / PineTree_Autumn 1-2 (arriba).
  Verificado A/B en (5292,7740) au=0.86: cambio concentrado en la línea de
  árboles de media distancia.

### Arbustos/rocas (M9 near-field)
- 11 modelos: 2 arbustos + berries, 5 rocas (Rock_1/2/3/4, Rock_Moss_1),
  hierba (Grass.glb, valle < 620 m a pie de vía), tocones y troncos en borde
  de bosque (src/japon.c ~4557 `Bush3DCandidate`). Rejilla 16 m jitter ±5.5,
  tope 10/chunk, cull 120 m.

### Canopia en el terreno lod1/lod2 (pulido "páramo")
- `GroundColorH` (src/japon.c ~4455) tiñe el terreno con el MISMO ruido de
  bosque que `Tree3DCandidate`: siluetas de bosque coherentes a media/larga
  distancia donde antes había pradera pelada. A/B en (5070,8641) 14h:
  **20.1% px>8, 3.4% px>30, banda media 42%**, verde oscuro 21.4%→30.4%.
  Atenuado por roca de altura (1-t2), pendiente (1-0.5·tr) y núcleo urbano
  (1-0.7·dtw): no mancha pueblos ni cumbres.

### Evidencia
- `docs/verificacion/mundo/m9/`: m9_monte/rural/ogo_arbustos.png,
  m9b_canopia_base/tinte.png, m9c_otono.png, m9c_hierba.png, m9c_rural.png,
  m9d_otono_centro.png.
- Licencias: `assets/decor/nature/LICENSES.md` (Quaternius, Ultimate Nature
  Pack, CC0) — Q5 cubierto.
- Presupuesto: bench verde con todo incluido (sim+stream avg 0.08 ms ×4
  Celeron de 33.3 ms @30fps).

## 2. Candidatos pendientes de veredicto (requieren ojo humano)

### a) Vallas rurales (IMPLEMENTADAS esta sesión — veredicto visual pendiente)
`assets/decor/street/construction-fence.glb` (Kenney CC0), panel miniatura
(0.18×0.08×0.38 m, 136 tris) a escala ×5.6 (altura objetivo 1.0 m). Colocación
a lo largo de la ruta, NO en rejilla (`BuildFences3D`, src/japon.c ~4660):
tramos de 90 m con hash determinista (55% con valla, lado L/R por hash),
paneles cada ~2.6 m interpolando entre puntos de ruta, lateral fijo
half+3 m, yaw alineado a la tangente, solo región rural (`JaponRegionAt==2`),
sin valla donde hay guardarrail (bit de muro) ni pendiente > 0.35, cull
120 m, `JPN_FENCE3D_PER_CHUNK` 64, API `JaponFence3DCount`. Verificación
numérica: 12 paneles residentes en el tramo rural s=42120-42390 (11197,10692);
el tramo s=42030-42120 queda sin valla (hash 0.61 y guardarrail) como debe;
A/B en captura: 0.55% px>30 concentrados en la banda junto al borde de la
vía (filas 190-389, cols 144-767). Solo visual (sin colisión): está fuera
del lecho a half+3 m. **El estilo/look necesita veredicto visual del admin
(panel ×5.6 puede estirar textura).**

### b) Campos grandes en el valle rural (IMPLEMENTADOS esta sesión)
Manchas de `Grass.glb` con campo de ruido propio (`GNoise2 0.0060 offset
7.7/-23.1 > 0.58`), rejilla de 8 m con jitter, densidad 65%, solo región
rural, nunca sobre el lecho ni pendiente > 0.30, tope 36/chunk, cull 120 m
(`BuildFields3D`, src/japon.c ~4700, API `JaponField3DCount`). Verificado:
63 matas residentes en el valle (11197,10692); A/B captura 0.13% px>30 en la
banda de suelo cercano. La densidad/escala espera veredicto visual.

### c) Densidad otoñal
Hoy los parches otoñales cubren au>0.60 (moderado). Si el admin quiere más
presencia, bajar a 0.55; para más sutileza, 0.65. Una constante.

## 3. Recomendación

Veredicto visual sobre las 8 capturas de m9/ y, si el otoño convence, fijar
el umbral 0.60. Las vallas (a) son la pieza de mayor identidad rural pendiente:
implementarlas en la próxima sesión con verificación visual disponible.
