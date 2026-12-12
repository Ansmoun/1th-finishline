# AUDITORÍA DE FÍSICAS — Hito 1 (drift y manejo) — ALFA 2026-12-12

Fuente: lectura completa de `src/car.c` (HEAD 753ccea) + sondas numéricas de
`tools/phys_test.c` (19/19 OK). Formato: falsedad detectada → estado →
evidencia. Base: quejas del admin en `ia-read/FEEDBACK-ADMIN-2026-12-08.md`
(A1-A4) y rounds posteriores anotadas en el propio código (2026-12-10 a
2026-12-13). El objetivo es ARCADE: que SE SIENTA bien, no simulación.

## 1. Falsedades del diseño viejo → estado actual

| # | Falsedad (estado viejo) | Fix aplicado (código actual) | Evidencia numérica |
|---|---|---|---|
| F1 | Drift como MODO con gate binaria (`betaDrift` en ventana 0.10-0.55 + acelerador): fuera de la ventana ganaba la alineación, dentro no había control | `car.c` reescrito como EQUILIBRIO CONTINUO: `driftHold` = producto de saturaciones suaves (betaIn/betaOut/slipIn/slipOut/thFactor/vxFactor/driveSide); toda transición es rampa | phys_test: "sin salto en el umbral de la gate vieja" (gas 0.49 vs 0.51, max\|dbeta\|<0.15 rad) |
| F2 | "Acelerar endereza el coche" (el empuje mataba el ángulo) | Power-over: el par de alineación se desvanece con `driftHold` (`1-0.40*driftHold`), `FyR *= 1-0.27*driftHold` y el techo de slip trasero se relaja hasta 0.55 rad con potencia | phys_test: "A1: acelerar a fondo sostiene el drift"; H1: en derrape a fondo el coche gana +12.7 m/s vs coast (17.4 vs 4.7 m/s en 1 s) |
| F3 | **El drift anula la tracción** (queja admin central) | Tracción proyectada con el ángulo de deriva (`driveProj = cos(beta)·rampa anti-trompo`): a 30-45° conserva 70-100% del empuje; el corte real solo pasa ~60° (zona de trompo) | phys_test H1: beta media 29°, lateral del eje trasero nunca a 0 (\|ay\|≥15.6 m/s²), coche acelerable en derrape |
| F4 | Assist de dirección peleaba contra el jugador (clamp simétrico a la banda `velAligned ± assistR`) | Solo se limita el EXCESO hacia el interior (csHi); el contra-volante queda LIBRE con banda extra `CAR_DRIFT_CS_EXT·slideAmt` | phys_test: "contra-volante con gas recupera el eje en ≤0.9 s" |
| F5 | Trompo inevitable (sin salvavidas) | Salvavidas SOLO pasado ~60° (`CAR_SPIN_BETA 1.05 rad`): par de alineación fuerte + techo de yawRate 3.2 rad/s; el drift a 30-45° no lo dispara | phys_test: "trompo recuperable soltando inputs" |
| F6 | Frenar no mejoraba el giro en el momento correcto (la ganancia seguía a `vx`, no a la carga) | A2: ganancia de giro ligada a la carga delantera instantánea (`frontLoadF`), washout de volante con freno eliminado | phys_test: "A2: trail-braking rota más en entrada" |
| F7 | Freno+gas abría el soltado completo en cualquier tracción (el drift nacía "de cualquier forma") | El derrape es SOLO power-over o freno de mano: bajo freno `driftHold=0`, techo de slip 0.26, alineación completa → el coche frena en línea | phys_test: "gas parcial (0.35) no sostiene el drift"; queja "no puedo frenar" cerrada en código (comentario car.c) |
| F8 | Sin diferencia AWD/RWD/FWD | A4: `driveSide = 1-driveBias` escala el soltado (RWD power-over entero, AWD a medias, FWD nada) | phys_test: "A4: RWD > AWD > FWD bajo potencia" |
| F9 | Suspensión inerte | A3: quarter-car por eje (2 DOF) + DOF de roll con transferencia real; el peralte y las crestas excitan el oscilador | phys_test: bump 10 cm → oscilación ~1.1 Hz asentada <2.5 s; cresta → el coche flota |
| F10 | Derrapes invisibles contaban puntos (slip del neumático ≠ coche de lado) | Detección por ÁNGULO DE CUERPO con histéresis (ON 20°/0.20 s, OFF 12°) | phys_test C9 + queja 2026-12-13 cerrada |
| F11 | Sin freno motor (desaceleración surrealista) | Freno motor con par creciente con RPM × relación real, pasa por reparto y círculo de fricción | comentado y activo en `CarPhysicsStep` (car.c:404-415) |

## 2. Simplificaciones vigentes (NO falsedades jugables, documentadas)

- **Componente lateral del empuje descartada**: el drive se proyecta solo en
  el eje velocidad (cos(beta)). El empuje perpendicular al vector velocidad
  se pierde; su papel real (cerrar el ángulo) lo cubre la alineación
  Pacejka + par de alineación. Coste: aceleración en derrape levemente
  subestimada. Aceptable en arcade; el H1 midió +12.7 m/s de ganancia real
  de todos modos.
- **Un solo eje de neumáticos** (no 4 ruedas): Pacejka por eje con pico
  sensible a carga y círculo de fricción. Estándar del género (Marco Monster).
- **Freno de mano = lockup trasero** (FyR fijo 0.32·carga): simplificación
  clásica; el techo de yawRate 2.4 rad/s evita el donut infinito.

## 3. Curva de tracción vs ángulo (medida, criterio c del Hito 1)

Sonda: `tools/phys_test.c` bloque "H1: traccion conservada en derrape".
Entrada de derrape: 20 m/s + freno de mano 0.5 s + volante 0.8; ventana
medida t=0.6-1.6 s a fondo.

| Condición | beta media | \|v\| final | Lectura |
|---|---|---|---|
| Derrape + gas a fondo | 29° | 17.4 m/s | acelerable, lateral vivo (ay ≥ 15.6 m/s²) |
| Mismo derrape sin gas (coast) | 29° | 4.7 m/s | el coche muere sin potencia |
| Ganancia por tracción conservada | — | **+12.7 m/s** | el drift NO es un interruptor on/off |

Referencia del diseño (driveProj): a 30° conserva ~93% del empuje, a 45°
~70%, a 60° 0% (el salvavidas de trompo toma el mando). Es la curva de un
drift arcade sano: el ángulo SE PAGA en tracción disponible, no se pierde.

## 4. Pendientes del Hito 1 (polish de feel, coordinado con Hito 2)

- Efectos de cámara al servicio del feel: FOV con velocidad, kick en
  contacto, inclinación extra en curva (parte viva en camera.c, Hito 2).
- A/B en pista real con el driver virtual (1TH_AUTOPLAY_DRIFT): hoy el
  driver se encaja en horquillas cerradas a baja velocidad (dato para el
  Hito 5, IA). El feel por telemetría in-game queda como A/B del Hito 5.

## 5. Anexo de esta sesión (Hitos 7-8, físicas del contacto)

Cambios de física del CONTACTO con muros (Hito 7b) verificados y sin
regresión en la respuesta de conducción (phys_test 19/19 sigue en verde):

- Colisión por sondas morro/centro/cola (`CarWallResolve`, car.c): la
  penetración máxima del morro baja de 0.76 m a 0.00 m (medido en la
  vía real del Mundo, tools/colision_h7_test 4/4).
- Respuesta conservadora: rebote con el MISMO factor 1.35 del esquema
  viejo (el roce a 45° a 24 m/s sale a 10.6 m/s, nunca gana energía) y
  amortiguación de yawRate *0.80 intacta.
- NUEVO: par de choque excéntrico (golpe en morro/cola gira el coche:
  dYaw = lever·jt·masa/inercia, acotado ±2.5 rad/s). Verificado
  numéricamente: roce rasante en el morro a 18 m/s → yawRate -0.16
  rad/s. La lectura en pista es que el coche "castiga" el roce con el
  morro sin trompos espurios (acotado).
- Hito 8: los impactos >6 m/s deforman la malla (0.096 ms por impacto)
  y el desgaste castiga agarre (-0.15%/punto) y frenada
  (-0.08%/punto): la penalización es continua, no binaria (ver
  tools/danio_h8_test 5/5).
