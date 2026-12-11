# Capturas TOON — demo A/B del evo9 (peticion del admin: "demuestralo")

## Que es

Lamina A/B del evo9 con la propuesta P2-TOON aplicada en render: posterizacion
de luz (ShaderNodeBsdfToon con las texturas ORIGINALES del GLB, sin tocar el
asset) + contornos Freestyle + cielo degradado + sombra dura. El GLB no se
modifica: es SOLO una propuesta de direccion de arte para el veredicto del
admin (veredicto estetico = SOLO admin; el sandbox es renderer por software y
el agente no tiene vision fiable).

- `lamina_evo9_ab.png`: IZQ original (GLB tal cual, misma camara y luces) | DER propuesta toon.
- `evo9_original.png` / `evo9_toon.png`: las dos mitades por separado.
- Regenerables con `tools/blender_toon/toon_render.py` (blender -b --factory-startup -P toon_render.py -- all; env EVO9_GLB y TOON_OUT).

## Verificacion por datos (agente sin vision fiable)

- Contornos freestyle presentes: 2.38% de pixeles del render cambian al
  desactivar freestyle (esperado 0.3-6%).
- Composicion: cielo degradado 45% azul / 13% horizonte calido; coche 32% de
  la frame; diff medio original-vs-toon 9.9 (materiales cambiados, fondo
  identico).
- Los 3 renders son Cycles CPU 64 muestras denoised, 800x500, misma camara
  track-to 3/4.

## Pendiente

Veredicto del admin sobre la lamina. Si aprueba la direccion: F2/F3 de
P2-TOON (posterizacion en engine + contornos solo GL desktop) y estilizar
pistas/props con la misma gramatica. Si rechaza: la linea toon se cierra y
el prototipo de diversion se hace con los assets tal cual.

## Vista frontal (2a lamina, a peticion del admin)

`lamina_evo9_frente_ab.png` — misma receta toon, camara FRONTAL exacta (mitades: `evo9_original_frente.png` / `evo9_toon_frente.png`).

- El frente NO se adivina: se detecta por datos del propio GLB. Los nodos `wheel_FR`/`wheel_FL` (F = front, centroid en y=+1.43 tras importar a Blender) contra `wheel_RR`/`wheel_RL` (y=-1.21) definen el vector frontal; el script lo normaliza y coloca la camara en ese eje (loc (0, 7.07, 1.44), target (0, 0.11, 0.36) medido con CAM-PROBE).
- Verificacion por datos: camara centrada en X (cx=0.500 del frame en ambas mitades), coche abarcando el ancho, contornos Freestyle presentes 11.2% de pixeles oscuros en la toon.
- Activacion: `TOON_VIEW=front TOON_OUT=<dir>` (por defecto sigue la 3/4). En `tools/blender_toon/toon_render.py`.
