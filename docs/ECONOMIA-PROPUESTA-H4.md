# H4 — PROPUESTA de economía balanceada (pendiente de veredicto del admin)

Autor: IA ALFA. Estado: **PROPUESTA — no aplicar al código hasta aprobación.**
Fecha: sesión de trabajo autónomo (ver ia-read/ENTREGA-ALFA-*.md).

## 1. Principios

1. **El dinero es la puerta de la progresión**: cada capítulo de la campaña
   (H1) debe ser alcanzable con las piezas del capítulo anterior.
2. **Un capítulo ≈ 20–30 min de juego** ≈ 4–6 vueltas o 1–2 records.
3. **Pagos**: la primera vez se paga bien; las repeticiones pagan poco
   (evita grinding pero no castiga reintentar).
4. **Precios**: escalan con el capítulo (~x1.6 por capítulo).

## 2. Curva de pagos propuestos (economy.c, valores actuales entre paréntesis)

| Concepto | Actual | Propuesto | Nota |
|---|---|---|---|
| Base por vuelta (pista fácil: Mundo) | 300 | 300 | se mantiene |
| Base Alpina 1 | ? | 380 | más larga |
| Base Alpina 2 | ? | 450 | nevada, más difícil |
| Base Japón/Akagi | ? | 600 | 15 km, capítulo 3+ |
| Multiplicador por posición (1º..8º) | ? | 2.0 / 1.6 / 1.3 / 1.15 / 1.0 / 0.9 / 0.8 / 0.7 | sobre base |
| Bonus vuelta limpia | ? | +25% de base | "clean" ya existe |
| Puntos de derrape | x2 | x2 | se mantiene |
| **Repeticiones** (pista ya batida sin record) | pago completo | 30% de base | anti-grinding suave |
| **Primer record en pista** | — | +$400 fijo | empuja explorar pistas |
| Recompensa de evento (H2) | por datos | 700–1800 | ya en eventos.txt |
| Recompensa de capítulo (H1) | — | +$500 x nº capítulo | al completar cap N: 500*N |

## 3. Curva de precios propuestos (garage.c, actuales entre paréntesis)

| Pieza | Etapa 1 | Etapa 2 | Etapa 3 |
|---|---|---|---|
| Motor | 1200 (1200) | 3500 (3500) | 8000 (8000) |
| Neumáticos | 600 (600) | 1800 (1800) | 4200 (4200) |
| Frenos | 500 (500) | 1500 (1500) | 3600 (3600) |
| Llantas (8 juegos) | 350–800 | — | — |
| Pintura especial (propuesta nueva) | 300 | — | — |

**Tabla de alcanzabilidad** (objetivo: sin grinding):

| Capítulo | Ingreso típico acumulado | Compra esperada | Sobra |
|---|---|---|---|
| Prólogo (vueltas 1–2) | ~700 | — | — |
| Cap 1 (record Mundo ≤75 s) | ~1500 (con evento duelo 1500) | Neumáticos sport 600 | 900 |
| Cap 2 (dinero 2500) | ~2500 | Motor etapa 1 1200 | 1300 |
| Cap 3 (6 vueltas, Akagi) | ~4200 | Motor etapa 2 3500 | 700 |
| Cap 4 (record Alpina 2) | ~6000 (con duelo 1800) | Neumáticos semi-slick 1800 + frenos 1500 | 2700 |
| Post-campaña | — | Motor etapa 3 8000 | meta final |

## 4. Cambios de código que requiere (cuando se apruebe)

- `economy.c`: tablas de base por pista + multiplicador de repetición
  (necesita saber si el record ya existía antes de la vuelta → ya está
  disponible: `s_wasRecord` en main.c).
- `capitulos.c`: al completar capítulo, `SaveAddMoney(500 * orden)`.
- `main.c`: pasar `s_wasRecord` al payout para el bonus de primer record.

## 5. Riesgos

- Si el HUMANO rebaja los pagos, revisar los triggers de dinero de H1
  (`cap2 = dinero 2500`) para no bloquear la campaña.
- El multiplicador de repetición necesita guardar "ya cobrada esta vuelta
  en pista X hoy"? No: basta con `isRecord` (pago completo solo con record).
