# PENDIENTES — 1th-finishline — lista BRAVO

> Actualizada: 2026-12-12 · Origen: cuartel (`Ansmoun/Central-`) · La mantiene el COORD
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
- **Fuente de rippeo (2026-12-12)**: NFS Underground 2 → Most Wanted 2005 →
  Carbon + NFS World (archivos comunitarios). JAMÁS Sketchfab (vetado: la
  mayoría son rips sin autoría verificable). No se usan los coches tal cual:
  transformación obligatoria (toon + decimado + logos fuera).
- **El admin NO interfiere** en ningún flujo de obtención de assets: los
  agentes los obtienen solos (sin Drive ni canales del admin).
- **Volumen**: muchos coches; 100–125 es el límite aceptable.
- **Color original SIEMPRE** (vetado pintar de blanco). **Toonificar PRIMERO
  protegiendo los faros**: issue conocido de lentes que se vuelven negras —
  verificar luminancia de lentes por sonda y flags GLASS_MODE/MOD_NOGLOW
  antes de dar por bueno un coche.
- **El juego es PÚBLICO**: a main solo se pushea la variante TRANSFORMADA
  (nunca el asset original rippeado) + registro interno RIP-ORIGEN (juego,
  coche, fecha) separado de los créditos públicos.

## Pendientes BRAVO

### Coches (re-hacer, prioridad)

- [ ] Re-hacer TODOS los coches: la toonificación falló en todos (fallos de
      luces, bugs gráficos, bugs de malla, bugs de color, modelos al revés
      (morro/trasera intercambiados), interiores vacíos que dejan ver el piso)
- [ ] Sistema de llantas personalizadas: ROTO
- [ ] Sistema de vinilos: ROTO
- [ ] Cortar ruedas y alerones a meshes separadas + anclajes
- [ ] Autos ripados que se colaron (Ford Focus de Asphalt Xtreme): reemplazar
      o ajustar al acuerdo estético
- [ ] Coche rival: completamente invisible salvo un cuadro luminoso

### Animaciones y modelos

- [ ] Animaciones de los .VRM rotas (deforman los modelos sin sentido)

### Mundo y pistas

- [ ] Iluminación completamente rota: las luces giran sin seguir la malla y son feas
- [ ] Mapas de Torcs mal exportados (múltiples fallos gráficos)
- [ ] Rutas generadas visibles en el menú de selección de mapa (ocultarlas, estaba acordado)
- [ ] Minimapa en pistas de Torcs inexacto
- [ ] Humo imperceptible (drift)
- [ ] Aura transparente de árboles Torcs

### Menús e interfaz

- [ ] Imagen de fondo de la intro: fea
- [ ] Menú principal: muy simple y lineal, sin perspectivas ni animaciones;
      animaciones sobre la perspectiva de los autos feas y poco profesionales
- [ ] Animación de entrada: fea y no clava los autos durante el proceso

### Decisiones pendientes del admin (bloquean parte del pipeline)

- [ ] Definir el NOMBRE OFICIAL del proyecto (junto a ALFA, issue en el repo)
- [ ] Confirmar fuentes complementarias si el catálogo NFS+archivos no llega a
      100–125 coches (contrapropuesta pendiente de visto bueno: SLRR y MMOs de
      carreras muertos con coches ficticios)

### Música (reemplazos)

- [ ] Borrar las canciones de OpenGameArt y las generadas proceduralmente
      (calidad inferior a las de los foros japoneses) y buscar reemplazos ahí
- [ ] Veredictos a respetar: Late-Night (increíble), J-Rock Battle (increíble),
      Cosmic-ACC y Fun-Trick (excelentes para carreras), Funki-House (menús y
      partes técnicas), Neón (solo visual novel, NO carreras), POP-Field (no gusta)

## Regla de reloj

Sesión de 7h30; a las 5h de reloj, modo cierre (unidad, commit, ESTADO, ENTREGA).
Push mínimo cada 20 min. El detalle vive en `Central-/PROTOCOLO.md`.
