# INVESTIGACIÓN H6 — Streaming y LOD (ALFA 2026-12-12)

Documento de investigación + parches sugeridos para BRAVO. Nada de esto
se editó en territorio BRAVO: los parches son propuestas con código.

## Estado REAL del sistema (verificado en código)

### Japon (el mundo grande)
- **Streaming por chunks de 256 m** (`JPN_CHUNK_SIZE`, japon.c:13): la
  ventana es una rejilla `JPN_CHUNK_N x JPN_CHUNK_N` alrededor del
  oyente (`s_listener`, actualizado por `TrackSetListener` desde
  main.c). Los chunks se hornean en CPU (mesh + vertex color CON la
  niebla y la luz del momento) con **presupuesto de 2 chunks por
  frame** (japon.c:322) — el rebake por movimiento del listener y el
  rebake por cambio de ambiente (`s_envVersion`) comparten camino.
- **LOD de 3 niveles**: `BuildChunk(ci,cj,lod)` (japon.c:6944) con
  `step = 1 << lod` (lod0 fino, lod1/lod2 pelados sin decor — M9
  "páramo" corregido).lod0 tiene variante FINE (`s_fineChunk`,
  step 0.5) para el chunk bajo el coche; el resto del corredor cercano
  se marca fine al moverse el oyente.
- **Poke imposible por construcción** (japon.c:1201): saturación del
  terreno bajo la calzada dentro del corredor + margen >= paso de
  rejilla del LOD, con pad > amplitud de ruido: el terreno nunca
  atraviesa el asfalto en NINGÚN lod.
- **Decoración por budget**: árboles lod0 en rejilla de 32 m con jitter
  (japon.c:6569), rocas 28/chunk (japon.c:5251), cajas de servicio
  12/chunk (japon.c:5023), AO de árboles horneado en el terreno lod0.
- **Cull de decor**: `cull2 = 240²/320²` según pista (src/decor.c:233),
  comparación en d² (sin sqrt por item).

### Mundo (prototipo)
- Región construida entera en `WorldBuild` (< 2 s, medido en
  world_test); sin streaming (no lo necesita a su escala) y con cull
  por distancia en decor.c.

## Análisis: dónde está el límite hoy

1. **El horneado de vertex color acopla ambiente y geometría**: cada
   cambio de hora rebakea TODOS los chunks visibles a 2/frame → una
   franja de 15 min (~3 min reales) produce un barrido completo; con la
   ventana completa (~9 chunks) son ~5 s de rebake repartidos: OK, pero
   es EL cuello de botella si se sube la resolución de hora.
2. **El fine chunk (step 0.5) cuadruplica vértices** del chunk bajo el
   coche: medir si el coste está en el bake (CPU) o en el draw (tris).
   Con el presupuesto de 2 chunks/frame no se han visto tirones en los
   smoke de 25 s.
3. **No hay descarga de memoria de chunks fuera de ventana**: los
   slots se reutilizan (`JPN_SLOT_N`), la memoria está acotada — bien
   para Celeron.

## Recomendaciones (con parches sugeridos a BRAVO)

### P4 — Prioridad de rebake por distancia al oyente (japon.c)

Cuando `s_envVersion` bumpa (hora/lluvia), rebakear primero el chunk
del oyente y los contiguos; hoy el orden del bucle puede empezar por el
extremo de la ventana y la niebla "salta" cerca. Pseudocódigo:

```c
/* en el rebake por envVersion: ordenar la lista de chunks pendientes
   por d2 del centro del chunk a s_listener (ya hay cull en d2 en
   decor.c:233, mismo patron). Coste: 1 sort de <= 9 elementos. */
```

### P5 — Interpolación temporal del ambiente en vez de rebake inmediato

La niebla va horneada con el cielo del MOMENTO. Con el reloj a 12x el
cielo cambia continuo: 2 opciones comparadas:
- (a) Rebake cada franja de 15 min (lo actual): 1 franja = ~5 s de
  rebake repartido. Sencillo, YA FUNCIONA.
- (b) Fundir 2 horneados (chunk con color de franja anterior + franja
  actual, mezclados en shader `s_bldShader` que ya existe con
  `s_bldNightLoc`): coste 1 uniform por draw, cero rebakes por hora,
  pero duplica vertex color en memoria (Celeron: no recomendado).
Recomendación: mantener (a); el bump de `s_envVersion` por franja de
15 min ya está dentro del presupuesto.

### P6 — Streaming de decor por tiempo de vida (decor.c)

Los quads de farola/árboles usan cull por distancia; el sort para el
draw de transparencias puede dominar si el budget crece. Sugerencia:
pre-ordenar los items de decor por celda (ya hay hash en japon.c:724)
y dibujar por celda ordenada por d² del oyente. Coste: 1 sort de
celdas (decenas) en vez de items (cientos).

### P7 — LOD de ruedas/coches NPC (model.c, parche sugerido)

Los coches NPC/rivales dibujan todas sus sub-mallas a cualquier
distancia. Sugerencia: a d > 120 m dibujar solo carrocería (saltar
interior/cristal via `meshRegion`), a d > 250 m solo bbox coloreado.
Coste: 1 comparación por coche; ahorra el 60% de tris de tráfico
lejos. El `meshRegion` por mesh ya existe (B6) — el parche es una
condición en el loop de `ModelDrawBody`.

## Verificación propuesta (numérica)

- P4: sonda de orden de rebake (log de chunk + d al oyente) — el
  primero tras un bump debe ser el del oyente.
- P7: conteo de tris de coche NPC a 300 m: antes ~N, después < 0.4*N
  (N medible con `ModelTriangleCount` por slot).
- Regresión: poke calzada (QA existente jap_seg_project) debe seguir en
  verde en todos los lods tras cualquier cambio de horneado.
