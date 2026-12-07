# Verificacion del minimapa (backlog P4 #17) — 2026-12-07 (ALFA)

## Que reclamaba #17
"Puntos de jugador y rival no acoplados a la posicion real; mapping
minimapa<->mundo desincronizado". El plan pedia unificar la transform con
TrackProgressAt/WorldProgressAt y verificar por captura con el coche en
hitos conocidos de la ruta.

## Metodo
`preview.png` (2752x2752) lleva la ruta pintada en ROJO (220,60,50) por
`tools/mundo_japon/build_japon.py` (linea ~1535) en coordenadas de pixel
`((x - wx0) / HM_PX, (z - wy0) / HM_PX)`. Como `JPN_HM_DIM * JPN_HM_PX =
2752 * 8 m = 22016 m = JPN_WIN_SIZE`, la textura cubre exactamente la
ventana JPN y un pixel = 8 m. Si la transform del minimapa
(`WorldToMap` en src/japon_debug.c: `(x - JPN_WIN_X0) / JPN_WIN_SIZE`)
esta bien acoplada, muestrear el PNG en la posicion proyectada de
`JaponRoutePoint(i)` debe caer sobre la linea roja.

Se lee el PNG directamente (LoadImage, sin render RLSW), asi que la
comparacion de color es exacta y no depende del swap R/B del sandbox.

## Resultado
- `build/minimap_align` (nuevo, tools/minimap_align.c): **95/95 muestras
  sobre la ruta pintada (100.0%, margen 2 px = 16 m)** -> exit 0.
  Registrado en tools/build_harnesses.sh y en el bucle de tests de CI
  (.github/workflows/ci.yml) como guard de regresion permanente.
- Captura del minimapa enriquecido: docs/capturas/minimapa_akagi.png
  (ruta + POIs + leyenda + jugador en JaponRoutePoint(n/3); el punto
  amarillo del jugador verifico por scan de pixeles en (892,32), la
  proyeccion teorica exacta; en RLSW se ve cian por el swap R/B).
- Muestreo denso previo (24 pts, sin margen): 23/24 sobre la linea; el
  unico fallo es i=0, donde el generador empieza la linea roja en i=1.

## Veredicto
La transform minimapa<->mundo de Japon esta CORRECTAMENTE acoplada; el
reporte del admin probablemente corresponde a una ronda previa (main
7241222, 2026-12-06) o a la percepcion en movimiento. Los tres puntos
que dibuja el HUD de Japon (jugador en JaponDebugMinimapDraw, meta de
sprint J4 y rival en src/hud.c:596-608 y 642-660) usan la MISMA
transform JPN_WIN, por lo que quedan cubiertos por la misma evidencia.

## Pendiente para el admin (sin veredicto)
- Re-probar en la maquina con GL real: si el desacople se percibe ahi,
  el sospechoso restante seria el escalado del minimapa (hoy 220 px
  fijos) o una preview.png desactualizada vs roads_v2; minimap_align
  fallaria en CI si eso pasara.
