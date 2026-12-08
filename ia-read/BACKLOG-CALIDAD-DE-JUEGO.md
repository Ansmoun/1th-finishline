> **HISTORICO (triage 2026-12-05)**: solo como referencia. El feedback
> vigente del admin es `ia-read/FEEDBACK-ADMIN-2026-12-08.md`; los items
> marcados CERRADO aqui ya no mandan. No ejecute nada de esta lista sin
> verificar vigencia.

# BACKLOG calidad de juego — feedback del admin tras probar main (2026-12-05)

Fuente: prueba real del admin en main `532a8a2` (mundo abierto, coche y
recorrido completo). Triage de BRAVO con evidencia de codigo. Regla:
nada de aqui toca invariantes §5 ni VRMs de main.

## P0 — bloquea jugar (primero)

| # | Problema | Diagnostico | Estado |
|---|----------|-------------|--------|
| 1 | Intersecciones: donde 2 carreteras se cruzan chocan sus barreras y trancan el paso | `s_routeWall` (roads.bin) se marca por carretera sin exclusion en cruces; el muro global `TrackWallHit` bloquea. FIX APLICADO (6d10810): `build_japon.py` con rejilla espacial de todas las vias; bits de valla (rails.bin) y muro de la ruta principal suprimidos a <13 m de cualquier OTRA via. Regenerar assets y validar. | CERRADO (falta re-verificar en maquina del admin) — FIX 6d10810 + regen M1 c6cda34, valida_cruces OK (0 muros/0 vallas a <13 m) |
| 2 | Audio "sobresaturado y totalmente roto" | WAVs medidos: picos 0.60, sin clipping en fuente. Lo roto = costuras de loop (0.3-2.1 s, click cada vuelta) + pitch hasta 3.2x. FIX APLICADO: crossfade de costura en `EngineWavLoad` (audio_sys.c). Re-evaluar en juego. | FIX PARCIAL aplicado |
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
| 12 | Piezas: no hay llantas para variar (rin/diseno) | el sistema de partes (parts.c) no tiene categoria de ruedas; aniadir slots de rin (2-3 estilos procedurales o del atlas oem_wheel) | HECHO (ALFA 2026-12-07, A4/A9): 3 rines procedurales (ModelRimMake, rim_test) montables en el taller con preview 3D giratorio y ciclo de vida verificado (uisnap_rimcycle 8/8); precio creciente; falta veredicto del admin sobre el aspecto |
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
| 14 | VRM: renderizado completamente buggeado + mal optimizados; el juego se traba cada vez que aparecen | **P0.** Triar en maquina del admin con GL real (las trabas no son reproducibles en sandbox headless RLSW): coste de carga perezosa, texturas, draw calls por VRM, numero de VRMs simultaneos. La decision VRM 3D sigue vigente (DECISIONES); el problema es integracion/render, no la linea | PARCIAL (ALFA 2026-12-07): retratos con lo16000/lo6000 (2.2x-6.2x mas rapido), precarga en dialogo, fix PID loader, paquete de veredicto de los 15 indeterminados (`docs/personajes/PAQUETE-VEREDICTO-15.md`); (ALFA 2026-12-07b, A6) presupuesto configurable de personajes en carrera 0..3 con eviction LRU (`PortraitsSetBudget`, OPCIONES 'Personajes en carrera', solo limita en carrera), metricas en devMode, `portrait_test` (17 checks LRU) y `vrm_bench` (0.77/9.45/24.4/36.0 ms con 0..3) en CI; falta triar en maquina del admin |
| 15 | Rivales IA "medio rotos", sin logica discernible | rework C2: comportamiento legible (trazada clara; la frenada anticipada de 4 sondas no se percibe); el 'ritmo' por pista de rivales.txt ya existe; capturas de una carrera completa y ajuste hasta que el duelo se entienda jugando | REABIERTO |
| 16 | Eventos se superponen entre si; deben ser uno por uno | exclusion mutua de modos (SP duel/sprint/drift/liga/contrarreloj corriendo a la vez); un solo modo activo por carrera, dictado por el evento armado en EXTRAS; sin evento = carrera libre sin modos | HECHO (ALFA 2026-12-07, A2; `modos_test` en CI) |
| 17 | Minimapa: puntos de jugador y rival no acoplados a la posicion real | mapping minimapa<->mundo desincronizado; U12 delega en JaponDebugMinimapDraw (BRAVO); unificar la transform con TrackProgressAt/WorldProgressAt y verificar por captura con el coche en hitos conocidos de la ruta | HECHO (ALFA 2026-12-07): `minimap_align` 95/95 en CI + `docs/VERIFICACION-MINIMAPA-17.md`; falta re-verificar en maquina del admin |
| 18 | Musica procedural: la PIEZA no gusta (el MOTOR si) | veredicto dividido (DECISIONES 2026-12-06): motor/bus/fundidos APROBADOS; recomponer con tools/gen_music.py (armonia, timbrica, tempo) o reemplazar la pieza, sin tocar audio_sys | HECHO PARCIAL (ALFA 2026-12-07, A1+A3+A2): 3 piezas Bach integradas con selector persistente + catalogo A2 de 6 generos integrado al selector (EUROBEAT/J-RAVE/PHONK/FUNK/HOUSE/RALLY-HOUSE, DECISION SIN VEREDICTO: opcionales, default ORIGINAL); veredicto del admin pendiente para defaults |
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

## P5 — features del género (orden del admin 2026-12-07, referencias: NFS/U2-Carbon, Wangan Midnight, Initial D)

| # | Feature | Plan | Asignado | Estado |
|---|---------|------|----------|--------|
| 24 | Vinilos solo en la carrocería: detectar la región de la textura del cuerpo y pintar SOLO ahí, ignorando vidrios e interior | máscaras por material/UV en model.c (`ModelVinylRegion`); sin tintado barato de todo el modelo | BRAVO motor + ALFA menú | PARCIAL (ALFA 2026-12-07, A4): menú de vinilos con preview/categorías/compra; máscara de motor BRAVO pendiente (stubs en `src/alfa_stubs.c`) |
| 25 | Pintura de carrocería por máscara (color del cuerpo real, no tinte global) + color de INTERIORES cambiante | mismo mecanismo de máscaras del #24; selector en garage | BRAVO motor + ALFA UI | PARCIAL (ALFA 2026-12-07, A5): UI por región + persistencia por coche (`paint_test` en CI); máscara de motor BRAVO pendiente |
| 26 | Ruedas intercambiables (slots de rin; por ahora reutilizando las ruedas de otros modelos del catálogo) | parts.c slot de rueda + montaje de geometría de rueda de otro coche vía model.c; 2-3 sets | ALFA datos/UI + BRAVO montaje | PARCIAL (ALFA 2026-12-07, A5): pestaña RINES con montaje de rin de otro coche + persistencia; (ALFA 2026-12-07b, A9) fix de indices del taller: el set 8 (camion) no se listaba ni tenia precio (ademas GarageWsetPrecio(8) leia kRimPrecio[-1]), la fila 'Rin desde' colisionaba con el rin 2 (ambos en s_item 11) — ahora sets 0..8, rines 9..11, 'Rin desde'=12, con preview 3D del rin y `GarageApplyDebugEnv` para uisnap; montaje motor BRAVO pendiente (stubs) |
| 27 | Carretera con canteo/peralte transversal VARIABLE según la realidad (más alta de un lado) + imperfecciones y protuberancias dinámicas | mapeador (build_japon.py): cross-slope del DEM por muestra + ruido en la capa fina; validar gates offline antes de build | BRAVO | PENDIENTE |
| 28 | Infraestructura vial real: muros anti-deslizamiento en cortes (contención de tierra), cunetas/drenaje, señales de tránsito (curvas, chevrones en horquillas) | colocación data-driven (pendiente de corte, radio de curva), assets decor ya con licencia | BRAVO | PENDIENTE |
| 29 | Drift como mecánica usable (hoy solo pierde tracción = desventaja) | física: sustentación controlada, contra-volante asistido, recuperación, recompensa por ángulo/velocidad; puntuación J5 visible; harness C9 como red de seguridad | BRAVO física + ALFA HUD | PARCIAL (ALFA 2026-12-07, A7): puntuación J5 visible (puntos/ángulo/multiplicador/cadena/banco) + economía (`drift_test` en CI); física BRAVO pendiente |
| 30 | Faros delanteros REALES (cono de luz de noche) + luces emisivas freno/reversa | pase emisivo + proyección barata (light cone en el suelo, presupuesto Celeron) | BRAVO | PENDIENTE |
| 31 | Menú de vinilos pulido (motor + UI) | galería con preview del vinilo sobre el coche, categorías, compra | ALFA | HECHO (ALFA 2026-12-07, A4) |
| 32 | Tutorial NO debe reaparecer en cada selección de pista | flag persistente en save (mostrar una vez); revisar disparo en select.c | ALFA | HECHO (ALFA 2026-12-07, A1; `tutorial_test` en CI) |
| 33 | Edificios creíbles (#22) + árboles 3D con posición con sentido (#21) + niebla y luz nocturna perceptibles (#20) | paquete de ambientación integral con capturas comparativas antes de invertir | BRAVO | PENDIENTE |

### Ideas del género listas para después de P5 (no implementar aún)
- **TXR**: rivales deambulando en el mundo abierto que se pueden retar en cualquier momento (liga viva) — J6 es el gancho.
- **Initial D**: duelo de descenso con catch-up por distancia y "sucursal" de rivales por montaña — refinamiento del SP duel (J3).
- **Wangan**: tramos de alta velocidad con tráfico denso nocturno como obstáculo real — refinamiento de M7.
- **NFS Carbon**: duelos de cañón (canyon) en 2 mangas — variante de evento J2 con la ruta de montaña existente.
