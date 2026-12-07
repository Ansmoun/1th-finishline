# HOJA DE RUTA — 2026-12-07 (consolidada, sustituye a la del 05/12)

Fuente de verdad: `ia-read/DIRECCION.md` (pilares), `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md`
(triage completo, incluido §P4 #14-#23), `docs/DECISIONES.md` (veredictos),
`docs/HANDOVER_MAPA_GUNMA.md` (contrato del mapa), `docs/PLAN-PRODUCTO.md` (mandato
de sesión agéntica) e `ia-read/ORDEN-SESION-2026-12-07.md` (orden vigente de la
sesión pasiva 2). Esta hoja consolida el estado REAL tras: sesión nocturna
ALFA+BRAVO (2026-12-06), veredicto del admin sobre el main fusionado, sesión de
mapas Gunma (builds 42-44) y veredicto visual de VRM ronda 3.

## 0. Estado del repositorio (2026-12-07, 01:00 UTC)

- **main `3c389cb`**: incluye sesiones nocturnas fusionadas (7241222: mundo
  M1-M12, IA rivales C2, ghost C3, colisión C4, modos J1-J6, Q1, release v0.5.0;
  trabajo UI de ALFA: U7/U8/U12/U13, A5), veredicto del admin (1985ab6),
  candidatos VRM ronda 3 (a261055, dc60d5e) y HUD nuevo sin aguja + nitro compacto.
- **PR #16 ABIERTO y MERGEABLE** (`vibe/mapa-build-optim-fbeb43`): build de Japón
  optimizado (600 s → ~50 s), ciudades por partes con acceso por secciones en el
  selector, assets del build 44 (roads.bin v2, 52.7 km, ápices de horquilla
  fundidos, pendiente física k1 21.2%→13.7%), handover del mapa §9c.1-9c.4 y la
  orden de la sesión pasiva 2. **Pendiente de merge del admin.**
- **Estado de tests**: `japon_test` 65 OK / 1 FAIL (ribbon del heightmap en
  ápices, preexistente; delta completo en HANDOVER §9c.4), `valida_cruces` OK,
  smoke headless exit 124.
- **Veredicto admin (1985ab6)**: APROBADOS manejo (A5 cerrado), HUD, menús,
  motor de música. RECHAZADOS→rework: rivales (#15), eventos superpuestos (#16),
  minimapa (#17), iluminación (#20), mundo visual (#21/#22), VRM (#14, P0),
  carretera en curvas (#19), pieza musical (#18). El detalle vive en el backlog §P4.

Etiquetas: **[AUT]** una IA agéntica lo resuelve sola; **[MANUAL]** requiere al admin
(veredicto visual, diseño o su máquina); **[HÍBRIDA]** mecánica AUT + veredicto MANUAL.

## A. BUGS

| # | Bug | Estado | Etiqueta |
|---|-----|--------|----------|
| A1 | Coches VDrift nativos rotos | **Orden 2026-12-07 levanta la prohibición de porteo**: catálogo se amplía porteando de fuentes libres street/stunt rally (Stunt Rally CC0/CC-BY/CC-BY-SA; VDrift GPL), licencia por asset verificada (patrón `assets/decor/LICENSES.md`). El loader `.joe` ya existe (model_vd.c) | [AUT] reabierta |
| A2 | Intersecciones trancadas | FIX + regen hechos (sesión 1, M1/M2); `valida_cruces` OK en build 44. Re-verificar in-game el admin | [HÍBRIDA] falta veredicto |
| A3 | Audio motor sobresaturado | FIX parcial (crossfade); RE-EVALUAR in-game; si sigue, pitch por marcha | [HÍBRIDA] |
| A4 | Guardarrail con textura rota | FIX aplicado; valida en sandbox. Falta veredicto del admin | [HÍBRIDA] |
| A5 | Manejo traicionero | **APROBADO por el admin** (1985ab6). Línea de física cerrada hasta nueva queja | CERRADA |
| A6 | Luces freno/reversa sin brillo | Falta pase emisivo + contorno. Abrir DESPUÉS de #14 VRM (mismo frente de render) | [AUT] |
| A7 | Catálogo desordenado (issue #8) | Cambio mecánico en sitio, pendiente | [AUT] |
| A8 | Brecha VDrift vs evo9 | No convertible; mitigación = portear modelos con más detalle (A1); plan de geometría propia (Wings) en pausa | unificada con A1 |

## B. FEATURES

| # | Feature | Estado | Etiqueta |
|---|---------|--------|----------|
| B1 | Tuning visual: anclas + piezas + demo alerón | Arquitectura a medio camino (tuning.c monta GLBs); falta registro de anclas + demo | [AUT]→[HÍBRIDA] |
| B2 | Rines como piezas (backlog #12) | parts.c sin slots de rin; 2-3 estilos procedurales | [AUT] |
| B3 | Atmósfera niebla/noche | Implementada (M5/M6) pero **RECHAZADA por el admin (#20)**: no se percibe; rework en P4 | REABIERTA |
| B4 | Texturas del mundo | Carretera: tintes por región (M3, propuesta pendiente). El defecto percibido es #19 (UV en curvas). Árboles → #21 | en P4 |
| B5 | Coches nuevos del admin (Wings 3D) | **EN PAUSA INDEFINIDA (orden admin 2026-12-07)**: sin tiempo, resultado mediocre hasta agarrar el hilo; los coches entran por porteo (A1). El pipeline receptor (C7) se queda por si se retoma | pausada |
| B6 | Texturizado estilizado ae86 | Ejecutable sobre `tools/cars/wings/ae86/body.obj` cuando el admin dé verda | [AUT]→[HÍBRIDA] |
| B7 | Modo historia (sistemas) | H1-H6 del plan; motor de diálogos ocioso con 1 escena; guion = admin (H3) | [HÍBRIDA] |
| B8 | Toon-shading VRM + retarget | Validación solo posible en máquina del admin (RLSW sin shaders); propuesta P2 esperando veredicto | [HÍBRIDA] |

## C. BLOQUEOS de herramientas

| # | Bloqueo | Estado | Etiqueta |
|---|---------|--------|----------|
| C1 | Wings 3D en Void | PAUSA INDEFINIDA (B5 pausado); no bloquea nada del plan vigente | pausada |
| C2 | SVN VDrift efímero | Re-descargar al portear (A1): `svn.code.sf.net/p/vdrift/code/...` | [AUT] |
| C3 | Conexión lenta del admin | Releases de GitHub para binarios grandes | nota operativa |
| C4 | Sandbox sin GL de escritorio | Los defectos visuales con GL real (#14 trabas, #20 iluminación) NO son reproducibles headless: producir capturas + métricas + candidato, veredicto en máquina del admin (`tools/captura_japon.c` ya existe) | nota crítica |

## D. Orden de ataque vigente (P4 + sesión pasiva 2)

Mandato de la sesión de esta noche: `ia-read/ORDEN-SESION-2026-12-07.md` (reglas
duras: nada de sleeps largos, un build confirma con replay offline, cadena de
regeneración del mapa, commit cada ≤20 min). Prioridad derivada del veredicto P4:

**ALFA** (`vibe/alfa-1207`, archivos del plan §2):
1. **#16 exclusión mutua de eventos** — un solo modo activo por carrera (rompe el bucle).
2. **#14 VRM (P0, parte AUT)** — coste de integración medible en sandbox: carga
   perezosa, presupuesto de draw calls/texturas por VRM, número simultáneo; el
   triage de trabas reales es [MANUAL] en máquina del admin.
3. **#18 recomponer la pieza musical** con `tools/gen_music.py` (el motor se queda).
   Fuente de melodías aprobada por el admin (2026-12-07): **Bach, dominio público**
   (m. 1750), arreglo eurobeat/j-rave propio; jamás samplear grabaciones ajenas.
4. **A1 porteo de coches street/stunt rally** (fuentes libres, licencia por asset):
   levantada la prohibición; empezar por coches de Stunt Rally coherentes con la
   temática, mismo flujo documentado que el decor (`611f4ff`).
5. Conectar ganchos huérfanos de BRAVO (ENTREGA-BRAVO §6) si queda tiempo.

**BRAVO** (`vibe/bravo-1207`, archivos del plan §2):
1. **#20 iluminación nocturna no percibida** — reproducir con `tools/captura_japon.c`,
   sospecha: estado día por defecto en el juego real o shader uNight con GL desktop.
2. **#19 carretera en curvas** — UV/vertex en radios pequeños (rotación visible del
   tile); conectar con el trabajo del heightmap (ribbon §9c.4: escalón de rampa
   dentro del quad / radio del stamp IDW — replay offline ANTES de build).
3. **#17 minimapa desacoplado** — unificar transform con `TrackProgressAt`.
4. **#15 rivales legibles** — trazada clara y frenada percibida; capturas de carrera completa.

**Cola P4** (siguientes tandas): #21 árboles 3D low-poly → #22 paquete de
ambientación (con capturas comparativas para veredicto) → #23 tráfico → #23b
horquillas anchas con líneas de emergencia (HANDOVER §9c.4, primer paso hecho con
el fix apex del perfil).

**[Parte del admin]** (en cualquier momento):
1. **Merge de PR #16** antes de lanzar los agentes (main tiene assets/pipeline viejos).
2. Triage #14 VRM en su máquina con GL real (única forma de ver las trabas).
3. Veredictos pendientes: P2 toon, U1 fuente, M3 tintes, M4 regiones, U7 resultados,
   futuro del pueblo OSM town2 (ENTREGA-BRAVO §5.1), elenco final de VRMs
   (capturas listas en `docs/personajes/candidatos/capturas_viewer/`), adelgazamiento
   de personajes (219 MB) + characters_opt (125 MB): elenco en main, resto a release.

