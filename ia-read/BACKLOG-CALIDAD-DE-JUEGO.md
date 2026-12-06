# BACKLOG calidad de juego — feedback del admin tras probar main (2026-12-05)

Fuente: prueba real del admin en main `532a8a2` (mundo abierto, coche y
recorrido completo). Triage de BRAVO con evidencia de codigo. Regla:
nada de aqui toca invariantes §5 ni VRMs de main.

## P0 — bloquea jugar (primero)

| # | Problema | Diagnostico | Estado |
|---|----------|-------------|--------|
| 1 | Intersecciones: donde 2 carreteras se cruzan chocan sus barreras y trancan el paso | `s_routeWall` (roads.bin) se marca por carretera sin exclusion en cruces; el muro global `TrackWallHit` bloquea. FIX APLICADO (6d10810): `build_japon.py` con rejilla espacial de todas las vias; bits de valla (rails.bin) y muro de la ruta principal suprimidos a <13 m de cualquier OTRA via. Regenerar assets y validar. | CERRADO (falta re-verificar en maquina del admin) — FIX 6d10810 + regen M1 c6cda34, valida_cruces OK (0 muros/0 vallas a <13 m) |
| 2 | Audio "sobresaturado y totalmente roto" | WAVs medidos: picos 0.60, sin clipping en fuente. Lo roto = costuras de loop (0.3-2.1 s, click cada vuelta) + pitch hasta 3.2x. FIX APLICADO: crossfade de costura en `EngineWavLoad` (audio_sys.c). Re-evaluar en juego. | FIX PARCIAL aplicado. **RE-EVALUACION headless 2026-12-06 (sesion activa, tools/audit_music.py):** picos 0.598-0.622 y 0 clips en los 14 engine.wav; costuras crudas documentadas (evo9 y sr_lk4 ratio 3.22 vs p99.9 — la causa del click; resto 0.11-0.76). El de-click de EngineWavLoad (fundido de 128 frames al primer sample) deja la costura en 0 exacto por construccion en TODOS. Pitch: soft-limit activo (WAV_MAX_PITCH 2.2, crecimiento comprimido x0.25 fuera de rango, audio_sys.c:219-224) — ya no llega a 3.2x. Falta la re-evaluacion con oidos en maquina del admin |
| 3 | Autos de VDrift buggeados (solo evo9 bien) | PLAN A APROBADO E IMPLEMENTADO: loader nativo `.joe` (sin conversion de mallas). `tools/cars/pack_vd_cars.py` empaqueta los 5 coches (ae86<-TL2, s2000<-XS, e30m3<-M3, r32<-NS, rx7fd<-M7) a `assets/cars/vd/<id>/`: .joe byte-exactos, body.png horneado (pintura+overlays), uvremap para el UV colapsado del body TL2 (80% de verts), wheelpos del .car, manifest.txt. `src/model_vd.c` parsea JOE v3 (dedup por (vi,ti), transformada (x,z,-y), normales acumuladas por cara, rin espejado con winding invertido, wrap REPEAT) y `model.c` cae al loader nativo si existe manifest (GLB si no). Verificado con car_audit/vdsnap: los 5 cargan (7 mallas, 4 mats, 4 ruedas), geometria identica al GLB (dif media 0.3-2.8), pinturas correctas vs thumbs oficiales (capturas en docs/verificacion/cars_vd/). NOTA: el renderer por software del sandbox (RLSW) intercambia R/B en TakeScreenshot; leer capturas con swap. Los SR (evo9/brz/sr_*) quedan en GLB. | Implementado (falta validar en maquina del admin) |

## P1 — bugs visuales graves

| # | Problema | Diagnostico | Estado |
|---|----------|-------------|--------|
| 4 | Guardarrail: "textura se sale de la pseudomalla" | `BuildRailsChunk`: banda texturizada mapea v 0.10→1.0 (recorta el fondo de wall.png) y u=s*0.5. FIX APLICADO: v completo 0→1 en BuildRailsChunk Y SecRailsChunk (6d10810). Evaluar wall.png (gris plano) en capturas. RESIDUAL RESUELTO: `textures_lib.make_wall()` (seed 13) genera wall.png 512x512 de guardarrail galvanizado (perfil viga W con 2 costillas en v 0.33/0.66, pernos en u 0.25/0.75, chorreado de laminado, óxido sutil en base, tileable en x); preview en docs/verificacion/texturas_tanda2/wall_v1.png. | CERRADO (falta re-verificar en maquina del admin) — v 0-1 en BuildRailsChunk/SecRailsChunk + wall.png galvanizado tileable (f3f8476) + regen M1 |
| 5 | Carretera: repite la misma seccion y "gira el png" en curvas | `RibbonRow`: u=0..1 ancho fijo, v=s/10 (arco correcto). El efecto "rota" viene de que road.png es una tira completa (cada 10 m repite la escena completa) y en curvas el eje u rota con la normal (correcto pero feo con esa textura). Fix real = textura tileable de asfalto + marcas viales pintadas en shader/vertex, no foto. | CERRADO (falta re-verificar en maquina del admin) — asfalto tileable + marcas viales limpias (693299c, 251ef5b) |
| 6 | Carretera "se corta" | Auditado (6d10810): `BuildRibbonChunk` cubre por construccion (asignacion por punto medio continua entre chunks; quads solapados sin huecos). Los cortes visibles son los CRUCES: dos lechos tallados con cotas distintas se pisan (mismo origen que #1; barreras ya suprimidas). Fix estructural = fusion topologica de corredores (§12.2/12.13, ya en backlog del mundo). | CERRADO (falta re-verificar en maquina del admin) — dos raices resueltas: fusion topologica de corredores (3e95e0d, 1062b25) Y chunks que nunca se horneaban en cota alta por frustum con bounds y=0 (a1caca0, FrustumSphereH) |
| 7 | Llantas giran al reves | `car.c:191` `wheelSpin -= omega*dt` invertido. FIX APLICADO: signo a `+=`. Verificar en juego que steering no era el reclamo. | CERRADO (falta re-verificar en maquina del admin) — wheelSpin += en car.c |

## P2 — estetica ("que la ruta parezca viva, no realista, viva")

| # | Problema | Plan | Estado |
|---|----------|------|--------|
| 8 | tree.png "cuento infantil" pixelado | Redibujar billboard con silueta japonesa (sugi/matsu) en Python/PIL o Blender render: gradiente de copa, ramas visibles, alpha suave; captura para aprobacion antes de subir. | CERRADO (falta re-verificar en maquina del admin) — sugi/matsu estratificado (251ef5b) + atlas veg.png por altitud (087159c) |
| 9 | ground.png verde plano 90s | Textura tileable de pasto con variacion + vertex color ya existente; evaluar 2-3 candidatos (Propia/PolyHaven CC0) con capturas. | CERRADO (falta re-verificar en maquina del admin) — pasto tileable con variacion (251ef5b) + vertex color |
| 10 | Montanas "solo verdes": sin rocas, sin zonas frondosas | GroundColorH ya tiene bandas por altura/pendiente; añadir banda rocosa (pendiente alta → gris) y variacion por ruido; textura de roca para pendientes >0.55. | CERRADO (falta re-verificar en maquina del admin) — banda rocosa + frondosidad en GroundColorH (6d10810) + zonas frondosas via veg.png |
| 11 | Textura carretera no agrada | ver #5. | CERRADO — ver #5 |

## Orden de ataque propuesto

1. #1 intersecciones (bloquea recorrer la ruta)
2. #2/#4/#7 re-verificar en juego con los fixes aplicados
3. #5/#8/#9/#10 tanda de texturas (capturas para aprobacion del admin)
4. #3 VDrift cars (carsnap por modelo)
5. #6 cortes de carretera

## P3 — nuevos del feedback (2026-12-05, segunda prueba)

| # | Problema | Plan | Estado |
|---|----------|------|--------|
| 12 | Piezas: no hay llantas para variar (rin/diseno) | el sistema de partes (parts.c) no tiene categoria de ruedas; aniadir slots de rin (2-3 estilos procedurales o del atlas oem_wheel) | PENDIENTE |
| 13 | Atmofsera: niebla + ambiente tarde/noche + menos distancia de dibujado | fog por distancia + tono ambiente + recorte LOD lejano en japon.c; bonus F1 | CERRADO (falta re-verificar en maquina del admin) — fog horneada + paleta 8 paradas horarias + recorte LOD nocturno (M6) + farolas/semaforos/ventanas (M10/M5). **RE-VERIFICACION ADMIN 2026-12-06: FALLIDA ("no hay niebla", mundo muerto) — ver #20/#22 en P4** |

## P4 — feedback del admin tras probar main fusionado (2026-12-06, tercera prueba)

Fuente: prueba real del admin en main `7241222` (merge de las sesiones nocturnas
ALFA+BRAVO de 2026-12-06). Orden del admin: **registro documental; NO tocar codigo**
para estos items hasta nueva orden. Los veredictos de direccion viven en
`docs/DECISIONES.md` (seccion "prueba del main fusionado").

### Re-verificaciones de items CERRADO: resultado

| Item | Resultado en maquina del admin |
|---|---|
| #5 textura carretera / "gira el png" en curvas | **FALLIDA** — "la carretera no puede generar curvas reales, solo girar un png en cierto angulo" → reabierta como #19 |
| #8 arboles / #10 vegetacion | **FALLIDA** — "los arboles siguen mal, son solo pngs sin coherencia" → reabierta como #21 |
| #13 atmosfera / niebla | **FALLIDA** — "no hay niebla, el mundo se siente muerto" → reabierta como #20/#22 |
| #1/#2/#4/#6/#7 (intersecciones, audio, guardarrail, cortes, llantas) | el admin no las reclamo en esta prueba (manejo/HUD positivos); re-verificar de todas formas en la siguiente tanda |

### Validado positivo por el admin

- **Manejo mas convincente** → rework A5 (4e80c16) APROBADO; linea de fisica cerrada hasta nueva queja.
- **HUD muy bueno** → trabajo de UI en carrera de ALFA (U7/U8/U12/U13) validado.
- **Menus mejor elaborados** → sistema de widgets ui_core + EXTRAS/OPCIONES validados.
- **El motor de musica funciona** → infraestructura A1 (bus, fundidos, volumen en OPCIONES) APROBADA; la pieza no (#18).

### Items nuevos

| # | Problema | Plan | Estado |
|---|----------|------|--------|
| 14 | VRM: renderizado completamente buggeado + mal optimizados; el juego se traba cada vez que aparecen | **P0.** Triar en maquina del admin con GL real (las trabas no son reproducibles en sandbox headless RLSW): coste de carga perezosa, texturas, draw calls por VRM, numero de VRMs simultaneos. La decision VRM 3D sigue vigente (DECISIONES); el problema es integracion/render, no la linea | MITIGACION PARCIAL por ALFA 2026-12-06 (sesion activa): coste de carga medido ~0.65 s por VRM (causa del "se traba"); portrait.c ahora (a) solo re-renderiza el retrato marcado visible (PortraitsMarkVisible, de N renders/frame a ~1) y salta frames sin cambio de pose, y (b) precarga los VRMs de la escena escalonada (1 por frame, sin clavar el cambio de hablante). **2a MITIGACION (misma sesion, tarde):** las 42 variantes optimizadas de characters_opt (lo6000/lo16000) estaban como assets muertos; PortraitPathOf ahora prefiere __lo6000 con fallback al original. Carga medida (portrait_lo_probe): 763-925 ms -> 119-129 ms el modelo; con animaciones+render (portrait_preload_probe): 645-744 -> 166-179 ms por VRM (~4x). Calidad del retrato 256x256 casi identica (docs/verificacion/p14_retratos_lo/). El render buggeado en GL real sigue pendiente del triage del admin (los candidatos ronda 3 de a261055 ayudan) |
| 15 | Rivales IA "medio rotos", sin logica discernible | rework C2: comportamiento legible (trazada clara; la frenada anticipada de 4 sondas no se percibe); el 'ritmo' por pista de rivales.txt ya existe; capturas de una carrera completa y ajuste hasta que el duelo se entienda jugando | REWORK HECHO por ALFA 2026-12-06 (sesion activa, PENDIENTE PRUEBA REAL): rival_car.c es modulo ALFA — lookahead con la velocidad, frenada anticipada por curvatura venidera (~22 m), linea de carrera suave hacia el interior (max 2.2 m) y goma sutil (+18%/-12%, cap 120 m) para que el duelo se mantenga a la vista; luces de freno del rival (frena de verdad). Probe: vel 1.1-29.6 m/s en Alpina 1, NaN=0. Falta: carrera completa en maquina del admin con GL para el ajuste fino del ritmo. **Medicion de duelo completo (tools/duelo_probe, piloto automatico en Mundo 2026-12-06):** vuelta de Mundo = 5204 m; Ren Ozaki (ritmo 0.90) crucero 17-20 m/s => vuelta del rival ~260-300 s y duelo por vuelta de 4-5 min (largo pero finite); NaN=0. **HALLAZGO 1 (ritmo, decision de datos):** cap1 exigia record Mundo <= 75 s, imposible con ruta de 5204 m (~158 s a ritmo ideal) -> corregido a 240 s en capitulos.txt (coherente con cap4: Alpina 2 300 s). **HALLAZGO 2 (cruce con BRAVO):** WorldProgressAt salta de corredor en los cruces (u 0.13->0.00 con el rival en marcha a 10 m/s; u 0.30->0.45 con el coche PARADO) -> rompe el conteo de vueltas del rival (laps nunca incrementa en Mundo en 150 s) y el hueco del duelo; misma raiz que #1/#6 (corredores que se cruzan), necesita fusion topologica o exclusion por corredor en world.c |
| 16 | Eventos se superponen entre si; deben ser uno por uno | exclusion mutua de modos (SP duel/sprint/drift/liga/contrarreloj corriendo a la vez); un solo modo activo por carrera, dictado por el evento armado en EXTRAS; sin evento = carrera libre sin modos | HECHO por ALFA 2026-12-06 (sesion activa): RaceMode/RaceModeResolve en main.c (LIBRE/DUELO/TIEMPO/SPRINT segun EventosArmada), ResetRace solo arranca rival en DUELO, select.c sin toggle T y muestra "EVENTO ARMADO"/"CARRERA LIBRE", EventosArm acepta todos los tipos (antes solo sprint: causa raiz de que el duelo quedara sin rival); verificado por capturas (barras SP presentes solo en duelo). **RESTA lado BRAVO**: SpTick de japon.c auto-arranca duelos SP en Japon sin apagador externo (JaponSpReset no basta porque SpTick rearma) — coordinar un JaponSpDisable(bool) |
| 17 | Minimapa: puntos de jugador y rival no acoplados a la posicion real | mapping minimapa<->mundo desincronizado; U12 delega en JaponDebugMinimapDraw (BRAVO); unificar la transform con TrackProgressAt/WorldProgressAt y verificar por captura con el coche en hitos conocidos de la ruta | HECHO por ALFA 2026-12-06 (sesion activa): la transform mundo->mapa estaba CORRECTA (sonda tools/mapcheck: 400/400 puntos de JaponRoutePoint sobre el rojo del mapa, inicio exacto, jugador a 1 px) — lo que faltaba era informacion: hud.c ahora dibuja la RUTA en runtime (no el PNG estatico), los 3 rivales IA y unifica la transform en HudJpnMapPt |
| 18 | Musica procedural: la PIEZA no gusta (el MOTOR si) | veredicto dividido (DECISIONES 2026-12-06): motor/bus/fundidos APROBADOS; recomponer con tools/gen_music.py (armonia, timbrica, tempo) o reemplazar la pieza, sin tocar audio_sys | RECOMPUESTA por ALFA 2026-12-06 (sesion activa, PENDIENTE VEREDICTO): direccion night-drive (Am7-Fmaj7-Cmaj7-G6 + giro Dm7-E7), menu 88 BPM calido, carrera 132 BPM en 2 secciones con lead melodico en la 2a; estereo con paneo/Haas, sidechain, eco ping-pong, loop de costura exacta; audio_sys intacto |
| 19 | Carretera en curvas: "solo gira un png en cierto angulo, se ve horrible" | re-verificacion del fix #5 FALLIDA; investigar UV/vertex en curvas de radio pequeno (rotacion visible del tile) y plantear alternativas (proyeccion del asfalto, malla real) | REABIERTO |
| 20 | Iluminacion: "no funciona", no se percibe | re-verificacion M5/M6 (ventanas emisivas, paleta nocturna, farolas LampGlowDraw) FALLIDA: posible estado dia por defecto en el juego real o fallo del shader uNight con GL de escritorio; reproducir con captura_japon en la maquina del admin | REABIERTO |
| 21 | Arboles: "solo pngs", sin coherencia | re-verificacion #8/#10 FALLIDA; evaluar mallas 3D low-poly (catalogo Quaternius/Kenney ya en assets/decor) o billboards multicapa con orden por distancia | REABIERTO |
| 22 | Edificios y detalles de ambientacion "horribles"; mundo muerto | paquete integral de ambientacion (el detalle M11 no se percibe; town2 inalcanzable — decision pendiente en ENTREGA-BRAVO §5); revision completa con capturas comparativas para veredicto del admin antes de invertir | PENDIENTE |
| 23 | Trafico "eh" (sin definir) | M7 pulir: comportamiento, velocidades, presencia y sentido de circulacion; prioridad menor que #14-#21 | PENDIENTE |

### Orden de ataque propuesto para P4

1. #14 VRM (P0: traba el juego y bloquea la linea de personajes)
2. #16 eventos superpuestos (rompe el bucle de juego nuevo)
3. #19 carretera en curvas + #20 iluminacion (identidad visual)
4. #17 minimapa + #15 rivales (legibilidad del duelo)
5. #21 arboles + #22 ambientacion + #23 trafico
6. #18 recomponer la pieza musical (motor se queda)
