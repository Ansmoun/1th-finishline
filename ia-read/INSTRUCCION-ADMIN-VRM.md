# VRM: causa raiz FINAL del "plastico derretido" (2026-12-10, ACTUALIZADA)

## Resumen para el admin

El "plastico derretido" tenia CUATRO causas reales, todas con fix
aplicado y verificado:

1. **La camara de retratos mostraba la ESPALDA.** Los VRM de VRoid miran
   hacia -Z; PortraitRender tenia la camara en +Z. Los retratos del modo
   historia mostraban la parte de atras del personaje (pelo y ropa sin
   cara). FIX: camara en -Z en src/portrait.c. Verificado con bind y con
   animacion: los rasgos del atlas facial salen en posicion anatomica
   correcta.

2. **LOS INDICES SE REESCRIBIAN COMO FLOAT (CAUSA PRINCIPAL DE LAS
   "TEXTURAS COMPLETAMENTE ROTAS").** vrm_optimize.py convertia los
   indices u32 a float32 al reempaquetar y los escribia con
   componentType FLOAT (5126), prohibido por glTF. Raylib los rechazaba
   ("Indices data format not supported"), quedaba mesh.indices = NULL y
   dibujaba cada prim como malla NO indexada (triangleCount*3 vertices
   de un buffer con menos) = triangulos basura superpuestos = modelo
   fragmentado/derretido en CUALQUIER GPU. FIX: read_accessor preserva
   el dtype original (u32 indices -> u32, joints u16 -> u16) y se
   propaga el flag normalized. Verificacion: reempaquetado sin decimar
   vs original = render identico PIXEL A PIXEL (diff 0.0 sobre
   1024x1280). Los 34 characters_opt del repo YA ESTAN regenerados con
   el fix.

3. **El GLB reempaquetado tenia 3 skins identicas** (VRoid emite una skin
   por nodo mesh: Face/Body/Hair). raylib solo carga skins[0]
   ("can only load one skin"). FIX: vrm_optimize.py ahora colapsa las
   skins identicas a una sola al reempaquetar (verificado en los 21 VRM
   originales: todas comparten exactamente el mismo array de joints).

4. **La RT de retratos era 512x640** y se escala a la altura de la
   pantalla (pixelado/borroso). FIX: 1024x1280 (mismo aspecto).

## UNA verificacion que SOLO puedes hacer tu (GPU real)

El renderer software del sandbox (RLSW) muestrea las texturas con v
invertido respecto a raylib real (demostrado con un quad GLB sintetico de
gradiente en /tmp, no commiteado). NO se cambio ninguna UV: en raylib real
la convencion glTF se cumple y los rasgos deben verse bien.

**Al abrir el juego en tu PC**: mira un retrato del modo historia.
- Si ojos/cejas/boca estan bien -> nada mas que hacer.
- Si los ves verticalmente invertidos (boca arriba, ojos abajo) ->
  regenerar con el flip: `python3 tools/chars/vrm_optimize.py
  --in assets/characters --out assets/characters_opt --flip-uv`
  (bandera nueva, apagada por defecto; razon documentada en el codigo).

## Dato util

Los originales de los 21 personajes siguen en el ref del PR #12
(`refs/pull/12/head`, rama borrada pero GitHub conserva el head). Asi fue
como se regeneraron los characters_opt del repo sin acceso a tu PC:
```
git fetch origin refs/pull/12/head:pr12
git ls-tree -r pr12 --name-only | grep 'assets/characters/.*\.vrm$'
git show pr12:<ruta> > <id>.vrm
```
Los 4 ids que se recortaron por peso en el aligerado siguen fuera del repo
(1620000625477528222, 3490374042844579208, 3899746757365845562,
8385614449951240169); sus derivados nuevos quedaron en el sandbox por si
los quieres re-agregar.


## PRUEBA A/B en tu GPU real (nuevo, 2026-12-10)

Para distinguir si un defecto que veas viene de la OPTIMIZACION o del
MAPEADO (convencion V de texturas), el VRM ORIGINAL de megumi ahora esta
en assets/characters/2892192094985798905.vrm. Mueve temporalmente sus
derivados (2892192094985798905__lo16000.vrm y __lo6000.vrm) fuera de
assets/characters_opt, abre el modo historia y compara:

- El ORIGINAL se ve mal en tu GPU (bien en las capturas del sandbox):
  problema de mapeado/carga, no de optimizacion. Si los rasgos faciales
  salen verticalmente invertidos -> regenerar con --flip-uv.
- El ORIGINAL se ve bien y el optimizado mal: reportar con captura
  (en el sandbox ambos son practicamente identicos).

Restaura los derivados despues del test.
