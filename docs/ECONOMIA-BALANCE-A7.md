# Balance de la economia con el multiplicador de drift (A7) — 2026-12-07 (ALFA)

Contexto: el veredicto pendiente #4 de la ENTREGA (multiplicador x1-x3 en 6 s
cambia el balance). Este documento pone numeros concretos sobre la mesa para
decidir. TODO es revertible con constantes de una linea.

## Constantes actuales (src/economy.c)
- Base de vuelta: $100 · Limpieza: $50 · Derrape: $2 por punto.
- Posicion (8 plazas): { 500, 300, 200, 150, 100, 80, 60, 40 }.
- Techo de puntos pendientes: 5000 (=> $10,000 maximos por vuelta).
- Cadena (A7): tramos separados <=1 s encadenan; multiplicador del ritmo de
  puntos = 1 + min(t,6)*2/6 (x1 a x3 en 6 s de cadena sostenida).
- Ritmo base de puntos (src/main.c, tick): driftAmount * |v_lateral| * dt.

## Tabla de ingresos por vuelta (duelo P1, vuelta limpia = $650 de referencia)

Derrape = segundos acumulados de derrape por vuelta a v_lateral typica;
mult medio de la cadena ya aplicado (cadenas de ~4 s: x1.67; sostenidas: x3).

| Escenario | v_lat | s derrape | pts | $ derrape | $ total vuelta | vs limpia |
|---|---|---|---|---|---|---|
| Limpia (referencia) | - | 0 | 0 | 0 | 650 | 1.0x |
| Drift ligero | 10 m/s | 15 | 10*15*1.5=225 | 450 | 1,100 | 1.7x |
| Drift moderado | 16 m/s | 30 | 16*30*2.5=1,200 | 2,400 | 3,050 | 4.7x |
| Drift agresivo | 25 m/s | 45 | 25*45*3=3,375 | 6,750 | 7,400 | 11.4x |
| Techo (cap) | - | - | 5,000 | 10,000 | 10,650 | 16.4x |

Coste total del tuning completo de un coche (garage.c): $15,800
(motor 8,000 + neumaticos 4,200 + frenos 3,600). Vinilos: $300-700.

## Lectura
- Con el multiplicador, una vuelta de drift moderada paga ~4.7x una vuelta de
  duelo limpia: el drift DOMINA la economia. Antes del A7 (x1 fijo) la
  moderada pagaba ~1.9x ($1,250) y la agresiva ~4.4x.
- Progresion: tuning completo en ~24 vueltas limpias vs ~5 vueltas de drift
  agresivo. Para un juego de drift esto puede ser intencional (recompensa al
  riesgo/skill), pero desincentiva el duelo limpio.

## Opciones de ajuste (una constante cada una, sin tocar logica)
1. **Dejar como esta**: el drift es la mecanica estrella del genero (Initial D);
   el cap de $10,000/vuelta ya limita el abuso.
2. **kDriftCreditsPerPoint 2.0 -> 1.0** (src/economy.c:6): la moderada baja a
   2.35x y la agresiva a 6.2x. Conservador, sin tocar el HUD.
3. **Cap de cobro por vuelta** (nueva constante en Economy_OnLapComplete,
   p.ej. min(drift, 1500)): mantiene el espectaculo del multiplicador en el
   HUD pero limita el cobro; el excedente se pierde (no se acumula).
4. **Multiplicador solo cosmico** (Economy_DriftMult no aplicado al ritmo,
   solo al display): vuelve al balance pre-A7 conservando el HUD nuevo.

RECOMENDACION INTERNA de ALFA: opcion 2 si se quiere neutralidad; opcion 1 si
el drift debe ser la via rapida de progresion. Sin veredicto, el estado actual
(opcion 1) es el que esta en la rama.
