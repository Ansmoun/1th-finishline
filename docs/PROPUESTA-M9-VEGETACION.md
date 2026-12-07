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

### a) Vallas rurales (NO implementadas a ciegas — decisión de proceso)
`assets/decor/street/construction-fence.glb` (Kenney CC0) es un panel
miniatura (0.18×0.08×0.38 m, 136 tris): necesita escala ×5-6 y colocación en
**tramos contiguos a lo largo de la ruta** (paneles cada ~2.5 m con huecos
aleatorios), no en la rejilla con jitter de los arbustos (leería como paneles
sueltos). Sin presupuesto de verificación visual en el sandbox de esta sesión
(límite de análisis de imagen agotado) NO se implementó a ciegas para no
riesgo de regresión visual indetectable. Diseño propuesto para la próxima
sesión: recorrido de puntos de ruta con `JaponRegionAt==2` (rural), lateral
fijo half+3 m, yaw alineado a la tangente (`RoadHit.idx`), sin valla donde el
bit de muro esté activo, runs de 20-80 paneles con descansos.

### b) Campos grandes en el valle rural
`Grass.glb` actual funciona como mata individual; un "campo" legible exige
manchas densas (rejilla 2-3 m) en spans rurales de la propuesta M4
(s=43409-51236). Coste: más instancias; conviene decidir densidad viendo
capturas.

### c) Densidad otoñal
Hoy los parches otoñales cubren au>0.60 (moderado). Si el admin quiere más
presencia, bajar a 0.55; para más sutileza, 0.65. Una constante.

## 3. Recomendación

Veredicto visual sobre las 8 capturas de m9/ y, si el otoño convence, fijar
el umbral 0.60. Las vallas (a) son la pieza de mayor identidad rural pendiente:
implementarlas en la próxima sesión con verificación visual disponible.
