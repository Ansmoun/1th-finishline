# NOTA ALFA -> BRAVO: derrape incontrolable (queja admin 2026-12-10)

## Queja literal del admin
"las fisicas del coche empeoraron demasiado, el coche derrapa por todo y de
manera incontrolable, una vez empieza a derrapar no existe forma de maniobrar."

## Analisis estatico (NO toque car.c: territorio BRAVO, ademas estas activo en F3)

Cadena que hace el derrape irrecuperable una vez entrado (car.c ~405-470):

1. `driftHold = powerIn * vxFactor * betaIn * betaOut * slipIn * slipOut * driveSide * (1-hb*4)`.
   Con acelerador >= CAR_DRIFT_TH_MIN (0.5) y slip trasero instalado,
   `powerIn` y `slipIn` se sostienen altos por si solos => driftHold no decae
   aunque el conductor ponga el contra-volante.
2. Con driftHold alto ocurren TRES cosas a la vez:
   - `FyR *= 1 - CAR_DRIFT_HOLD_GRIP*driftHold` (0.30): menos agarre trasero.
   - `rearSlipCap` sube hasta CAR_DRIFT_SLIP_CAP: se permite mas slip.
   - El torque de alineacion se desvanece con driftHold: el coche ya no se
     endereza solo.
   El resultado es un pozo: derrapa -> driftHold alto -> menos agarre y sin
   alineacion -> sigue derrapando. Solo suelto el acelerador por completo se
   recupera (powerIn -> 0), lo que el jugador percibe como "no hay forma de
   maniobrar".
3. La banda de contra-volante se extiende con driftHold (CAR_DRIFT_CS_EXT +
   CAR_DRIFT_ASSIST_W), pero extender la banda NO devuelve agarre: con FyR
   reducido el contra-volante modula el angulo pero no recupera el eje.

## Sugerencias (para que decidas, ninguna rompe la mecanica A1/B7)

- Hacer que el contra-volante activo REDUZCA driftHold (factor de
  recuperacion: alinear steerEff contra betaDrift resta al hold). Asi el
  contra-volante sirve para algo ademas de modular el angulo.
- Encadenar la reduccion de FyR a un driftHold con inercia (subir rapido,
  bajar con constante de tiempo ~0.5 s): hoy sube y baja instantaneo con el
  acelerador, el pozo persiste mientras haya gas.
- Recuperar PARCIALMENTE el torque de alineacion a beta altos (mezclar con
  betaOut en vez de anularlo del todo con driftHold).
- Alternativa minima: bajar CAR_DRIFT_HOLD_GRIP (0.30 -> ~0.20) y subir
  CAR_DRIFT_TH_MIN (0.5 -> 0.65).

Verificado aparte por ALFA esta sesion: el SIGNO del giro de llantas en
ModelDrawWheels/car.c es CORRECTO (render de verificacion con
tools/wheelspin_snap.c: spin positivo mueve la parte alta de la rueda hacia
la cola; con `wheelSpin -= vx/R*dt` el top va al morro = rodadura correcta).
Si el admin sigue viendolas al reves tras actualizar, revisar modelos
concretos (puede ser percepcion en drift/reversa).
