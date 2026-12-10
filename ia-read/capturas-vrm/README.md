# Capturas de verificacion VRM (megumi 2892192094985798905)

Generadas en el sandbox con el pipeline de retratos ACTUAL (camara -Z,
RT 1024x1280, characters_opt regenerados CON el fix de indices).
Renderer software RLSW.

- megumi_bind.png — pose bind (T-pose), camara -Z
- megumi_idle.png — clip idle aplicado, camara -Z
- megumi_idle_cara.png — recorte 1:1 de la cara en idle
- megumi_bind_ANTES_camara+Z_espalda.png — como se veia ANTES del fix
  (camara +Z = ESPALDA del personaje), para comparar de un vistazo.

## Causa raiz de las "texturas rotas" (CONFIRMADA y ARREGLADA)

No eran las texturas (eran pixel-perfect) ni la decimacion: era que
vrm_optimize.py convertia los INDICES u32 a float32 y los reescribia
con componentType FLOAT (5126), prohibido por glTF. Raylib rechazaba
los indices ("Indices data format not supported"), quedaba
mesh.indices = NULL y dibujaba cada prim como malla NO indexada
(triangleCount*3 vertices de un buffer menor) = triangulos basura
superpuestos = "plastico derretido / texturas completamente rotas".

Verificacion con el fix (indices u32 preservados):

- reempaquetado sin decimacion: render identico al original
  PIXEL A PIXEL (diff medio 0.0, max 0 sobre RT 1024x1280).
- lo16000 decimado: mismas texturas, misma cara, misma ropa; solo
  algo menos de detalle geometrico (LOD).
- los 34 characters_opt del repo fueron regenerados con el fix.

## Que comprobar en tu PC (GPU real)

Abre el modo historia y compara con megumi_idle.png:

1. Cara/texturas bien: todo OK, no hay que hacer nada mas.
2. Rasgos INVERTIDOS verticalmente en tu PC (boca arriba, ojos abajo):
   regenerar con `python3 tools/chars/vrm_optimize.py --in
   assets/characters --out assets/characters_opt --flip-uv` (la bandera
   existe para ese caso; aqui se ve correcto sin ella).
