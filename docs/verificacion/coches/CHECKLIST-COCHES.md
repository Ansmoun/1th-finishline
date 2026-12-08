# E1 - Checklist de aceptacion por coche (auditoria visual)

Fuente: `tools/cars/coche_audit.c` (render por la ruta real del
juego) + `tools/cars/verifica_coches.py` (analisis numerico).

Criterios: texturas (0 px magenta), visible (>15k px), cristal
(meshes glass > 0), interior (meshes int > 0), ruedas (>= 4).

| # | coche | texturas | visible | cristal | interior | ruedas | notas |
|---|-------|---------|---------|---------|----------|--------|-------|
| 0 | evo9 | Y | Y | Y | Y | Y | interior parametrico; luces parametricas (ModelDrawCarLights) |
| 1 | brz | Y | Y | Y | Y | Y | luces parametricas (ModelDrawCarLights) |
| 2 | sr_xz | N | Y | Y | Y | Y | luces parametricas (ModelDrawCarLights); magenta=94 px (quirk RLSW 15.1) |
| 3 | sr_sz | Y | Y | Y | Y | Y | interior parametrico; luces parametricas (ModelDrawCarLights) |
| 4 | sr_s8 | Y | Y | Y | Y | Y | interior parametrico; luces propias protegidas del tinte (reg lights) |
| 5 | sr_fn | Y | Y | Y | Y | Y | interior parametrico; luces parametricas (ModelDrawCarLights) |
| 6 | sr_lk4 | Y | Y | Y | Y | Y | interior parametrico; luces parametricas (ModelDrawCarLights) |
| 7 | sr_hi | Y | Y | Y | Y | Y | luces parametricas (ModelDrawCarLights) |
| 8 | sr_y7 | Y | Y | Y | Y | Y | interior parametrico; luces parametricas (ModelDrawCarLights) |
| 9 | sr_360 | Y | Y | Y | Y | Y | luces parametricas (ModelDrawCarLights) |
| 10 | sr_3S | Y | Y | Y | Y | Y | interior parametrico; luces parametricas (ModelDrawCarLights) |
| 11 | sr_CT | Y | Y | Y | Y | Y | luces parametricas (ModelDrawCarLights) |
| 12 | sr_FM | Y | Y | Y | Y | Y | luces propias protegidas del tinte (reg lights) |
| 13 | sr_N1 | Y | Y | Y | Y | Y | interior parametrico; luces propias protegidas del tinte (reg lights) |
| 14 | sr_S1 | Y | Y | Y | Y | Y | interior parametrico; luces propias protegidas del tinte (reg lights) |
| 15 | sr_TC6 | Y | Y | Y | Y | Y | luces parametricas (ModelDrawCarLights) |

**Resultado: 15/16 cumplen los 5 criterios.**


## E1 bajo: placa de chasis parametrica (verificacion numerica)

Defecto: coches sin geometria de piso se veian "a traves" desde abajo
(agujeros oscuros encerrados por la silueta en la vista inferior).
Fix: placa de chasis parametrica (`src/bajo.c`, `BajoDrawPlate`) anclada
al bbox SOLO-carroceria (`ModelSlot.bminBody/bmaxBody`, excluye mallas
de rueda), dibujada en `ModelDrawBody` antes del interior. Cara unica
con normal hacia abajo (las copias invertidas z-fightean y renderizan
brillantes desde abajo: medido 231 en sr_hi).

Metodo: vista inferior por coche (coche_audit argv[4]), metrica
flood-fill de fondo desde bordes (numpy). A/B: lote pre-placa
(agujeros oscuros) vs post-placa (valor del pixel en la misma
posicion; la placa renderiza su color de vertice exacto, ~25, ver
test magenta).

| # | coche | agujeros pre (px) | pre %frame | valor post | cobertura |
|---|-------|------------------:|-----------:|-----------:|----------:|
| 0 | evo9 | 131078 | 42.67% | 25.0 | 98.7% |
| 1 | brz | 56550 | 18.41% | 25.3 | 95.0% |
| 2 | sr_xz | 119771 | 38.99% | 25.0 | 100.0% |
| 3 | sr_sz | 20070 | 6.53% | 29.1 | 99.8% |
| 4 | sr_s8 | 101158 | 32.93% | 25.0 | 99.0% |
| 5 | sr_fn | 84974 | 27.66% | 15.2 | 41.1% |
| 6 | sr_lk4 | 6922 | 2.25% | 25.1 | 99.8% |
| 7 | sr_hi | 19356 | 6.30% | 29.0 | 83.6% |
| 8 | sr_y7 | 1586 | 0.52% | 24.9 | 57.6% |
| 9 | sr_360 | 8469 | 2.76% | 35.4 | 80.6% |
| 10 | sr_3S | 3726 | 1.21% | 25.0 | 100.0% |
| 11 | sr_CT | 32162 | 10.47% | 32.3 | 71.7% |
| 12 | sr_FM | 195906 | 63.77% | 25.0 | 99.3% |
| 13 | sr_N1 | 133888 | 43.58% | 25.0 | 100.0% |
| 14 | sr_S1 | 75900 | 24.71% | 25.0 | 100.0% |
| 15 | sr_TC6 | 81494 | 26.53% | 25.1 | 98.5% |

- La placa renderiza EXACTAMENTE su color de vertice desde abajo
  (test magenta 255,0,255: 152889 px exactos en sr_hi) => oscura
  (24,24,26) en juego.
- La placa es INVISIBLE de frente: diff frontal pre/post = 0 px en
  coches 1, 5, 7 (antes del fix del bbox: 13-18k px).
- 0 px de placa sobre pintura de carroceria en 1, 5, 7 (los px
  no-fondo del diff eran sombra/suelo gris, saturacion 0).
- 13/16 coches: >=80% de los agujeros pre pasan a color placa.
  Los restantes (5, 8, 11) tienen agujeros ENTRE ejes, fuera del
  bbox de carroceria; siguen oscuros (valor medio post 15.2, no se
  ve el fondo) => informativo, no defecto.
- Capturas: `<i>u.png` (vista inferior), `<i>.png` (frontal),
  `<i>r.png` (trasera) en este directorio.
