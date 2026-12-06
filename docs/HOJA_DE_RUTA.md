# HOJA DE RUTA — 2026-12-05 (post manejo/ae86)

Fuente de verdad consolidada: `ia-read/DIRECCION.md` (pilares), `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md`
(triage del mundo), `docs/DECISIONES.md` (veredictos), feedback de conversación 2026-12-05.

**ACTUALIZACIÓN 2026-12-06:** el admin probó el main fusionado (7241222, sesiones
nocturnas ALFA+BRAVO) y dejó veredicto nuevo en `docs/DECISIONES.md` ("prueba del
main fusionado") con triage §P4 en el backlog (#14-#23). Orden vigente: registro
documental, NO tocar código para esos items hasta nueva orden. Prioridad P0: VRM
traba el juego (#14).

Etiquetas: **[AUT]** una IA agética lo resuelve sola (compilar/probar en sandbox + capturas);
**[MANUAL]** requiere tu atención constante (veredicto visual, diseño, o trabajo en tu máquina);
**[HÍBRIDA]** la parte mecánica es autónoma y el veredicto final es tuyo.

Estado del build al escribir esto: manejo revisado (4e80c16), spin de ruedas (405f5a3),
cámara 4.1 (b4af1b9) — pendiente de TU prueba in-game.

**ACTUALIZACIÓN 2026-12-05 (orden del admin):** se cancela TODO porteo de coches de otros
juegos; los coches nuevos nacen en Wings 3D. La próxima sesión agéntica (7.5 h) está
especificada en `docs/PLAN-PRODUCTO.md` (§0 mandato de sesión, §2 reparto ALFA/BRAVO,
§3 lista maestra, §4 hitos) — ese documento manda. `ia-read/ORDEN-7.5H-UI-Y-MUNDO.md`
quedó SUPERSEDIDO y ELIMINADO.

---

## A. BUGS acumulados

| # | Bug | Estado / diagnóstico | Etiqueta |
|---|-----|----------------------|----------|
| A1 | Coches VDrift nativos rotos (s2000, r32, e30m3, rx7fd) | **CANCELADO por orden del admin (2026-12-05): no se portea nada.** El catálogo queda congelado; los coches serán reemplazados por modelos propios del admin (Wings 3D, B5). No invertir aquí. | CERRADA |
| A2 | Intersecciones: barreras de 2 vías chocan y trancan el paso | FIX aplicado (6d10810, rejilla espacial). Falta REGENERAR assets del mundo y validar. | **[HÍBRIDA]** regen AUT, validar MANUAL |
| A3 | Audio motor "sobresaturado/roto" (costuras de loop + pitch 3.2x) | FIX parcial aplicado (crossfade en `EngineWavLoad`). Falta re-evaluar in-game; si sigue, límite de pitch por marcha. | **[HÍBRIDA]** |
| A4 | Guardarrail: textura se salía de la malla | FIX aplicado (v completo 0→1). Falta validar + evaluar wall.png nuevo. | **[HÍBRIDA]** |
| A5 | Manejo traicionero / drift inútil / "tras chocar gira mejor" | REWORK APLICADO (4e80c16): banda de asistente escalada con v², alineación 0.8, techo trasero 0.40, floor 0.06. Falta tu prueba; iterar = ajustar 1 de 4 parámetros según tu queja concreta. | **[MANUAL]** (tu ciclo de prueba manda) |
| A6 | Luces de freno/marcha atrás sin contorno ni brillo | VDrift dibuja body.joe 3 veces (base + brake.png + reverse.png como capas emisivas). Falta pase emisivo en el shader del coche + geometría de contorno (alojos extruidos). | **[AUT]** (aprobación visual HÍBRIDA) |
| A7 | Catálogo desordenado (issue #8): índices de `model.c` y vinilos al cambiar ALFA→BRAVO (idx 8 → sr_mo, idx 10 → sr_hr) | Cambio mecánico en sitio; verificar vinilos/asociaciones. | **[AUT]** |
| A8 | Brecha de calidad VDrift vs evo9 (interior plano, sin contorno) | No es convertible: el detalle no existe en los .joe. Mitigación = geometría nueva (B6) + piezas del admin (B1/B5). | **[HÍBRIDA]** |

## B. FEATURES sin desarrollar

| # | Feature | Estado | Etiqueta |
|---|---------|--------|----------|
| B1 | **Tuning visual: coche padre + anclas + piezas** (el pilar 1) | Arquitectura a medio camino (tuning.c ya monta GLBs de ruedas). Falta: registro de anclas por coche, spec de pieza (GLB o procedural), demo = alerón teñible anclado al ae86. | **[AUT]** hasta demo; aceptación MANUAL |
| B2 | Rines como categoría de piezas (backlog #12) | parts.c no tiene slots de rin; 2-3 estilos procedurales. | **[AUT]** |
| B3 | Atmósfera: niebla + ambiente tarde/noche + recorte LOD (backlog #13) | fog por distancia + tono + distancia de dibujado en japon.c. Barato y de alto impacto (presupuesto Celeron OK). | **[AUT]** |
| B4 | Tanda de texturas del mundo: carretera tileable (#5), tree.png (#8), ground.png (#9), roca en montañas (#10) | Generación en Python/PIL + capturas para tu aprobación antes de subir. | **[HÍBRIDA]** generar AUT, veredicto MANUAL |
| B5 | Coches nuevos modelados por ti (referencia: evo9, blueprints) | Bloqueado por Wings (C1). Pipeline receptor listo (Wings→obj→GLB+anclas). Primera presa recomendada: boxy 80s (AE86/KE70/R30). | **[MANUAL]** puro |
| B6 | Texturizado estilizado del ae86: contorno por geometría (alojos, rejilla, líneas de panel) + flat fills + vinilos generados | Hoja de ruta de estilo acordada (geometría+color plano, sin dibujo). Ejecutable sobre `tools/cars/wings/ae86/body.obj`. | **[AUT]** (aprobación HÍBRIDA) |
| B7 | Modo historia (pilar 2): capítulos episódicos + eventos sandbox | economy.c/save.c/dialog/portrait existen como base. Narrativa y guion = tuyo; sistemas (misiones, triggers, progresión) = míos. | **[HÍBRIDA]** |
| B8 | Validación toon-shading propio para VRM + retarget Mixamo (DECISIONES: pendiente de validar) | RLSW del sandbox no hace shaders: validación visual real solo en tu máquina con capturas. | **[HÍBRIDA]** |

## C. BLOQUEOS de herramientas

| # | Bloqueo | Estado | Etiqueta |
|---|---------|--------|----------|
| C1 | Wings 3D en Void: build oficial es para Ubuntu 24.04 (wx ≠ Void) | Compilación desde fuente EN PAUSA (reanudable): OTP 27 + wx + GTK extraídos en sandbox, NIFs de C compilados, faltan módulos Erlang + empaquetado + subir a release. Plan B: Flatpak (trae su propio wx). | **[AUT]** al reanudar |
| C2 | Datos SVN de VDrift (/tmp) efímeros | Re-descargar de `svn.code.sf.net/p/vdrift/code/...` cuando A1 lo necesite. | **[AUT]** |
| C3 | Tu conexión lenta (26-56 KiB/s): nada grande por git | Canal validado: Google Drive (subes tú) o releases de GitHub (bajo yo). Los binarios grandes → release con nota de tamaño. | nota operativa |

## D. Orden actualizado (tras orden del admin 2026-12-05)

La próxima sesión agéntica (ALFA y BRAVO) ejecuta `docs/PLAN-PRODUCTO.md` (§0 mandato,
§3 lista maestra). Las referencias T1-T5 de la lista antigua quedan sustituidas por las
tareas U/M/H de PLAN-PRODUCTO:

1. **T1 HUD** (solapes demostrados en hud.c) → **T4 menús/GARAGE** → **T5 rines+economía** [IA-A].
2. **T2 fraccionamiento del mapa + regen** (fixes 6d10810 aún sin regenerar) → **T3 streaming** [IA-B].
3. Pausados hasta nueva orden: A7 (issue #8), A6 (luces emisivas), B1 demo alerón (absorbido por T4/T5), B4 texturas del mundo.
4. **[TU parte]** probar build actual (manejo/cámara/ruedas), aprobar fraccionamiento del mapa cuando el agente lo proponga, y Wings 3D (C1) para arrancar B5.
