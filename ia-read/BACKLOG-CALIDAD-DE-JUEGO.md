# BACKLOG calidad de juego — feedback del admin tras probar main (2026-12-05)

Fuente: prueba real del admin en main `532a8a2` (mundo abierto, coche y
recorrido completo). Triage de BRAVO con evidencia de codigo. Regla:
nada de aqui toca invariantes §5 ni VRMs de main.

## P0 — bloquea jugar (primero)

| # | Problema | Diagnostico | Estado |
|---|----------|-------------|--------|
| 1 | Intersecciones: donde 2 carreteras se cruzan chocan sus barreras y trancan el paso | `s_routeWall` (roads.bin) se marca por carretera sin exclusion en cruces; el muro global `TrackWallHit` bloquea. Fix en pipeline (build_japon/extract_*): suprimir barrera a <10 m de un cruce, o ventana de gracia en colision C. | PENDIENTE (pipeline + C) |
| 2 | Audio "sobresaturado y totalmente roto" | WAVs medidos: picos 0.60, sin clipping en fuente. Lo roto = costuras de loop (0.3-2.1 s, click cada vuelta) + pitch hasta 3.2x. FIX APLICADO: crossfade de costura en `EngineWavLoad` (audio_sys.c). Re-evaluar en juego. | FIX PARCIAL aplicado |
| 3 | Autos de VDrift buggeados (solo evo9 bien) | sr_* cargan con uvFlip/escala automatica; revisar UvFlipLookup por modelo + wheelCount/wheelCtr en sr_*. Requiere capturas carsnap por modelo. | PENDIENTE |

## P1 — bugs visuales graves

| # | Problema | Diagnostico | Estado |
|---|----------|-------------|--------|
| 4 | Guardarrail: "textura se sale de la pseudomalla" | `BuildRailsChunk`: banda texturizada mapea v 0.10→1.0 (recorta el fondo de wall.png) y u=s*0.5. FIX APLICADO: v completo 0→1. Falta revisar SecRails (mismo patron) y evaluar wall.png (gris plano) en capturas. | FIX PARCIAL aplicado |
| 5 | Carretera: repite la misma seccion y "gira el png" en curvas | `RibbonRow`: u=0..1 ancho fijo, v=s/10 (arco correcto). El efecto "rota" viene de que road.png es una tira completa (cada 10 m repite la escena completa) y en curvas el eje u rota con la normal (correcto pero feo con esa textura). Fix real = textura tileable de asfalto + marcas viales pintadas en shader/vertex, no foto. | PENDIENTE (asset nuevo) |
| 6 | Carretera "se corta" | Hipotesis: huecos de ribbon en bordes de chunk / cruces. Reproducir con capturas en cruces antes de tocar. | PENDIENTE |
| 7 | Llantas giran al reves | `car.c:191` `wheelSpin -= omega*dt` invertido. FIX APLICADO: signo a `+=`. Verificar en juego que steering no era el reclamo. | FIX aplicado |

## P2 — estetica ("que la ruta parezca viva, no realista, viva")

| # | Problema | Plan | Estado |
|---|----------|------|--------|
| 8 | tree.png "cuento infantil" pixelado | Redibujar billboard con silueta japonesa (sugi/matsu) en Python/PIL o Blender render: gradiente de copa, ramas visibles, alpha suave; captura para aprobacion antes de subir. | PENDIENTE |
| 9 | ground.png verde plano 90s | Textura tileable de pasto con variacion + vertex color ya existente; evaluar 2-3 candidatos (Propia/PolyHaven CC0) con capturas. | PENDIENTE |
| 10 | Montanas "solo verdes": sin rocas, sin zonas frondosas | GroundColorH ya tiene bandas por altura/pendiente; añadir banda rocosa (pendiente alta → gris) y variacion por ruido; textura de roca para pendientes >0.55. | PENDIENTE |
| 11 | Textura carretera no agrada | ver #5. | PENDIENTE |

## Orden de ataque propuesto

1. #1 intersecciones (bloquea recorrer la ruta)
2. #2/#4/#7 re-verificar en juego con los fixes aplicados
3. #5/#8/#9/#10 tanda de texturas (capturas para aprobacion del admin)
4. #3 VDrift cars (carsnap por modelo)
5. #6 cortes de carretera
