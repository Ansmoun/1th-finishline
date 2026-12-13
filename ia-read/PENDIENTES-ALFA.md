# PENDIENTES — 1th-finishline — lista ALFA

> Actualizada: 2026-12-13 (rev. 3) · Origen: cuartel (`Ansmoun/Central-`) · La mantiene el COORD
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

- [x] Pausa TOTAL: el admin la da por buena (2026-12-13, "eso está bien")
- [ ] Footer del menú principal
- [x] Rival con coche real: fix de visibilidad (tint WHITE, era alpha 0; `46bab71`),
      guardián CI `rival_vis_qa` (`094d4ab`); flares con anclajes fijos → parche
      sugerido en issue coord- para ModelLightsAnchors (pendiente)

## Hitos (de ORDEN-ALFA [C], con criterios de aceptación medibles)

- [ ] **Hito 1 — Físicas de drift y manejo. PRIORIDAD MÁXIMA**: debe quedar
      COMPLETAMENTE pulido antes del Hito 8 (daños). PARCIAL: el temblor en
      subidas/bajadas está corregido con causa raíz medida (capas de malla TORCS,
      pitch 49.1→7.2 deg, saltos SusSnap 3.0 m→0; `8eb1fed`, sonda `track_layer_qa`)
- [ ] **Hito 2 — Cámaras**
- [ ] **Hito 3 — Arranque con revoluciones + HUD**: PARCIAL: contador "GO EN
      x.x s" + feedback PERFECTA/QUEMADA en velocímetro clásico y cluster LFA
      (`3bd805c`, sonda `uisnap_arranque`); falta cerrar semáforo
- [x] **Hito 4 — Ghost de contrarreloj**: silueta real con el slot del coche,
      alpha por proximidad; los 2 cubos solo quedan como fallback (`46bab71`)
- [ ] **Hito 5 — IA rival**: FASE 1 investigación documentada en `ia-read/`,
      FASE 2 aplicación (trazada, frenada anticipada, errores por nivel, catch-up)
- [ ] **Hito 6 — Atmósfera y rendimiento (SOLO investigación + parches
      sugeridos)**: niebla y noche REALES (no decorado), lluvia persistente,
      streaming de mallas, LOD + frustum culling. NO editar `japon.c`/`track*.c`
- [ ] **Hito 7 — Partes y estadísticas + colisiones + humo**: coordinar con
      BRAVO (los datos viven en `parts.c`/`tuning.c`/`model.c`)
- [ ] **Hito 8 — Daños (deformación + desgaste)**: SOLO con el Hito 1 cerrado
- [ ] **Hito 9 — Campeonato por puntos**
- [x] **Hito 10 — Cinemáticas de salida aleatorias**: 4 variantes (handheld,
      grúa, frontal con cambio de enfoque, cenital), CineSalidaPick, coche
      congelado en parrilla (`8707ca7`, cine_test)

## Otros pendientes ALFA

- [x] Eventos: ya no se activan al completar vuelta en carrera rápida
      (`f1f88ea`, eventos_test +3)
- [x] Opciones por secciones: submenús por categoría (`2617d52`, options_sec_test)
- [x] Bugs de música: rotación cicla en carreras, "siguiente" salta a rotación
      (no al tono original), aviso "suena X" en HUD, MusicUnload 11/15→15/15
      (`4723d00`; migración saves mus_v4)
- [x] Definir el NOMBRE OFICIAL del proyecto: **ShakoTan** (decisión admin
      2026-12-13; renombrado aplicado en `497d5ae`)
- [ ] Animación de entrada: clavar los autos durante la animación

## Gamefeel (orden 2026-12-13) — estado

- [x] G-A feedback de arrancada (`3bd805c`)
- [x] G-B balanceo del HUD configurable, opción en JUEGO (`53849cc`)
- [x] G-D FOV punch al aterrizar (`fc60a74`)
- [x] Motor por RPM/carga/superficie + freno motor (`3b3b033`)
- [x] Sonda de dirección G-C: respuesta sana medida (t63 0.121–0.158 s),
      car.c NO se toca; guardian en ci.yml (`778638c`)
- [ ] Teoría de gamefeel: seguir aplicando (objetivo permanente del admin)

## Regla de reloj

Sesión de 5h; a las 4h de reloj, modo cierre (unidad, commit, ESTADO, ENTREGA).
Push mínimo cada 20 min. El detalle vive en `Central-/PROTOCOLO.md`.
