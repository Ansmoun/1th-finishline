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
