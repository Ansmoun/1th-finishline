# HALLAZGO: Contorno negro (inverted hull) en Cycles y en el pipeline GLB

Fecha: 2026-12-04. Contexto: cabeza anime PS2 v2
(`tools/chars/blender/04_head_ps2.py`).

## Receta del contorno estilo PS2 (inverted hull)

Duplicar la malla, desplazar los vértices `thick` a lo largo de sus
normales (`bm.normal_update()` ANTES del offset), y darle un material que
solo se vea en el borde de la silueta:

- Nodos: `Geometry.Backfacing` -> `Mix Shader.Fac`;
  `Transparent BSDF` -> input 1; `Emission` (negro) -> input 2.
- Así los rayos de cámara atraviesan el anverso (transparente), ven el
  modelo, y solo en el borde siluetean el reverso del cascarón (negro).

## Trampa 1 — el hull bloquea TODA la luz (la cabeza se vuelve negra)

El mix anterior deja pasar los rayos de cámara pero NO los de SOMBRA: un
rayo de sombra que sale de la cabeza atraviesa el cascarón desde dentro,
golpea su reverso -> `Backfacing=1` -> Emission opaca -> el hull actúa de
sombrilla y toda la cabeza cae en el lado oscuro del Toon (60% del render
casi negro).

**Fix**: `objeto.visible_shadow = False` en cada hull (solo afecta rayos
de sombra; el borde negro de cámara se conserva).

Método de diagnóstico que funcionó (recomendado para futuros casos):
renders aislando objetos (ocultar hulls / solo hull / solo cabeza) +
escaneo de píxeles comparando negro de emision vs negro de sombra (son
colores distintos: (38,38,48) vs (33,28,31)).

## Trampa 2 — "negro" de emision no se ve negro

Con `view_transform='Standard'`, emisión lineal 0.02 se muestra en sRGB
como **(38,38,48)**: un gris azulado que el ojo y el analizador visual no
leen como línea negra. Para un contorno negro real: color lineal
`0.0015` (sRGB ~(5,5,7)).

## Verificación objetiva (más fiable que el analizador visual)

Escaneo de píxeles del PNG con alpha:
1. Silueta = alpha > 60.
2. Contorno = píxeles del color exacto de emisión a <=2px de fondo
   transparente.
3. Cobertura angular: dividir el contorno en 24 sectores de 15°; un
   anillo completo debe cubrir ~24/24. Resultado v2: 1352 px, 24/24.

El analizador visual dio falsos negativos (dijo "ojos no visibles" con
1264 px de iris medibles). REGLA: ante contradicción, escaneo de píxeles
primero; el analizador solo como segunda opinión.

## Convención UV de la cabeza (verificada empíricamente)

NO fiarse de comentarios del código: leer las UVs del mesh. Resultado
real: **v crece hacia abajo (v=1 mentón, v=0 corona)** — cara frontal
en u=0.75. En PIL, `vy(v) = (1-v)*S`. La boca (v=0.635) está DEBAJO de
los ojos (v=0.485): correcto. La "boca invisible" era tamaño/contraste,
no posición.

## Export glTF: Toon no existe para glTF

El exportador glTF de Blender **ignora ShaderNodeBsdfToon**: exporta sin
texturas ni baseColor (la piel sale gris en el motor). Fix
(`04_export.py`): antes de exportar, rewirar cada material a
`ShaderNodeBsdfPrincipled` (piel -> textura embebida; pelo ->
baseColorFactor) solo en memoria, sin reguardar el blend. El motor (RLSW)
aplica su propio shading, así que Principled + colores planos basta.

## charsnap (motor) — requisitos

- Necesita la variable `DISPLAY` definida (cualquier valor: el renderer
  es software, RLSW) o no escribe PNGs.
- El directorio de salida debe existir ANTES (no lo crea).
- Salida: `<outdir>/<name>_front.png`, `_34.png`, `_rear.png`.
- El framebuffer RLSW intercambia canales R/B: los colores del PNG del
  motor salen permutados respecto al Blender. Verificar con píxeles, no
  con nombres de color.
