# PENDIENTES — 1th-finishline — lista BRAVO

> Actualizada: 2026-12-13 (rev. 3) · Origen: cuartel (`Ansmoun/Central-`) · La mantiene el COORD
> Fuentes: `ia-read/ORDEN-BRAVO-2026-12-12.md` [A], quejas del admin en
> `Central-/ordenes/1th-finishline/QUEJAS-2026-12-12.md`,
> `ia-read/INSTRUCCION-ADMIN-VRM.md`

**Cómo usar esta lista**: mapa de pendientes del proyecto dividido por rol.
Asignación TENTATIVA — la fija el COORD en cada `ORDEN-BRAVO-<fecha>.md`.
Si algo ya está hecho y verificado, PROHIBIDO re-implementarlo. Antes de empezar:
1. Órdenes universales: <https://github.com/Ansmoun/Central-/blob/main/ordenes/universales/ORDEN-UNIVERSAL.md>
2. Normas de este repo: <https://github.com/Ansmoun/Central-/blob/main/ordenes/1th-finishline/NORMAS.md>
3. Comunicación ALFA↔BRAVO: `Central-/PROTOCOLO.md` §9 (issues `para-ALFA:` /
   `para-BRAVO:`, canal del día, sincronización solo en fronteras de unidad)
4. Tu orden vigente y `ia-read/Only-Coordinator.md`

## Territorio BRAVO (por defecto)

`model.c`, `model_vd.c`, `tuning.c`, `parts.c`, `japon.c`, `track*.c`,
`decor.c`, `pois.c`, `route.c`, pipeline de assets (`tools/blender_toon/`,
`docs/TOON-PIPELINE.md`).

## Decisiones del admin vigentes (mandan sobre cualquier preferencia técnica)

- Modelos ripados AUTORIZADOS: toonificar y borrar logotipos hasta cumplir el
  acuerdo estético (imposible distinguir ripados de auténticos).
- Cortar ruedas y alerones como MESHES SEPARADAS con puntos de anclaje programados.
- NO pintar coches de blanco (el mal manejo de la herramienta de color arruina
  texturas): dejar el color original.
- Veredicto: "absolutamente todo en esta update, sin contar las músicas, ha sido
  un fracaso" → re-hacer los coches desde el pipeline.
- **Fuente de rippeo (2026-12-13, derogada la de 2026-12-12)**: Sketchfab
  PRINCIPAL (token anotado en `Central-/ordenes/universales/`, repo privado);
  Mint SOLO para assets específicos; toon existentes re-descargar + cortar
  mallas; Speed Dreams sin texturas (solo si hace falta geometría). NFS
  DESCARTADO: los binarios crudos están rotos (prueba con Acura Integra 1999
  fallida, modelo inservible). No se usan los coches tal cual: transformación
  obligatoria (toon + decimado + logos fuera).
- **El admin NO interfiere** en ningún flujo de obtención de assets: los
  agentes los obtienen solos (sin Drive ni canales del admin).
- **Assets en SESIONES ACTIVAS + AUTORIZACIÓN EXPLÍCITA (admin,
  2026-12-13, INNEGOCIABLE)**: todo lo referente a assets se toma en sesiones
  activas (nunca pasivas: no descargas en segundo plano ni lotes silenciosos);
  cada coche o pack de coches requiere autorización explícita del admin ANTES
  de sumarse al repo. Sin autorización: preparar, verificar y PROPONER en la
  ENTREGA con evidencia (thumbs/sondas, peso, origen) — NO commitear a main.
- **Volumen**: muchos coches; 100–125 es el límite aceptable. Pipeline:
  PRIMERO reducir poligonaje y texturas, DESPUÉS cortar mallas (ruedas y
  alerones separados). Color original SIEMPRE; faros protegidos en el toon.
  Veredicto de flota (2026-12-13): fallos de textura registrados en
  `Central-/ordenes/1th-finishline/VEREDICTO-ADMIN-FLOTA-125-2026-12-13.md`;
  flota actual: 46 coches vivos.
- **Color original SIEMPRE** (vetado pintar de blanco). **Toonificar PRIMERO
  protegiendo los faros**: issue conocido de lentes que se vuelven negras —
  verificar luminancia de lentes por sonda y flags GLASS_MODE/MOD_NOGLOW
  antes de dar por bueno un coche.
- **El juego es PÚBLICO**: a main solo se pushea la variante TRANSFORMADA
  (nunca el asset original rippeado) + registro interno RIP-ORIGEN (juego,
  coche, fecha) separado de los créditos públicos.

## Pendientes BRAVO

### Coches (re-hacer, prioridad)

- [ ] Re-hacer TODOS los coches: EN CURSO. Pipeline Sketchfab construido
      (decimado ~9000 tris, toon, anclajes; flota llegó a 125), pero el
      veredicto del admin (2026-12-13) falló 57 por textura, 4 por malla y 14
      por ambos; los 79 dañados fueron BORRADOS (flota 125→46, `b9839ec`).
      SIGUIENTE: repuebla coche por coche verificando texturas, malla, ruedas
      y alerones separados ANTES de pasar al siguiente
- [x] Sistema de llantas personalizadas: fixes + sonda rimswap 150/150 y
      flota 354/355 (`3bd23c4`, `a880144`)
- [x] Sistema de vinilos: fix de decal invisible (blit propio VinylBlitImage),
      sonda de flota 40/40 → 120/120 (`08ab279`, `a880144`)
- [ ] Cortar ruedas y alerones a meshes separadas + anclajes: PARCIAL.
      Anclajes.json de toda la flota (`aa6c4c1`, `f66abcf`, `093893e`) y
      ruedas cortadas en el pipeline, pero el veredicto del admin registra
      ruedas/alerones PEGADOS en la mayoría → el corte debe re-verificarse
      por coche en la repuebla
- [x] Autos ripados que se colaron (Ford Focus de Asphalt Xtreme): veredicto
      rip registrado (`92e6ef4`); Focusrs eliminado con el lote de dañados
      (`b9839ec`)
- [x] Coche rival: visibilidad arreglada (`46bab71`)

### Animaciones y modelos

- [x] Animaciones de los .VRM rotas: causa raíz era composición de matrices
      (fila vs columna); fix + sonda vrm_anim_test 8/8 (`37fba7d`); shake.anim
      re-hecho (`c68329c`)

### Mundo y pistas

- [ ] Iluminación completamente rota: PARCIAL: charco de luz del faro ya solo
      gira con yaw (no se hunde en cuestas, `46bab71`); flares siguen con
      anclajes fijos → parche ModelLightsAnchors pendiente (issue coord-)
- [ ] Mapas de Torcs mal exportados: PARCIAL: cinta anti-grietas en
      track_model (`d690d1a`), guardián check_glb_bounds 281/281 (`5653ad1`),
      capas de altura arregladas (`8eb1fed`); quedan fallos gráficos por
      revisar pista a pista
- [x] Rutas generadas visibles en el menú de selección de mapa: secciones de
      depuración japon (S1–S6) ocultadas del carrusel (`930c06a`)
- [x] Minimapa en pistas de Torcs: flecha del jugador con forward real y
      visible (`bd6e779` + `1bf7ae2`)
- [x] Humo imperceptible: nube más grande y densa, vida 1.1 s + humo de
      quemada en salida; guardián CI `smoke_vis_qa` (`28d5ca4`, `d2baeaa`)
- [ ] Aura transparente de árboles Torcs

### Menús e interfaz

- [ ] Imagen de fondo de la intro: fea
- [ ] Menú principal: muy simple y lineal, sin perspectivas ni animaciones;
      animaciones sobre la perspectiva de los autos feas y poco profesionales
- [ ] Animación de entrada: fea y no clava los autos durante el proceso

### Decisiones pendientes del admin (bloquean parte del pipeline)

- [x] Definir el NOMBRE OFICIAL del proyecto: **ShakoTan** (renombrado
      aplicado en `497d5ae`)

### Música (reemplazos)

- [x] Borrar las canciones de OpenGameArt y las generadas proceduralmente y
      reemplazarlas por foros japoneses: 7 piezas nuevas (OpenTracks/DOVA),
      catálogo 0..15, kabuki re-adaptada, créditos regenerados (`4723d00`)
- [ ] Veredictos a respetar: Late-Night (increíble), J-Rock Battle (increíble),
      Cosmic-ACC y Fun-Trick (excelentes para carreras), Funki-House (menús y
      partes técnicas), Neón (solo visual novel, NO carreras), POP-Field (no gusta)

## Regla de reloj

Sesión de 5h; a las 4h de reloj, modo cierre (unidad, commit, ESTADO, ENTREGA).
Push mínimo cada 20 min. El detalle vive en `Central-/PROTOCOLO.md`.
