# INVESTIGACIÓN IA RIVAL — Hito 5 FASE 1 (ALFA 2026-12-12)

## 1. Qué puede usar este motor (inventario verificado hoy)

- **Centerline/ruta por pista**: `TrackSamplePoint` / centerline en
  `rival_car.c` (frame local: `CenterlineFrame` da lat/yaw del camino),
  `JaponRoutePoint(i)` / `WorldRoutePoint(i)` (rutas remuestreadas a
  <= 2 m/pt que ya usa el driver virtual E2E en main.c).
- **Rivales con identidad**: `assets/data/rivales.txt` — `ritmo`
  (0.92-0.97, multiplicador de velocidad), coche, retrato, frases
  (reto/victoria/derrota), pista. API: `RivalForTrack`,
  `RivalCarStart/Reset/Update/Get` (rival_car.c, territorio ALFA).
- **El rival REAL ya tiene** (verificado en src/rival_car.c:280-360):
  - Dirección: Stanley clásico (`atan(k*latErr/v)`, evita el tejido
    del A/B previo) + recorte hacia el interior del apex
    (`RIVAL_APEX_OFF` escalado por radio de curva — racing line).
  - Velocidad: doble lazo — reactiva (penaliza desalineación con el
    camino) acotada por la ANTICIPADA: `vAllowed =
    sqrt(vCorner² + 2·a·dApex)` con `vCorner = sqrt(aLat·rMin)`;
    límites de aceleración/frenada constantes (ya no la exponencial
    que frenaba dentro de la curva).
- **Driver virtual E2E** (main.c, hook 1TH_AUTOPLAY_DRIVE): lookahead
  30-75 pts adaptativo por velocidad, vMax por curvatura prospectiva,
  recuperación en reversa con sesgo alterno, handbrake de drift,
  reserva de nitro para gates. Datos de sonda de hoy (batería E2E
  Hito 4): velocidad 8-15 m/s con frenadas por curvatura — es un
  conductor SEGURO pero lento; útil como suelo de comportamiento.

## 2. Qué le falta para el estándar del género (FASE 2)

| Elemento del género | Referencia | Estado en el repo | Plan |
|---|---|---|---|
| Racing line (apex) | todo juego arcade (NFS/U2, GT) | YA: apex-clipping por radio de curva | conservar |
| Frenada anticipada percibible | Forza/NFS (brake markers) | YA: lazo anticipado v²+d | conservar; A/B de distancia de frenado |
| **Catch-up (goma)** | Mario Kart (rubber-band), NFS (catch-up) | NO: `playerPos` se descarta en RivalCarUpdate | nuevo: si el rival va lejos DETRÁS del jugador, +vMax progresivo (hasta +12%); si va muy delante, -vMax suave; NUNCA en la última vuelta (el resultado se gana) |
| **Errores por nivel** | Mario Kart 50/100/150cc, Wangan (rivales con ritmo) | parcial: `ritmo` escala vMax pero no añade errores | nuevo: prob. por seg de error (frenada tarde/línea ancha) escalada por (1.05 - ritmo): ritmo alto = casi sin errores; el error es una desviación temporal de latTgt + vTgt |
| Salida limpia | drag race | el rival arranca en la salida ya colocado | ya OK (RivalCarReset) |

## 3. Decisiones de diseño (para FASE 2)

1. **Catch-up justo**: el gap se mide por progreso en la ruta
   (`u` rival vs u del jugador — ya existe RaceProgressAny y el
   minimapa lo usa). Zona muerta +-40 m (que no se note en la recta
   de meta), efecto max +-12% de vMax, rampa lineal en 200 m. La
   última vuelta sin ayuda negativa (el duelo se decide conduciendo).
2. **Errores por nivel**: `errProb = 0.10 * (1.05 - ritmo)` por
   segundo (ritmo 0.92 → ~1.3% por seg; 0.97 → ~0.8%). El error dura
   0.8-1.4 s: latTgt += lateral aleatorio (1.5-3 m al exterior de la
   curva) y vTgt *= 0.85. PERCIBIBLE pero no determinista.
3. **Sin física nueva**: el rival sigue siendo cinemático (pos+speed);
   los errores son perturbaciones del objetivo, no del integrador.

## 4. Aceptación (FASE 2, medible)

- (a) este documento ✔;
- (b) carrera de duelo completa en sondas: rival en trazada con
  separación coherente por nivel (telemetría `RIVAL_DEBUG` ya
  existente + test nuevo);
- (c) A/B antes/después: vuelta del rival SIN catch-up vs CON
  catch-up cuando el jugador va delante (el rival recupera: tiempo
  de gap medible), y tasa de errores por nivel (0 para ritmo >= 1.0,
  contada en test).

## 5. Datos medidos hoy (base numérica)

- Driver virtual E2E en Mundo (prototipo): 8-15 m/s en curvas
  cerradas, ~15 m/s en media (batería Hito 4, logs EVENTO_PROBE).
- Rival base RIVAL_VMAX = 32 m/s (115 km/h) * ritmo 0.92-0.97 →
  106-112 km/h: el duelo actual es ganable pero apretado en recta.
- Vueltas completas del piloto virtual: ~320 s en Mundo (anillo
  grande) — el driver E2E no sirve para medir ritmo de rival, solo
  para sondas de reglas (por eso el A/B del rival va por unit test
  con `tools/rival_telem*` y telemetría RIVAL_DEBUG).
