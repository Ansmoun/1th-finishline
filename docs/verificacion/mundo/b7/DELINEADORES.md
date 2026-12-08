# B7+: postes delineadores en curvas

Cambio: src/japon.c BuildHairpinBandsChunk() — postes blancos (0.09x0.8 m)
con banda roja superior en el exterior de curvas con r < 40 m, uno cada
~12 m de arco (extienden las bandas B3 de r<30 al resto de curvas).

Verificacion A/B (punto 9787,3697, horquilla r=6.1 m, 12 h):
- vs captura B6 pre-postes (b6_hair_dia_punto.png): 234 px nuevos
  (198 blancos de poste + 36 rojos de banda), repartidos en y[273,455]
  = varios postes a lo largo de la curva
- captura: b7_delin_ref_punto.png / b7_delin_hair_senal.png

NOTA de diagnostico: RLSW (renderer software) ignora el color de material
en modelos GLB (DrawModelEx/material DIFFUSE color) — probado con tinte
rojo puro en arboles: 0 px de diferencia. El tinte ambiental de arboles
existe para la build de escritorio (GL) pero es no-op en el sandbox; la
variacion de canopia por matiz se descarto por no verificable aqui.

## Marcas de derrapaje (skid marks)

Quads oscuros (54,52,50) en la aproximacion a curvas cerradas (curvatura calculada
ADELANTE, ja=i+8 ventana +-4, r<25 m), dos trazos siguiendo la trazada hacia el
exterior (lats h-0.85/h-1.15 y h-1.25/h-1.55), intermitentes cada ~16 m de arco,
y = JapHeightRaw + JPN_RIBBON_LIFT + 0.02 (bajo las bandas B3 a +0.06).
En BuildHairpinBandsChunk (src/japon.c), el gate r>30 se movio despues del bloque.

A/B numérico (camara 'senal' en RP 1810 (9824.3, 3646.7) mirando al apex i=1821, 12h):

| Binario            | px diff>8 | px oscurecidos | color medio marcas |
|--------------------|-----------|----------------|--------------------|
| nuevo (con marcas) | 1790      | 1685           | (54,52,50)         |
| ref (sin marcas)   | -         | -              | -                  |

Capturas: skid_apex_nuevo.png / skid_apex_ref.png
Nota: el chunk con la aproximacion (64,3) solo se hornea si la camara esta ANTES
de la curva (chunk bake limitado al set lod0 del frame).

## Trafico aparcado visible de noche (M7xB5)

Los coches inactivos por hora (i >= actN) ya no desaparecen: quedan aparcados
en el borde de la calzada (lane 3.1, spd 0, sin faros ni cono de luz, sin
colision, luces de posicion traseras como el resto). Al reactivarse por hora
recuperan lane 1.9 y spd base. En JaponTrafficTick (src/japon.c); el bucle de
dibujo ahora recorre JPN_TRAFFIC_N.

Verificacion numerica (probe /tmp/b7_park_probe): activos/aparcados por hora =
14/0 (12h), 5/9 (22h), 5/9 (3h). A/B visual con harness dedicado (historial
12h->22h, camara fija sobre un aparcado a ~18 m): 96735 px diff>8, 95627 px
oscurecidos (fila de coches aparcados en la carretera del pueblo de noche).
Capturas: aparcados_noche_nuevo.png / aparcados_noche_ref.png
Nota: captura_japon no llama a JaponTrafficTick -> para A/B de aparcados hace
falta un harness con ticks (el aparcado solo se aplica al tick).

## Pasos de cebra interiores en nucleos urbanos (M10 ampliado)

M10 ya coloca cebras solo en los BORDES de los nucleos (s0+8 / s1-8, kind 6).
Nuevo: 6 franjas blancas (232,230,224) cruzando la calzada cada ~160 m de arco
DENTRO del nucleo (0.45 m franja / 0.45 m hueco, y = LIFT+0.045), en
BuildHairpinBandsChunk (se hornea por chunk). La frontera de 160 m detectada en i
cae en el segmento (i-1 -> i). Doble winding (RLSW cullea segun el lado de
aproximacion; un solo winding daba 0 px desde esta camara).

A/B numerico (binario HEAD sin cebra vs nuevo, camara 'senal', 12h):
- cebra s=160 (4920.0, 9501.7): 954 px aclarados, color medio (232,230,224) exacto
- cebra s=960 (5050.1, 8798.7): 11844 px aclarados (varias cebras en el eje de la via)
Capturas: cebra1_nuevo.png / cebra1_ref.png / cebra2_nuevo.png
Nota: JaponRoutePoint devuelve (x, altura, z) — .y NO es la z mundial (s_routeP
interna si usa .y como z).

## Flechas pintadas en los carriles de llegada a horquillas

En la aproximacion a curvas cerradas (misma curvatura adelantada ja=i+8,
r < 25 m), una flecha blanca (240,238,232) cada ~48 m de arco POR SENTIDO:
asta (0.20x0.90 m) + punta triangular (0.60x0.45 m), orientada segun la
direccion de marcha de cada sentido (offset lateral 1.9*laneScale como
TrafficSample), y = LIFT+0.05. Doble winding. En BuildHairpinBandsChunk,
dentro del scope de la curvatura adelantada.

A/B numerico (binario HEAD sin flechas vs nuevo, camara 'senal', 12h):
- vista lejana (RP 1810): 15 px aclarados (flecha a ~40 m), color exacto
- vista cercana (RP 1806, flecha en el punto objetivo): 554 px aclarados
  (dos flechas, una por sentido), bbox y[310,427] x[237,688]
Captura: flechas_apex_nuevo.png

## Cartel de cumbre en el punto mas alto de la ruta

Nuevo kind 6 de senal vertical: panel azul (36,70,150) con montanas, tile
x[132,252] x y[226,254] del atlas signs.png (zona libre), poste 1.45 m,
panel 1.90x0.56 m a 2.05-2.61 m. Colocado por BuildSigns en el argmax de
JapHeightRaw a lo largo de la ruta (cota ~1500 m, i=3488). Tile generado por
tools/paint_signs_b7.py (regenera ceda/v50/v60 + cumbre).

A/B numerico (binario HEAD sin cartel vs nuevo, camara 'senal 10939.2 4699.0',
12h): 1087 px diff>8, 667 px de panel azul (color medio (56,87,159)),
bbox y[292,376] x[396,725].
Captura: cumbre_nuevo.png

## Postes electricos rurales (madera con cruceta)

Cada ~90 m de arco, fuera de nucleos urbanos, en el lado SIN muro/guardarrail
(s_routeWall bits: 1 = side -1, 2 = side +1; se omiten tramos con ambos lados).
Poste 0.18x5.2 m (96,74,58) + cruceta de 3 cajas (1.32 m) a 4.95 m. En
BuildHairpinBandsChunk (horneado por chunk).

Hallazgo: los muros de tierra B2 cubren ambos lados en gran parte del touge ->
los postes son escasos en montana y aparecen en tramos abiertos (p.ej. junto al
pueblo 2: i=6455 y i=6466, s=51396/51484). Comportamiento realista.

A/B numerico (binario HEAD sin postes vs nuevo, camara 'senal 4840.3 10740.0',
12h): 207 px diff>8, 189 px marrones color exacto (96,74,58).
Captura: poste_rural_nuevo.png

## Luces de trafico: aparcados sin luces + luz de freno

- Aparcados (B7 anterior): ahora SIN luces (se saltan en el bucle C5); la
  posicion de luz de posicion del coche aparcado era un artefacto.
  A/B (harness cap_park, camara fija sobre aparcado a 18 m, 22h): 6 px diff
  (los 2 cubos de luz de posicion del aparcado desaparecen).
- Luz de freno: coche activo con spd < base - 1.5 (decelerando en curva por
  la velocidad-ligada-a-curvatura de B5) dibuja traseras mas grandes y mas
  claras (0.19 vs 0.14, (255,66,40) vs (255,34,26)).
  Verificacion de disparo (DBG temporal, modo 'carrera', 22h): 497 eventos de
  frenada en la captura (p.ej. i=0 spd=4.4 vs base=11.0).
Captura: aparcado_sin_luces.png

## Torii rojo en la entrada de nucleos urbanos

En cada transicion rural->urbano (mismo punto medio que la ceda): 2 postes
(0.40x5.4 m) en el borde de calzada + kasagi doble (5.05/5.42 m) + nuki
(3.70 m), color bermellon (178,44,36). Las vigas se encadenan en cajas de
0.8 m a lo largo de la normal (MB_AddBox es axis-aligned). Gate con el punto
medio del segmento ANTERIOR (la frontera diagonal del radio urbano disparaba
doble con P[i-1]). En BuildHairpinBandsChunk. 1 torii en la ruta (re-entrada
al nucleo del pueblo por el sur, s=51636).

A/B numerico (binario HEAD sin torii vs nuevo, camara 'senal 4834.9 10597.5',
12h, puerta en el punto de mira): 65116 px diff>8, 64871 px bermellon con
color medio exacto (178.0, 43.9, 35.9).
Captura: torii_entrada_nuevo.png

## Campos de arroz junto a la via (tramos rurales llanos)

Cada ~110 m de arco, fuera de nucleos urbanos, lado sin muro (wboth != 3):
parcela 7x5 m de dique verde (96,122,80) con interior inundado 5.8x4.2 m
(66,92,104), y = terreno + LIFT + 0.06/0.07. Gate de pendiente: skip si
max-min de altura en las 4 esquinas > 0.7 m. En BuildHairpinBandsChunk.

A/B numerico (binario HEAD sin arrozales vs nuevo, camara 'punto 4840.3
10740.0', 12h): 6993 px diff>8 = 3274 px de agua (color exacto (66,92,104))
+ 1953 px de dique (96,122,80).
Captura: arrozales_nuevo.png

## Descartado: paso a nivel y estacion ferroviario

Reconocimiento numerico (brute force, 3882 pts de rails.bin vs ruta):
- El punto de la ruta mas cercano a CUALQUIER corredor ferroreo esta a
  759.2 m (x=9611.1 z=12277.3); el inicio de ruta, a 3338 m.
- rails.bin solo define corredores con VALLAS (BuildSecRailsChunk dibuja
  vallas con s_wallTex); no existen railes/traviesas dibujados en el juego.
Conclusion: un paso a nivel (linea de detencion + cruceta) y una estacion
decorativa (andem + marquesina + via) no son viables: el jugador jamas
vera ninguno de los dos. Codigo de sonda revertido; no se toca el juego.

## Siguiente objetivo
nota: el pipeline de captura PLATFORM_MEMORY intercambia R<->B en el PNG
(confirmado con el torii bermellon guardado como (36,44,178) y el agua de
arroz como (104,92,66)); los colores EN JUEGO son los especificados. Para
verificar por color en capturas hay que buscar el color permutado.

## Parches de asfalto reparado (alquitran)

Cada ~23 m de arco, 37.5% de presence por hash determinista (seeds de
s_routeS), quad de alquitran oscuro (60,58,55) sobre la calzada: half
longitudinal 0.9..1.95 m, half lateral 0.45..0.8 m, offset lateral
determinista en (-h+1.2, h-1.2), y = terreno + LIFT + 0.03 (bajo cebra y
flechas). Doble winding. En BuildHairpinBandsChunk.

A/B numerico (binario HEAD sin parches vs nuevo, 12h):
- punto 4840.3 10740.0: 265 px diff>8, TODOS color parche permutado
  (55,58,60) exacto, 0 px de otros cambios.
- carrera: 940+154+4 px, town: 48, town2: 9, touge: 0. Total 1420 px,
  100% color parche (sin efectos secundarios).
Capturas: parches_asfalto_nuevo.png / parches_asfalto_ref.png

## Oclusion ambient horneada (terreno bajo edificios y arboles)

El mundo es opaco con shader cutout (sin blending), asi que la AO se hornea
en los COLORES DE VERTICE del terreno (BuildChunk):
- Edificios: GroundAO(x,z) — distancia 2D al poligono del edificio (reject
  por bbox precalculada en BldDef.cx/cz/rad), falloff lineal 4.5 m, factor
  min 0.60 dentro; se aplica en los 3 LOD (el campo es continuo).
- Arboles (solo lod0): Trees3DPositions() — refactor determinista de
  BuildTrees3D (rejilla 32 m + jitter hash + Tree3DCandidate) compartido
  con el instancing; radio 3.0 m, factor min 0.70.

A/B numerico (binario HEAD 9c35248 sin AO vs nuevo, 12h):
- carrera0 (bosque del inicio): 22329 px diff>8, 100% oscurecidos, media
  (8.5,18.2,15.5) — AO de arboles.
- senal 4834.9 10597.5 (pueblo): 76 px oscurecidos — anillo AO en bases de
  edificios.
- touge: 19 px, carrera1/2: 55/78 px. town/town2 vistas lejanas: 0.
Capturas: ao_bosque_{nuevo,ref}.png, ao_pueblo_{nuevo,ref}.png

### AO de arbustos/rocas near-field (extension)

Bushes3DPositions(): mismo refactor determinista para BuildBushes3D
(rejilla 16 m + jitter hash + Bush3DCandidate) compartido con el AO del
terreno: radio 3.5 m, factor min 0.70, lod0.

A/B (binario HEAD 6f5715f sin AO de arbustos vs nuevo, 12h):
- punto 5369.7 11423.5 (arbusto): 1566 px diff>8, 100% oscurecidos, media
  (3.6,10.6,6.2).
- touge/carrera: sin cambio medible (los 20 arbustos de la vista touge
  caen fuera del encuadre o a >3.5 m de un vertice visible).
Capturas: ao_arbusto_{nuevo,ref}.png

## Cartel circular azul "40" (velocidad aconsejada) antes de horquillas

Objetivo B7: senalizacion de velocidad aconsejada en los apexes de las
curvas mas cerradas, al estilo touge japones.

Implementacion:
- Tile nuevo en assets/mundo_japon/signs.png: x[140,164] x y[0,24],
  circulo azul (36,70,150) d=24 centrado en (152,12) con borde blanco
  width=2 + "40" blanco 7-segmentos (W=2, h=10, x0=cx-7, step=int(h*0.7)=7;
  primer intento con step=h tocaba los digitos). Verificado por perfil de
  filas numpy en el atlas. Repintado al final de tools/paint_signs_b7.py.
- BuildSignsChunk: branch kind==7 (poste 1.20 m + cara 0.36 m con
  u[0.546875,0.640625] v[0.09375,0.0], convencion del tile cumbre
  v0=imagen-bottom > v1=imagen-top; cara trasera 0.005).
- BuildSigns: emision ANTES de free(turn). Umbral calibrado por DBG_T:
  el estimador de curvatura con ventana +/-4 vertices suaviza, maximo
  real 0.0302; el 1/30 inicial nunca disparaba -> 1/60. Maximo local
  (vs i-1/i+1) + espaciado minimo 150 m de arco. 6 senales emitidas
  (i=1819 x=9798.3 z=3707.2; i=2082, 2116, 2169, 2309, 2348).

A/B (captura 'senal 9798.3 3707.2', nuevo vs ref HEAD 9c35248):
- 748 px diff>8: 115 px azul permutado (150,70,36) [el capturador
  PLATFORM_MEMORY intercambia R<->B, ver nota arriba], 96 px blancos
  (245,245,245) borde/digitos, 288 px poste (235,206,135), ~6 px
  residuales de AO (el ref es anterior a la AO horneada).
- Orientacion de digitos verificada por correlacion numpy del patron
  blanco interior contra el tile del atlas: correcto 78/144 vs invertido
  180 grados 56/144.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.
Capturas: v40_horquilla_{nuevo,ref}.png

## AO horneada bajo rocas de talud (B2)

Las rocas near-field (M9, GLB) ya oscurecian el terreno via
Bushes3DPositions, pero las rocas B2 horneadas en el chunk con
EmitRock no. Nueva RocksAOPositions(x0,z0) (japon.c ~5472): replica la
seleccion determinista de EmitRock (hash i*2+side+7919, r0<=0.42,
offset lateral 4.5+r1*7 m, gate corte gy-ry>0.8 o pendiente>=0.40,
budget 28/chunk) y alimenta el bucle AO de BuildChunk (lod0): radio
2.8 m, factor 0.30 (base de roca hasta ~2 m con sc maximo 3.25).

A/B (captura 'punto 11196.9 4412.5', nuevo vs ref HEAD fcaa5c1):
- 232 px diff>8, 100% oscurecidos, 0 aclarados, media delta RGB
  (5.5,9.2,8.7).
- Vistas estandar (touge, town, town2, carrera0/1/2 x3 vistas):
  0 px en 15 de 18, max 1 px. Sin regresiones.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.
Capturas: ao_roca_{nuevo,ref}.png

## Charcos horneados en el asfalto con lluvia (M12 extension)

Objetivo B7+: los chunks ya se invalidaban al cambiar el cubo de lluvia
(JaponSetRain, cubo = nivel*4) pero ninguna geometria dependia de el.
Nuevo bloque en BuildHairpinBandsChunk (japon.c ~4754, tras los parches):
con cubo >= 2 (lluvia >= 0.50), un charco cada ~13 m de arco con 25% de
presencia por hash (hp&3)==1; dos quads cruzados (principal + lóbulo)
azulados oscuros (36-45, +4, +12 por hash; el agua refleja el cielo,
no el alquitran), half longitudinal 0.8-2.3 m, half lateral 0.5-1.7 m,
offset lateral determinista dentro de ±(h-1.4), y = LIFT+0.055 (sobre
flechas 0.05, bajo bandas B3 0.06), doble winding.

A/B (modo 'senal 4965.5 9810.1', camara 8 m antes de un charco, lluvia
0.7, nuevo vs ref HEAD f0d3a42):
- 11445 px nuevos de la familia charco almacenada (44-61, 36-53, 32-49)
  en un blob compacto (x 347-779, y 296-493). Total charco: 12233 vs 797.
- Lluvia 0.3 (cubo 1, sin charcos): familia 811 vs ref 807 (nada).
- Seco (lluvia 0): 0 px diff>8. Sin efectos secundarios.
NOTA de verificacion: con lluvia activa las particulas de lluvia tienen
posiciones no deterministas entre ejecuciones (hilos de 1-3 px por todo
el cuadro, ~21k px diff>8 que erosion no elimina del todo); medir solo
por familia de color compacta, no por diff bruto.
Capturas: charco_{nuevo,ref}.png

## Reflectantes ambar en el guardarraya (noche/lluvia)

Objetivo B7+ (legibilidad nocturna): RailsReflectDraw (japon.c, junto a
StudsDraw) dibuja cada ~24 m de arco, en ambos lados con bit de muro en
s_routeWall, un cubo ambar (255,150,60) de 0.10 m + halo (190,110,40)
de 0.20 m a y suelo+0.62 (centro de la banda del guardarraya 0.40-0.85),
cull 250 m, gate onF = nightF (o 0.55 si lluvia > 0.55 y de dia),
umbral 0.35. Se llama tras StudsDraw en el pase nocturno.

A/B (touge noche hora 22, nuevo vs ref HEAD d62cffd):
- 64 px diff>8 = 11 reflectantes individuales (cubos + halo) a lo largo
  del guardarraya; color almacenado exacto (40,110,190) = halo real
  (190,110,40).
- Dia seco (hora 12, lluvia 0): 0 px diff>8. Sin efectos secundarios.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.
Capturas: refl_guarda_{noche,ref}.png

## Rodadas pulidas por el trafico en el asfalto

Objetivo B7+: en BuildRibbonChunk, sobre cada segmento del ribbon se
hornean 4 franjas (dos por sentido) de half/2-0.8 a half/2+0.8 m del
eje (1.6 m de ancho), color = RibbonTint del punto x0.88
(12% mas oscuro: asfalto pulido por las ruedas), y = LIFT+0.015 (bajo
las marcas de derrapaje 0.02), mismo mapeo metrico u/v del ribbon
(u = 0.5 + lat/(2*ROAD_HALF), v = s/10), doble winding.

A/B (touge y town, hora 12, seco, nuevo vs ref HEAD dbccf47):
- touge: 9673 px diff>8, 9022 oscurecidos, media delta RGB (15.8,16.4,16.4).
- town: 4240 px diff>8, 3522 oscurecidos (hormigon urbano tambien).
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.
Capturas: rodadas_{nuevo,ref}.png

## AO horneada bajo el mobiliario urbano

Objetivo B7+ (serie AO): en BuildChunk (lod0) se itera s_furn directamente
(colocacion 100% determinista en FurnitureBuild) con radio por kind:
tienda 3.0 m, marquesina 2.5 m, farola 1.2 m, basura/aviso 0.8 m;
factor 0.30.

A/B (town y touge, hora 12, seco, nuevo vs ref HEAD c6f3092):
- town: 106 px diff>8, 100% oscurecidos (farolas/tiendas/bancos grounding).
- touge: 0 px (el mobiliario solo existe en nucleos urbanos).
NOTA: el ref anterior (dbccf47) no tenia las rodadas y el primer diff
mezclaba ambas features (4346 px); refrescado el ref se aísla 106 px.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.

## Reflectantes rojos en los postes delineadores (noche/lluvia)

Objetivo B7+: DelinReflectDraw (junto a RailsReflectDraw) replica la
seleccion exacta del horneado de los postes delineadores (r<40 con
cuerda P[i-2]..P[i+2], lado exterior por signo de dn, frontera de
12 m) y dibuja de noche/lluvia un cubo rojo (255,70,55) de 0.07 m +
halo (170,50,40) de 0.16 m a y suelo+LIFT+0.71 (la banda roja del
poste), cull 250 m, umbral onF 0.35.

A/B (modo horquilla, noche hora 22, nuevo vs ref HEAD 05ceb7d):
- 171 px diff>8 con color almacenado exacto (40,50,170) = halo real
  (170,50,40); los reflectantes siguen la curva de delineadores.
- Dia seco (touge): 0 px diff>8. La vista touge no encuadra delineadores
  (0 px): por eso el A/B se hace en horquilla.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.
Capturas: refl_delin_{noche,ref}.png

## DESCARTADO: AO de edificios sobre el ribbon (canon urbano)

Probado multiplicar RibbonTint por GroundAO(x,z): 0 px diff>8 en town y
touge. Las calles quedan a >4.5 m de cualquier fachada (el falloff de la
AO de edificios no las alcanza). Revertido: codigo sin efecto visible.

## DECISION SIN VEREDICTO: tinte retroreflectivo de las placas de senal

En el dibujado de s_signsC se mezcla el ambient hacia un gris claro
(215,214,210) al 55% con nightF>0.35: las placas retroreflectivas
devuelven la luz de los faros y no siguen el ambient nocturno.

Hallazgo de verificacion: en RLSW el A/B da 0 px porque el shader del
sandbox NO multiplica por el color difuso del material (la placa sale a
color de textura completo de noche en ref y nuevo: 119 px azul exacto
(150,70,36) en ambos). El tinte actuara en el GL real del admin.
DECISION SIN VEREDICTO: se mantiene (coherente con el suelo 120 del
mesh de bandas); reversible en una linea.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.

## Pedrizas (abanicos de derrubios) en pendientes altas

Objetivo B7+ (resto B2, romper la montana redonda): en GroundColorH,
parches de gris claro (156,150,144) donde coinciden ruido de baja
frecuencia (GNoise2 0.021, umbral 0.62/0.12) y pendiente (0.52/0.20),
apagado en nucleos urbanos. Primer calibrado (0.45/0.15 + pendiente
0.42) cubria media ladera (201k px): recalibrado.

A/B (senal 11072.7 4467.7 y senal 11196.9 4412.5, hora 12, nuevo vs
ref HEAD 3769a69):
- ladera empinada 1: 136k px aclarados sutiles (media delta 8.7,14.6,14.5)
  con cobertura ~100% de la cara (cara entera cualifica como pedriza).
- ladera 2: 5226 px (1%) en parches dispersos, estructura de abanicos.
- town: 0 px (apagado urbano funciona).
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.
Capturas: pedriza_nuevo.png, pedriza_ref.png, pedriza2_nuevo.png

## Luces del trafico bajo lluvia diurna (C5 x M12)

Objetivo B7+ (coherencia con farolas M10xM12): el gate del bloque C5
pasa de nightF > 0.35 a nightF > 0.35 || s_rainLevel > 0.55. Con
lluvia >= 0.55 de dia los NPC encienden posicion/freno/cruce.

Verificacion: trazo temporal del gate con DBG (eliminado): lluvia 0.7
hora 12 -> on=1; seco hora 12 -> on=0 (sin cambio nocturno). El A/B por
familia de color requiere un coche NPC en cuadro (16 coches en 52 km:
ninguno en las vistas town/town2/touge probadas); el bloque es el mismo
codigo C5 ya verificado de noche en sesiones previas.
Verificacion: build.sh 0 warnings, japon_test + phys_test TODO OK,
smoke 25s exit 124.

## C2xM12: la lluvia tambien modera la marcha del rival (4523d06)

Cambio: en `RivalTick` (src/japon.c:1998), tras fijar `vTarget` por curva/sondas
y antes del rubber-banding, se aplica el mismo factor de prudencia del trafico
(patron de `JaponTrafficTick` src/japon.c:1421):

    vTarget *= 1.0f - 0.22f * JaponRainLevel();

Colocacion elegida: ANTES del rubber-banding, para que la prudencia sea la base
y el rubber-banding (x1.25 / x0.90) siga actuando encima en los duelos.

Verificacion numerica: nuevo check en tools/japon_test.c (al final, tras los
checks C2/C4/J3 que dependen del estado natural de los rivales):

    rival: la lluvia modera la marcha (C2xM12)
    -> velocidad 4.8 s desde parado: seco 16.7 m/s vs lluvia 12.9 m/s (3 rivales)

Diseno del check: en ambos pases se teletransporta a los 3 rivales a la misma
parrilla fija (s=900+12*i, `JaponRivalTeleport` resetea velocidad via
`RivalRespawn`) y se ticka 300x0.016 s; la posicion del oyente (rubber-band) es
identica en los dos pases, asi que la unica diferencia es la lluvia. Metrica:
mediana de velocidad final. Primera version del check (colocado antes del bloque
C2) lo rompia: al dejar los rivales en s=900, "rivales avanzan con fisica (C2)"
media 0.9 m en 2 s; reubicado al final, ese check da 17.3 m en 2 s y TODO OK.

Estado: build.sh 0 warnings, japon_test TODO OK (0 fallos), phys_test TODO OK,
smoke 25 s exit 124.

## C5xM12: luces del trafico bajo lluvia diurna — A/B por pixel (b287a31+)

El gate `nightF > 0.35f || s_rainLevel > 0.55f` (src/japon.c, bloque C5) estaba
verificado solo por trazo. Ahora hay evidencia por pixel con un coche NPC real
en cuadro, gracias al modo nuevo `trafico` de tools/captura_japon.c (camara
40 m detras del coche 0 del trafico, apuntando 10 m por delante: los warm
frames de Shot avanzan la sim y el coche llega al punto de mira).

A/B (mismo encuadre, layout determinista del trafico):
- lluvia 0.7 hora 12 (build/tluvia_trafico.png): 6 px de color EXACTO de piloto
  de posicion almacenado (26,34,255) = rojo real (255,34,26), en 2 blobs
  (x=471 y x=490, y=281-282) separados 19 px = dos pilotos traseros.
- seco hora 12 (build/tseco_trafico.png): 0 px de esa familia; en los mismos
  pixeles la carcasa apagada ((28,26,26) y (70,70,71)).
- El run rojo largo de y=279 (R=228) es identico en ambas capturas: objeto
  estatico (barrera), no luz. Los blancos brillantes (309/310 px) aparecen en
  ambas: brillos del asfalto mojado, no faros.
- Limitacion: los faros delanteros no quedan aislados por familia (el blanco
  coincide con reflejos mojados); la evidencia de encendido son los pilotos
  traseros rojos, misma senal C5.

## B7: reflejo calido de farolas en los charcos (PuddleGlowDraw)

Nuevo pase dinamico `PuddleGlowDraw` (src/japon.c, llamado tras
`DelinReflectDraw`): replica la seleccion de charcos del horneado (cubo de
lluvia >= 2, frontera s/13, hash s*5.13 con presencia hp&3==1, off5/pa5/pb5
mismos hashes, SideNormal + RouteHalfIdx identicos) y, solo si hay una farola
(s_furn kind 0) a < 8 m del centro del charco, dibuja un quad calido
(255,200,120) con alpha 80*onF a y=LIFT+0.115 (por ENCIMA del charco de luz de
la farola, que esta a +0.10: con +0.067 el depth del pool lo ocultaba).

A/B perfectamente aislado: binario sin la llamada (mismo codigo restante) vs
nuevo, modo senal 4893.8 9427.3 (charco+farola en el pueblo), noche 22h,
lluvia 0.7, diff con erosion 3x3:
- quad principal: 1353 px, charco (46,46,42) -> calido (69,94,108) = real
  (108,94,69)
- lobulo: 564 px, (49,65,58) -> (71,107,119) = real (119,107,71)
- total ~1917 px de brillo calido solo sobre los dos quads del charco
- seco noche (sin charcos): la zona queda (41,86,88), sin parche calido
- los blobs negativos restantes (franjas en x~150, x~930) son no-determinismo
  de particulas de lluvia, ya documentado

DBG_PGLOW temporal (trazo de posicion de cada glow) usado para localizar el
par charco+farola; eliminado antes del commit. Capturas:
charco_glow_noche.png (con), charco_glow_sin.png (sin), charco_glow_seco.png
(seco). Estado: build 0 warnings, japon_test TODO OK, phys_test TODO OK,
smoke 124.

## B7: DESCARTADO AO de terreno bajo los postes delineadores

Probado `DelinAOPositions` (replica exacta de la seleccion del horneado:
r<40, frontera 12 m, lado exterior, off=h+0.55) con AO de radio 0.7 m y
factor 0.25 en BuildChunk lod0. A/B (horquilla 22h lluvia 0.7, excluyendo el
ruido de particulas medido con dos runs del mismo binario): 5206 px estables
con delta -(44,37,35), pero la distribucion espacial son FRANJAS verticales
de 3-10 x 50-116 px (triangulos oscurecidos de la malla de terreno): la
separacion de vertices del terreno (~1-2 m) no puede representar un AO de
0.7 m, y en los taludos de corte los triangulos se alargan en pantalla
(artefacto visible, no sombra suave). Revertido con git checkout; mismo
criterio que el descarte de AO de edificios sobre el ribbon (e8e0ced).

## B7 (M12): spray de agua tras los coches NPC con lluvia (SprayDraw)

Nuevo pase `SprayDraw` (llamado tras `PuddleGlowDraw`): con lluvia >= 0.45,
dibuja 2 cubos translucidos gris-neutro (208,214,220, alpha 22+56*k) tras el
eje trasero de cada coche del trafico (no aparcado, spd > 6) y de cada rival
(absVel > 6), a 2.4 m detras y y+0.30; cull 120 m. Hace legible la marcha NPC
bajo tormenta (rooster tails), presupuesto 2 cubos por coche.

Verificacion:
- Trazo DBG (eliminado antes del commit): lluvia 0.7 hora 12 -> 91 draws en la
  vista trafico; seco -> 0 draws. Gate correcto.
- A/B por pixel NO concluyente: el ruido de particulas de lluvia entre
  binarios es ~19k px en la vista trafico diurna y enmascara los ~1300 px del
  spray (delta medio positivo +10 en la region del coche, coherente pero no
  aislable). Misma limitacion que la documentada para los charcos (d62cffd).
- Captura: docs/verificacion/mundo/b7/spray_trafico.png (lluvia 0.7 hora 12).

Estado: build 0 warnings, japon_test TODO OK (0 fallos), phys_test TODO OK,
smoke 124.

## B7 (M12): agua en las cunetas con lluvia (BuildEarthworksChunk)

Tira de agua azulada oscura (34,40,52) horneada sobre el fondo de la cuneta
(offset h+0.18..h+0.62, y = via+0.09 / terreno+0.11, mismo winding doble que
la cuneta) cuando el cubo de lluvia es >= 2; los chunks ya se invalidan al
cambiar de cubo. Completa la familia "agua con lluvia" (charcos d62cffd).

Verificacion:
- Trazo DBG (eliminado): lluvia 0.7 -> 150 quads de agua horneados en la
  vista muro; seco -> 0. Gate correcto.
- A/B por pixel no aislable: el color final va modulado por la textura del
  atlas (el charco de la cuneta (58,55,50) se renderiza (42,41,41)) y el look
  mojado global + las particulas (51k px diff) enmascaran la tira. Misma
  limitacion documentada en spray y charcos; el tinte exacto actuara en GL
  real del admin.
- Captura: docs/verificacion/mundo/b7/cuneta_agua.png (muroA, noche 22h,
  lluvia 0.7).

Estado: build 0 warnings, japon_test TODO OK (0 fallos), phys_test TODO OK,
smoke 124.

## B7 (M12): filmo de agua en las rodadas bajo lluvia (BuildRibbonChunk)

Con cubo de lluvia >= 2, el color de las 4 franjas de rodada (tras el x0.88
del pulido) se mezcla un 22% hacia gris-cielo (152,158,168): la rodada
pulida lleva filmo de agua y refleja el cielo cubierto, leyendo mas CLARA
que el asfalto mojado (como en mojado real, invierte el contraste del seco).
Los chunks se rebakean al cambiar de cubo, igual que los charcos.

A/B (ref a53157c sin filmo, misma vista touge, lluvia 0.7):
- DIA hora 12: 23780 px diff>18 (15071 diff>40), delta medio (+9.8,+6.8,+8.2)
  = rodadas aclaradas de forma extensa.
- NOCHE 22h: 153 px diff>18, delta (+32,+27,+24) concentrado en franjas
  cortas: sutil, coherente (el cielo nocturno refleja poco).
Estado: build 0 warnings, japon_test TODO OK, phys_test TODO OK, smoke 124.

## CORRECCION: DESCARTADO el filmo de agua en rodadas (revierte c82efba)

La medida del commit c82efba estaba contaminada: el "23780 px diff>18" de dia
era RUIDO de particulas, no senal. Con control limpio (mismo binario sin
filmo, dos runs a 12h/lluvia 0.7/touge) el suelo de ruido es 23269 px, y
con-vs-sin-filmo da 22624 px: la senal del filmo es INDISTINGUIBLE del ruido
de particulas en las vistas diurnas. De noche (22h) la senal era real pero
marginal (153 px, delta +32). Mismo criterio que los descartes e8e0ced y
05b2d8c: japon.c vuelve al estado c82efba^; el filmo queda como prueba
documentada y revertida.

## B7: barrido de regresion visual al cierre (HEAD 10db2c4)

Capturas estandar en SECO (deterministas) con binario HEAD vs ref HEAD:
- touge 12h: 0 px distintos
- town 22h: 0 px distintos
- horquilla 22h: 0 px distintos
- town2 22h: 3 px distintos (diff max 99) = fase de semaforo (SignalDraw usa
  GetTime de pared); no-determinismo benigno conocido
La sesion de B7+ no altero ninguna vista estandar en seco.

## B7: desgaste asimetrico de las rodadas en curva (BuildRibbonChunk)

En curvas (r < 60 m, misma cuerda/segunda diferencia que los delineadores),
la franja de rodada del carril INTERIOR lleva un factor extra x0.94 (total
x0.827 vs x0.88 del pulido base): el carril interior pisa la trazada corta y
se desgasta mas; en recta ambas franjas quedan identicas al pulido base.

A/B en SECO (determinista, sin ruido de particulas):
- horquilla 12h: 6082 px oscurecidos, delta medio -(4.5,4.5,4.7) = el 6%
  esperado sobre el tinte, en franjas alargadas siguiendo la rodada interior
  de la horquilla (blob principal 53x98 px + continuacion 200x69 px).
- touge 12h: 279 px oscurecidos (solo los tramos de curva visibles), mismo
  delta; las rectas sin cambio.
Estado: build 0 warnings, japon_test TODO OK, phys_test TODO OK, smoke 124.
Captura: rodada_interior.png.

## DESCARTADO: reflectantes de chevrones de horquilla de noche (ChevReflectDraw)

Objetivo: completar la familia reflectante nocturna (studs -> RailsReflect ->
DelinReflect -> chevrones) con emisivos/reflectantes sobre los paneles de
chevron de las horquillas.

Implementacion probada (patron de los pases nocturnos: gate onF con nightF,
lluvia 0.55, umbral 0.35; cull 250 m; nucleo (255,214,80) + halo (214,170,60)
como DrawCube a y+1.48, 0.16x0.60x0.05) y medida A/B nocturna determinista
(horquilla 22h seco, nuevo vs ref 145b4f0 sin el pase):

- El ref YA tiene 784 px de la familia del nucleo (tol 60): los paneles de
  chevron ya brillan de noche porque el dibujado del modelo aplica un minimo
  de brillo 130 al material (src/japon.c:6929-6931).
- El pase nuevo anade solo ~106 px netos y el diff total es 309 px con SIGNO
  MIXTO: unas bandas ganan calido (+55,+91 / +85,+130 en G/B) y otras PIERDEN
  brillo (-23,-26) porque los cubos pequenos ocultan parcialmente las placas
  ya emisivas (z-fighting/oclusion a distancia subpixel).

Veredicto: REDUNDANTE con el clamp de brillo nocturno existente; el coste
visual (oclusion parcial de las placas) supera la ganancia. Revertido a
145b4f0 con `git checkout 145b4f0 -- src/japon.c` antes de commitear. La
familia reflectante nocturna queda cerrada en studs/rails/delin, que si
aportan geometria o color que el horneado no cubre.

## B7 (M12): A/B con suelo de ruido del spray NPC (cierra el hueco de a53157c)

El spray se habia verificado solo por trazo (91 draws con lluvia, 0 en seco).
A/B nocturno binario-contra-binario (binario sin la llamada a SprayDraw vs
HEAD, vista trafico 22h):

- lluvia 0.7: con-vs-sin 27431 px diff>18 vs suelo de ruido del MISMO binario
  28999 px -> senal indistinguible (las particulas saturan la vista).
- lluvia 0.5 (spray sigue ON, gate >= 0.45): ruido mismo binario 20610 px vs
  con-vs-sin 28994 px = exceso de ~8400 px (+40% sobre el suelo), delta medio
  POSITIVO (+1.8,+1.1,+0.9) = el gris-neutro aclara levemente la escena
  nocturna. En la region del coche (x330-630, y280-420): 831 px vs suelo
  672 px (+24%), delta (+2.7,+2.2,+1.8).

Veredicto: senal real pero sutil, consistente con alphas 22-78 sobre escena
nocturna; se mantiene el spray tal cual. El suelo de ruido del modo trafico
con lluvia es alto incluso de noche (20k px a 0.5): para futuros A/B de
lluvia usar vistas sin particulas dominantes o trazo DBG.

Capturas de evidencia anadidas al cierre:
- spray_noche_ab.png: vista trafico 22h lluvia 0.5 (lado CON spray; el binario
  sin spray y el suelo de ruido estan en los numeros de la seccion anterior).
- chevrones_noche_ref_familia.png: horquilla 22h seco con el ref 145b4f0 (los
  784 px de la familia del nucleo ya presentes sin ningun pase nuevo).
- Validacion del ref /tmp/cap_notar refrescado a HEAD 34474bb: touge seco 12h,
  0 px distintos contra el binario del repo (listo para la proxima sesion).

## Tabla de suelos de ruido medidos (mismo binario, dos runs, diff>18)

| vista      | hora | lluvia | suelo de ruido | uso                              |
|------------|------|--------|----------------|----------------------------------|
| touge      | 12h  | 0.7    | 23269 px       | dia con tormenta (filmo)         |
| trafico    | 22h  | 0.7    | 28999 px       | noche con tormenta (spray)       |
| trafico    | 22h  | 0.5    | 20610 px       | noche lluvia moderada (spray)    |
| muroA      | 22h  | 0.7    | 19423 px       | cunetas/muros (agua de cunetas)  |
| muroB      | 22h  | 0.7    | 12749 px       | idem                             |
| touge/town/horquilla | seco | 0 | 0 px (town2: 3 px semaforo) | deterministas |

Conclusion practica: TODO A/B con lluvia >= 0.5 en RLSW necesita esta tabla o
un suelo medido en la MISMA vista/hora; el agua de cunetas a 0.7 (12-19k px de
ruido) no es aislable por pixel, como ya concluyo 3ec6a54.
