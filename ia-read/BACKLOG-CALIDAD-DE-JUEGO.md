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
| 12 | Piezas: no hay llantas para variar (rin/diseno) | el sistema de partes (parts.c) no tiene categoria de ruedas; aniadir slots de rin (2-3 estilos procedurales o del atlas oem_wheel) | PENDIENTE |
| 13 | Atmofsera: niebla + ambiente tarde/noche + menos distancia de dibujado | fog por distancia + tono ambiente + recorte LOD lejano en japon.c; bonus F1 | CERRADO (falta re-verificar en maquina del admin) — fog horneada + paleta 8 paradas horarias + recorte LOD nocturno (M6) + farolas/semaforos/ventanas (M10/M5) |
