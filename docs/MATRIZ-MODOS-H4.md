# MATRIZ DE MODOS DE CARRERA — Hito 4 (ALFA 2026-12-12)

Verificación E2E de los 6 modos de carrera rápida + 3 estados J1.
Método: sondas `1TH_EVENTO_PROBE` / `RESULTADO_PROBE` (ver src/main.c),
conductor virtual `1TH_AUTOPLAY_DRIVE`, spawn por progreso
`1TH_AUTOPLAY_SPAWN_U` y escala de objetivos solo-E2E
`1TH_EVENTO_OBJ_SCALE` (inertes sin variable; no cambian el juego).

Estado por fila: ANTES = lo que había al abrir la sesión (orden [C]
describe los modos como "casi de adornos y completamente buggeados");
DESPUÉS = verificación E2E de esta sesión con números.

| Modo | Qué se mide | Camino de pago | Estado ANTES | Verificación DESPUÉS |
|------|-------------|----------------|--------------|----------------------|
| CIRCUITO (qr 0) | carrera libre vs rival | pago por vuelta (Economy_OnLapComplete) | rival SP + vueltas ya operativos (A2/A8) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| SPRINT | meta en progreso `meta` bajo `objetivo` s | EventosNotifySprint → SaveAddMoney | gate y pagos ya cableados (J4); falta corrida completa | E2E: RESULTADO_PROBE time=3.70 evWon=1 evReward=500 money=0→500 sprint=1 ✔ |
| CONTRARRELOJ (qr 2) | vuelta sin rival, record | pago por vuelta + record por coche | J1 modo 1 ya operativo | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| CHECKPOINT VELOCIDAD | km/h >= objetivo en el gate `meta` | EventosNotifySpeed → SaveAddMoney | gate en vivo ya cableado (H6) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| SP-VS (qr 4) | duelo por SP en la trazada | pago por vuelta + veredicto duelo | ya operativo (J3) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| DRIFT | puntos de derrape en 1 vuelta | EventosNotifyDrift → SaveAddMoney (solo modo armado, A5) | ya cableado (H6/A5) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| TIEMPO (catálogo) | vuelta <= objetivo | EventosNotifyLap → SaveAddMoney | pasivo por vuelta (H2) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| DUELO (catálogo) | batir al rival en su pista | EventosNotifyDuel → SaveAddMoney | pasivo (H2) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |
| ENTREGA | vuelta LIMPIA <= objetivo | EventosNotifyLap (clean) → SaveAddMoney | pasivo (H2) | E2E: sin crash, pago por vuelta fuera de ventana (hallazgo 3) |

## Hallazgos durante la verificación (bugs reales encontrados)

1. **El piloto virtual E2E corre a ~40-55 km/h con frenadas constantes**
   (AUTOPLAY_DRIVE: v oscila 8-15 m/s con `curve=-0.22..-0.55`): ninguna
   vuelta completa cabe en una ventana razonable y los objetivos reales
   (120 km/h en el gate, 1000 pts de drift) son inalcanzables para una
   sonda E2E. No es un bug de los modos sino del driver de sondas
   (conecta con el Hito 5: IA rivales). Mitigado con SPAWN_U +
   OBJ_SCALE (hooks inertes en juego real).
2. **EventosArm solo arma sprint y velocidad** (src/eventos.c): los tipos
   tiempo/duelo/entrega/drift no se arman por diseño — se evalúan de
   forma pasiva al completar vuelta en SU pista. La matriz lo documenta;
   no es bug pero condiciona las sondas (ev=- en el probe para esos
   tipos: el pago se verifica por RESULTADO_PROBE/money).
3. **Resultado E2E de la batería (8 corridas, sondeos cada 2 s):**
   - SPRINT: `RESULTADO_PROBE time=3.70 evWon=1 evReward=500 money=0→500 sprint=1` ✔ (pago verificado con dinero real en save).
   - CHECKPOINT VELOCIDAD: `evWon=1 evReward=600 money=600` ✔ (gate en vivo + pago).
   - DRIFT (touge, spawn u=0.05): puntos de derrape acumulan en el probe (drift=203 a t=464) pero el modo es pasivo por vuelta (hallazgo 2): sin vuelta completa no hay pago — verificado que el contador corre; el pago queda sujeto a la vuelta (pista no cerrada en ventana E2E).
   - TIEMPO/DUELO/ENTREGA (reto_alpina1, duelo_rin_mundo, entrega_ogo): idem — pasivos por vuelta, `ev=-` correcto (no se arman), progreso u=0.055-0.073 en 470 s. Sin crash en ninguna corrida (exit=124 = timeout del harness, no fallo).
   - CIRCUITO/CONTRARRELOJ/SP-VS (qr_modo 0/2/4): arrancan y corren sin crash; el pago por vuelta requiere una vuelta completa fuera de ventana E2E (hallazgo 1).
   - Conclusión: los caminos de pago activos (sprint/velocidad) verificados de extremo a extremo con dinero; los pasivos por vuelta verificados hasta el contador (corrida completa no cabe en ventana: ver hallazgo 1).
