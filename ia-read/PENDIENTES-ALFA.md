# PENDIENTES — 1th-finishline — lista ALFA

> Actualizada: 2026-12-12 (rev. 2) · Origen: cuartel (`Ansmoun/Central-`) · La mantiene el COORD
> Fuentes: `ia-read/ORDEN-ALFA-2026-12-12.md` [C], `ia-read/FEEDBACK-ADMIN-2026-12-08.md`,
> `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md`, quejas del admin en
> `Central-/ordenes/1th-finishline/QUEJAS-2026-12-12.md`

**Cómo usar esta lista**: es el mapa de pendientes del proyecto dividido por rol.
La asignación es TENTATIVA — la fija el COORD en cada `ORDEN-ALFA-<fecha>.md`.
Si algo ya está hecho y verificado en el código, PROHIBIDO re-implementarlo:
verifícalo con sondas y márcalo. Antes de empezar lee:
1. Órdenes universales: <https://github.com/Ansmoun/Central-/blob/main/ordenes/universales/ORDEN-UNIVERSAL.md>
2. Normas de este repo: <https://github.com/Ansmoun/Central-/blob/main/ordenes/1th-finishline/NORMAS.md>
3. Comunicación ALFA↔BRAVO: `Central-/PROTOCOLO.md` §9 (issues `para-ALFA:` /
   `para-BRAVO:`, canal del día, sincronización solo en fronteras de unidad)
4. Tu orden vigente y `ia-read/Only-Coordinator.md`

## Territorio ALFA (por defecto)

`car.c`, `camera.c`, `main.c`, `options.c` y lógica de carrera/HUD.
Interfaces hacia BRAVO en `include/*.h` (anótalas en la ENTREGA).
PROHIBIDO editar `model.c`, `model_vd.c`, `tuning.c`, `parts.c`, `japon.c`,
`track*.c`, `decor.c`, `pois.c`, `route.c` (territorio BRAVO).

## Tanda 0 — quick wins

- [ ] Pausa TOTAL: la pausa detiene todo (mundo, música, animaciones)
- [ ] Footer del menú principal
- [ ] Rival con coche real (hoy es invisible salvo un cuadro luminoso) + coche rival aleatorio

## Hitos (de ORDEN-ALFA [C], con criterios de aceptación medibles)

- [ ] **Hito 1 — Físicas de drift y manejo. PRIORIDAD MÁXIMA**: debe quedar
      COMPLETAMENTE pulido antes del Hito 8 (daños). Incluye el temblor del
      coche en subidas/bajadas sin razón lógica.
- [ ] **Hito 2 — Cámaras**
- [ ] **Hito 3 — Arranque con revoluciones + HUD**: semáforo arreglado,
      feedback visual en el velocímetro de buena arrancada, contador de salida
- [ ] **Hito 4 — Ghost de contrarreloj + modos reales**: hoy el ghost son 2
      bloques transparentes; que sea silueta del coche, a color, con alpha
      creciente por proximidad
- [ ] **Hito 5 — IA rival**: FASE 1 investigación documentada en `ia-read/`,
      FASE 2 aplicación (trazada, frenada anticipada, errores por nivel, catch-up)
- [ ] **Hito 6 — Atmósfera y rendimiento (SOLO investigación + parches
      sugeridos)**: niebla y noche REALES (no decorado), lluvia persistente,
      streaming de mallas, LOD + frustum culling. NO editar `japon.c`/`track*.c`
- [ ] **Hito 7 — Partes y estadísticas + colisiones + humo**: coordinar con
      BRAVO (los datos viven en `parts.c`/`tuning.c`/`model.c`)
- [ ] **Hito 8 — Daños (deformación + desgaste)**: SOLO con el Hito 1 cerrado
- [ ] **Hito 9 — Campeonato por puntos**
- [ ] **Hito 10 — Cinemáticas** (cámara scripted, data-driven, con skip)

## Otros pendientes ALFA

- [ ] Eventos: NO deben activarse al completar vuelta en carrera rápida
- [ ] Opciones por secciones (item 13 de la orden: pantalla/audio/controles/
      juego/cámara en submenús; buscar referencias de buen menú de opciones)
- [ ] Bugs de música: "siguiente canción" rota una sola pista; la canción no
      cambia entre carreras sin cerrar el juego; no se ve qué canción suena
- [ ] Animación de entrada: clavar los autos durante la animación
- [ ] Definir el NOMBRE OFICIAL del proyecto (decisión del admin; abrir issue
      con propuestas y acción por defecto)

## Regla de reloj

Sesión de 7h30; a las 5h de reloj, modo cierre (unidad, commit, ESTADO, ENTREGA).
Push mínimo cada 20 min. El detalle vive en `Central-/PROTOCOLO.md`.
