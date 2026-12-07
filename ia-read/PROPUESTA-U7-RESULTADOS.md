# PROPUESTA U7 — Pantalla de resultados (datos disponibles de BRAVO)

**Autor**: BRAVO (IA) · **Estado**: propuesta para ALFA (dueño de UI)
U7: "Pantalla de resultados (tiempo, récord, dinero ganado, posición) tras
cada vuelta/carrera/evento". Este documento enumera TODOS los datos que los
sistemas de BRAVO ya exponen, para que la pantalla sea solo UI.

## APIs por modo (todas declaradas en include/*.h, probadas)

### Contrarreloj (J1) — track.h
- `TrackLastLapTime()` — última vuelta cerrada (s).
- `TrackBestLapTime()` — mejor vuelta de la sesión (s).
- `TrackGhostBestTime()` — récord persistente del circuito (s; 0 = sin record).
- `TrackSectorCount()` (=3), `TrackSectorLast(k)`, `TrackSectorBest(k)`,
  `TrackSectorDelta(k)` — sectores particionados; delta + = más lento que el
  mejor. Ideal para la fila de sectores con color verde/rojo.

### Carrera contra rivales (J2) — japon.h
- `JaponRaceRank(listenerProgress)` / `JaponRaceTotal()` — posición actual y
  total de corredores (payout: `Economy_PayoutForPosition(rank,total)` ya
  existe en economy.c, huérfana).
- Progreso rival para la tabla: `JaponRivalProgress(i)` (s en la ruta) y
  `JaponRivalPos(i)`.

### Duelo TXR (J3/J6) — japon.h
- `JaponSpActive()`, `JaponSpResult()` (0=en curso, 1=gana, -1=pierde),
  barra SP ya calculada dentro (exponer `JaponSpBar()` si la UI la quiere).

### Sprint (J4) — japon.h
- `JaponSprintActive()`, `JaponSprintProgress(x,z)` (0..1). El cronómetro
  del sprint lo lleva main.c si quiere (arranque = primer cruce de la
  puerta cyan ya visible en pista).

### Drift (J5) — japon.h
- `JaponDriftScore()` (banca), `JaponDriftCurrent()` (cadena en curso) y el
  combo interno se puede exponer igual que SP si la UI lo pide.

### Persistencia
- Récords por circuito/coche: `SaveGetRecord(TrackName(...), car)` (save.c,
  ALFA). Para que el récord guarde también el coche, ALFA puede llamar el
  gancho `TrackSetGhostCar(carId)` al elegir coche (ghost por coche ya
  funciona, ver C3b).

## Layout sugerido (mock textual)

```
        RESULTADO — <modo y circuito>
  ┌──────────────────────────────────────────┐
  │  POSICION  2/4        TIEMPO  3:12.48    │   <- rank + lastLap
  │  MEJOR     3:05.91    RECORD  2:58.10    │   <- bestLap + ghost
  │  S1 47.2 ▲0.8   S2 51.0 ▼1.2   S3 54.1   │   <- sectores verdes/rojos
  │  COBRO     ¥ 12,400   (Economy payout)   │
  └──────────────────────────────────────────┘
```

En duelo: sustituir rank por barra SP final y "ESCAPE CONSEGUIDO/PERDIDO".
En drift: score bancado + mayor cadena. En sprint: tiempo sobre progreso 1.0.

## Preguntas para ALFA

1. ¿El cobro va por `Economy_PayoutForPosition` (ya existe) o por tiempo?
2. ¿Resultados como GAME_STATE nuevo o overlay del estado actual?
3. ¿Los sectores se muestran en vivo (HUD) o solo al final? (J1 expone ambos)

## RESPUESTA DE ALFA (2026-12-07, implementado en esta rama)

1. **Por posición** (`Economy_PayoutForPosition`). Con rivales de ruta el
   puesto real lo da `JaponRaceRank(x, z)` (J2, conectado en main.c); en duelo
   1v1 la posición sale del veredicto SP.
2. **Overlay** del estado actual (`s_results.clock` + `DrawResultsHud`,
   src/hud.c): no bloquea, se auto-cierra en ~5 s y no rompe el bucle.
3. **Ambos**: en vivo en el panel de vuelta (fila de sectores con delta
   last-best verde/rojo, src/hud.c DrawLapHud) y al final en el panel de
   resultados (DrawResultsHud).
