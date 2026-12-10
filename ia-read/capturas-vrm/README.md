# Capturas de verificacion VRM (megumi 2892192094985798905)

Generadas en el sandbox con el pipeline de retratos ACTUAL (camara -Z,
RT 1024x1280, characters_opt regenerados). Renderer software RLSW.

- megumi_bind.png — pose bind (T-pose), camara -Z
- megumi_idle.png — clip idle aplicado, camara -Z
- megumi_idle_cara.png — recorte de la mitad superior del idle
- megumi_bind_ANTES_camara+Z_espalda.png — como se veia ANTES del fix
  (camara +Z = ESPALDA del personaje), para comparar de un vistazo.

## Que comprobar en tu PC (GPU real)

Compara el retrato del modo historia en tu juego con megumi_idle.png:

1. Si en TU PC la cara se ve BIEN (ojos/cejas/boca en sitio): todo OK,
   el fix de camara es correcto y no hay que hacer nada mas.
2. Si en TU PC los rasgos salen INVERTIDOS verticalmente (boca arriba,
   ojos abajo) mientras que aqui se ven bien: tu raylib real muestrea las
   texturas distinto al sandbox -> regenerar con:
   `python3 tools/chars/vrm_optimize.py --in assets/characters --out
   assets/characters_opt --flip-uv`
3. Si AQUI se ven invertidos y en TU PC bien: nada que hacer (el
   renderer software del sandbox es el que invierte, como ya paso con
   las capturas de pistas).

NOTA: el sandbox tiene el eje V de texturas y el framebuffer con
convenciones distintas a la GPU real (demostrado con quad GLB sintetico);
estas capturas son orientativas para comparar orientacion y encuadre,
no color/Textura exactos.
