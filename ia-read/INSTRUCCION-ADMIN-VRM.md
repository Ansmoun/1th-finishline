# VRM: causa raiz FINAL del "plastico derretido" (2026-12-10)

## Resumen para el admin

El "plastico derretido" NO era (solo) el decimador. Esta sesion se
demostraron con harnesses dos causas reales y se aplicaron fixes:

1. **La camara de retratos mostraba la ESPALDA.** Los VRM de VRoid miran
   hacia -Z; PortraitRender tenia la camara en +Z. Los retratos del modo
   historia mostraban la parte de atras del personaje (pelo y ropa sin
   cara). FIX: camara en -Z en src/portrait.c. Verificado con bind y con
   animacion: los rasgos del atlas facial salen en posicion anatomica
   correcta.

2. **El GLB reempaquetado tenia 3 skins identicas** (VRoid emite una skin
   por nodo mesh: Face/Body/Hair). raylib solo carga skins[0]
   ("can only load one skin"). FIX: vrm_optimize.py ahora colapsa las
   skins identicas a una sola al reempaquetar (verificado en los 21 VRM
   originales: todas comparten exactamente el mismo array de joints).
   Los characters_opt del repo ya estan REGENERADOS con esto (34 archivos,
   133 MB, proteccion facial activa).

3. **La RT de retratos era 512x640** y se escala a la altura de la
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
