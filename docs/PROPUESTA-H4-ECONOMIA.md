# PROPUESTA H4 — Economía balanceada (curva de precios/pagos por capítulo)

Estado: **PROPUESTA pendiente de veredicto del admin** (H4 es "IA propone → HUMANO
aprueba"). Nada de esto está cambiado en código salvo que se apruebe.

## 1. Ingresos vigentes (código, src/economy.c + src/main.c)

| Fuente | Valor | Dónde |
|---|---|---|
| Vuelta base | $100 | `Economy_LapBase()` (economy.c:18) |
| Puesto 1º | $500 | `kPositionPayout` (economy.c:4) |
| Puesto 2º | $300 | idem |
| Puestos 3º-8º | 200/150/100/80/60/40 | idem (hoy inalcanzables: solo hay 2 coches en pista) |
| Vuelta limpia | $50 | `Economy_CleanBonus()` (economy.c:33) |
| Drift | $2/punto, techo 5000 pts = $10.000 | `kDriftCreditsPerPoint` (economy.c:6), `Economy_AddDrift` (economy.c:63) |
| Contrarreloj | **paga siempre puesto 1º ($500)** | main.c:187-196 (`pos = 1` si no hay rival) |
| Eventos one-shot | 1500+900+700+1800+400+400 + **sprint Mundo 500 + sprint Alpina2 500 + crono Akagi 800** = **$7.500** | assets/data/eventos.txt (los 3 ultimos añadidos en esta sesion, H2) |
| Códigos | 500+250 = **$750** | assets/data/codigos.txt |
| Bolsa de liga | **$3.000** (una vez, 4/4) | main.c:242 |
| Dinero inicial | **$0** | save.c:55/669 |

## 2. Gastos vigentes (TALLER, src/garage.c:29-52)

| Categoría | Etapa 1 | Etapa 2 | Etapa 3 | Full |
|---|---|---|---|---|
| Motor | 1200 | 3500 | 8000 | 12.700 |
| Neumáticos | 600 | 1800 | 4200 | 6.600 |
| Frenos | 500 | 1500 | 3600 | 5.600 |
| Rines (8 sets) | 350…800 | — | — | 3.990 |
| **TODO** | | | | **≈ 28.890** |

## 3. La curva tal como se juega hoy

- Prólogo (1 vuelta, sin rival): ~$650 (500+100+50). Sin dinero inicial no hay
  compra posible antes de la primera vuelta: correcto.
- Cap2 pide **$2.500** acumulados: ~4 vueltas de contrarreloj (4×650 = 2600).
  Bien: el capítulo se cumple en 5-10 minutos sin tocar eventos.
- Eventos + códigos + liga cubren **$11.250** one-shot: pagan Motor etapa 2 y
  neumáticos/frenos completos con margen.
- Endgame (todo el taller, $28.890): faltan ~$17.640 tras los one-shot, o sea
  **~30 vueltas** a $650. Para una campaña de 6 capítulos es una sesión larga
  pero asumible; el problema no es la cantidad total sino el ritmo (ver §4).

## 4. Agujeros detectados (lo que propongo corregir)

1. **CRÍTICO — la contrarreloj es un cajero automático.** Al no haber rival,
   `pos = 1` siempre (main.c:187): $650/vuelta sin riesgo y sin límite. El
   anti-farmeo que apliqué a duelos/liga (no hay veredicto sin rival) NO cubre
   el dinero. Propuesta: en contrarreloj, **la posición no paga**; en su lugar,
   bonus de **récord nuevo $250** (solo cuando `s_wasRecord`, que ya existe) y
   base+limpieza se mantienen. Resultado: grinding normal $150-250/vuelta,
   mejorar el récord sigue premiado, repetir la misma marca no.
2. **ALTO — el techo de drift paga $10.000 en una vuelta.** 5000 pts × $2.
   Propuesta: techo de **pago** por drift de $800 por vuelta (mantener el techo
   de puntos para el HUD) o bajar el ratio a $1/punto. El primero es más
   simple y no toca la puntuación en pantalla.
3. **MEDIO — puestos 3º-8º son datos muertos.** Solo hay 2 coches (jugador +
   rival). No rompe nada, pero si algún día se añaden rivales múltiples hay
   que revisar la tabla. Solo documentarlo.
4. **BAJO — recompensas de eventos planas.** Los sprints pagan $400 igual que
   cuestan más riesgo que una entrega de $700. Propuesta de re-equilibrio
   data-only (eventos.txt): sprint Akagi 600, sprint Alpina1 500, entrega 700
   (igual), duelos como están (son el pan de la campaña).

## 5. Tabla objetivo por capítulo (con §4.1 y §4.2 aplicados)

| Capítulo | Disparador | Ingresos esperados al llegar | Compra esperada |
|---|---|---|---|
| Prólogo | 1 vuelta | ~$150-650 | nada |
| Cap1 | record Mundo ≤ 240.0 (corregido 2026-12-06, era 75.0) | ~$500-900 | nada o neumáticos E1 |
| Cap2 | dinero ≥ 2500 | $2.500 | neumáticos E1 + frenos E1 (~$1.100) |
| Cap3 | 6 vueltas | ~$3.500-4.500 | motor E1 ($1.200) |
| Cap4 | record Alpina2 ≤ 300 | ~$6.000-8.000 | motor E2 ($3.500) + rines |
| Cap5 (FINAL) | liga 4/4 (+$3.000) | ~$10.000-14.000 | motor E3 ($8.000) como meta final |

Con los cambios, "todo el taller" queda en ~40-50 vueltas *variadas* (récords,
sprints, duelos) en vez de 30 vueltas idénticas de grinding: la curva empuja a
jugar los eventos en lugar de dar vueltas.

## 6. Cambios de código propuestos (mínimos, si se aprueba)

- main.c: en el bloque de `Economy_OnLapComplete`, pasar `pos = 0` cuando
  `!RivalCarActive()` y añadir bonus de récord en economy.c
  (`Economy_NoteRecord()` llamado cuando `s_wasRecord`; +$250).
- economy.c: `drift = min(drift, 800)` en `Economy_OnLapComplete`.
- eventos.txt: 2 recompensas editadas (§4.4).
- Test: extender un check en `capitulos_test` o `liga_test` que valide la
  tabla de pagos (1º 500, 2º 300, crono 0+250 récord, drift techo 800).

Veredicto necesario del admin: aprobar §4.1, §4.2 y §4.4 (sí/no por punto).

## 7. Adenda 2026-12-06 (sesión activa de ALFA)

- **APLICADO (datos):** el disparador de cap1 era inalcanzable — la ruta de
  Mundo mide 5204 m (medido con `tools/duelo_probe`), ~158 s a ritmo ideal,
  imposible en 75 s. Corregido a **240 s** en `assets/data/capitulos.txt`
  (coherente con cap4: Alpina 2, 300 s) y verificado de extremo a extremo
  con `tools/cap1_trigger_probe` (300 s no completa, 200 s completa).
- **§4.1 (bonus de record), ubicación concreta:** `s_wasRecord` ya existe
  (main.c:107, se fija en main.c:254 antes de `SaveSetRecord` en main.c:258);
  el bonus se conecta en ese mismo bloque. Alternativa sin estado nuevo:
  comparar `SaveGetBestRecordForTrack(track)` antes de `SaveSetRecord`
  (API existente, save.c:187).
- **§4.2 (drift), dos variantes al veredicto:** (a) techo de PAGO $800/vuelta
  (la de esta propuesta, recomendada) o (b) techo de puntos 5000→3000
  (economy.c:63) que también limita el HUD. No aplicar ambas.
- **HALLAZGO cruzado (#15/BRAVO):** `WorldProgressAt` salta de corredor en
  los cruces de Mundo (u 0.13→0.00 con el rival a 10 m/s; u 0.30→0.45 con el
  coche PARADO) — degradaría también el cobro por vuelta en Mundo si el
  salto cruza la meta. Mismo origen que #1/#6 (fusion de corredores).

## 8. Alternativa evaluada (absorbida de docs/ECONOMIA-PROPUESTA-H4.md)

Hubo una primera propuesta de H4 con enfoque distinto: **bases de pago por
pista** (Mundo 300 / Alpina1 380 / Alpina2 450 / Japón 600) multiplicadas por
posición (2.0/1.6/1.3/1.15/1.0/0.9/0.8/0.7), repeticiones al 30%, bonus de
primer record $400 y recompensa de capítulo $500×N.

Se descarta como base y se mantiene esta propuesta (§4) porque:

1. Sus valores "actuales" no coinciden con el código medido: la base por
   vuelta es $100 (`Economy_LapBase`, economy.c:18), no $300; su tabla de
   alcanzabilidad parte de ingresos ~3x superiores a los reales.
2. Multiplicar bases mayores por posición reproduce exactamente el agujero
   crítico §4.1 (contrarreloj = cajero automático) en versión amplificada.
3. Es más código (tabla por pista + multiplicador) para el mismo efecto que
   §4.1+§4.2, que tocan 3 líneas.

Ideas ÚNICAS de esa propuesta que quedan a veredicto del admin como
complementos opcionales de §4:

- **Recompensa de capítulo $500×N** al completar el cap N (capitulos.c:
  `SaveAddMoney(500*orden)` tras el trigger). Empuja la campaña; sinergia
  con el disparador de dinero de cap2 (haría llegar antes a $2500).
- **Bonus de primer record $400** (variante de §4.1, que propone $250).
- **"Pintura especial" $300** como ítem nuevo de TALLER (sumidero de dinero
  barato para el endgame).

