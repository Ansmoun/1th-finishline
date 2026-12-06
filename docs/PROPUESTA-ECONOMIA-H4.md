# PROPUESTA H4 — Economía balanceada: curva de precios/pagos por capítulo

Autor: ALFA (sesión activa 2026-12-06). Estado: **PROPUESTA pendiente de veredicto del admin** (H4 es "IA propone → HUMANO aprueba"). Nada de esto está aplicado en código salvo que se indique.

---

## 1. Estado actual (números reales del código)

### Fuentes de ingreso (repetibles)

| Fuente | Valor | Dónde |
|---|---|---|
| Base por vuelta completada | 100 $ | economy.c:28 (`Economy_LapBase`) |
| Bonus vuelta limpia (sin muros) | 50 $ | economy.c:33 (`Economy_CleanBonus`) |
| Pago por posición (carrera) | 1º 500, 2º 300, 3º 200, 4º 150, 5º 100, 6º 80, 7º 60, 8º 40 | economy.c:9 (`kPositionPayout`) |
| Derrape | 2 $ por punto, techo 5000 pts = **10000 $ por vuelta** | economy.c:11, :63 (`kDriftCreditsPerPoint`, cap en `Economy_AddDrift`) |
| Ritmo de acumulación de derrape | `driftAmount * |v| * dt` → a pleno derrape ~30 pts/s | main.c:663 |

### Fuentes de ingreso (una sola vez)

| Fuente | Total | Dónde |
|---|---|---|
| 13 eventos por datos | **10350 $** (1500+900+700+1800+400+400+500+500+800+1200+600+650+800) | assets/data/eventos.txt (`recompensa`), pago único en eventos.c:124/143/203 |
| Códigos canjeables | 750 $ (TOUGE2026 500 + FTG/DRIFT 250) | assets/data/codigos.txt, codigos.c:116 |

### Sumideros (garaje)

| Categoría | Etapas (coste incremental) | Total | Dónde |
|---|---|---|---|
| Motor | 1200 → 2300 → 4500 | 8000 | garage.c:30-33 (`kPerfPrecio`) |
| Neumáticos | 600 → 1200 → 2400 | 4200 | garage.c:31 |
| Frenos | 500 → 1000 → 2100 | 3600 | garage.c:32 |
| **Coche full-build** | | **15800** | |
| Llantas (8 juegos) | 350..800 | 3990 | garage.c:50-52 (`kWsetPrecio`) |
| **Total sumideros** | | **19790** | |

### Curva de capítulos (disparadores)

| Capítulo | Trigger | Sentido económico |
|---|---|---|
| Prólogo | 1 vuelta | tutorial, ~200-600 $ ganados |
| Cap 1 | record Mundo ≤ 75 s | exige vueltas reales en Mundo (~5-10) |
| Cap 2 | **dinero acumulado ≥ 2500** | "dinero para el motor": coincide con Motor Etapa 1 (1200 $) |
| Cap 3 | 6 vueltas totales | grind suave |
| Cap 4 | record Alpina 2 ≤ 300 s | exige coche preparado (slicks 3600 + motor) |
| Cap 5 | liga 4/4 | final; coche competitivo (etapa 2-3) |

Nota: el trigger `dinero` compara contra `SaveGetMoney()` (saldo actual, capitulos.c:176), no total histórico; si el jugador gasta puede quedar por debajo, pero `CapitulosDone` persiste, así que en la práctica es disparo de una vez. OK.

---

## 2. Diagnóstico

1. **El techo de derrape desequilibra todo**: 5000 pts × 2 $ = 10000 $ en UNA vuelta. La victoria de un duelo (500 $ + recompensa única) queda en segundo plano; el jugador que aprende a derrapar puede comprar Motor Etapa 3 (8000 $) con 1-2 vueltas de grind de derrape, saltándose la campaña.
2. **Ingreso por vuelta realista**: 100 + 50 + ~300-800 de derrape ≈ **450-950 $/vuelta**; carrera de 3 vueltas ganada ≈ 2000-2500 $. Coherente con los precios de etapa 1 (500-1200 $) y etapa 2 (1000-2300 $).
3. **Ingreso de contenido único = 11100 $** vs **sumideros = 19790 $**: tras agotar eventos/códigos, el full-build exige ~15-20 vueltas de grind repetible. Aceptable (~1-1.5 h de juego), pero hoy el único ingreso repetible "jugoso" es derrapar, lo que empuja a explotar el punto 1.
4. **La posición 1ª (500 $) paga poco vs derrape**: en una carrera conviene ignorar al rival y derrapar. Anti-sorpresa: el duelo deja de importar.
5. **No hay incentivo a batir tu propio record** (más allá de capítulos): el modo principal del juego (contrarreloj) no paga.

---

## 3. Propuesta (cambios concretos, por prioridad)

### A. Reequilibrar el derrape (P0 — un solo número)

- `economy.c:63`: techo de `s_driftPoints` 5000 → **3000** pts. Máximo teórico por vuelta: 6000 $ (sigue alto pero es un techo, no la práctica; el grind real queda en 1000-1500 $/vuelta).
- Recomiendo cambiar el **techo**, no la tasa: los 2 $/punto se sienten bien en el HUD (hud.c:275-280) y el techo es lo que gobierna el exploit.

### B. Prima por nuevo record personal (P1 — ingreso repetible sano)

- En main.c:258, donde ya se llama `SaveSetRecord(...)`: si el tiempo de la vuelta **mejora** el best previo de esa pista+coche, pagar **300 $** con toast ("¡Nuevo record! +300 $").
- Comparación barata: `SaveGetBestRecordForTrack(track)` antes de `SaveSetRecord` (API ya existente, save.c:187 / capitulos.c:178).
- Coste: ~10 líneas en main.c (archivo ALFA) + 0 assets. Incentiva el modo core sin tocar eventos.

### C. Rematches de liga pagan (P1 — fin de campaña con contenido)

- Hoy ganar la liga 4/4 cierra el juego (cap5). Propuesta: revancha de un rival de liga ya vencido paga la posición normal (500/300/...) **menos 40 %** (1º revancha = 300 $). Implementación: `LigaGet(pista)` (liga.c:62) como detector de "ya vencido" en el punto de llamada de main.c:273.
- Mantiene la liga como grind post-campaña sin nuevos assets.

### D. Ajustes finos de recompensas de eventos (P2 — solo datos)

Subir los tres eventos que quedan pobres frente a su dificultad, marcando el escalado duelo > reto > entrega > sprint que ya existe implícitamente:

- `reto_akagi_duro` 1200 → **1500** (el más duro de Akagi).
- `entrega_akagi` 600 → **700** y `entrega_alpina2` 650 → **700** (paridad de entregas).
- Resto sin cambios. Impacto total: +450 $ (corrección de percepción de justicia).

### E. Curva objetivo resultante (para veredicto)

| Hito | Ganado acumulado esperado | Gasto esperado |
|---|---|---|
| Fin prólogo | ~400 | — |
| Cap 1 (record Mundo) | ~1500 | Llantas 350-500 |
| Cap 2 (2500 $) | 2500 | Motor Etapa 1 (1200) |
| Cap 3 (6 vueltas) | ~5000 | Neumáticos Etapa 1-2 (1800) |
| Cap 4 (record Alpina 2) | ~9000 (eventos ~2/3) | Motor Etapa 2 + Frenos (~4000) |
| Cap 5 (liga 4/4) | ~12000 | Motor Etapa 3 al final |
| Post-campaña | revanchas + records | full-build 15800 alcanzable en ~1 h |

Ritmo: cada capítulo deja al jugador con dinero para la mejora siguiente, sin sobrar ni bloquear. El derrape sigue siendo la vía "estilo" de ingreso pero ya no rompe la curva.

---

## 4. Qué NO propongo tocar

- Precios de `kPerfPrecio`/`kWsetPrecio` (garage.c): la curva incremental 2-3x por etapa está bien.
- El trigger `dinero 2500` de cap2: coincide narrativa y numéricamente con Motor Etapa 1.
- Pagos por posición: 500/300/200 está bien una vez el derrape deja de dominar (A).

## 5. Verificación prevista tras veredicto

- Sonda `tools/economia_probe`: simular 6 vueltas (3 limpias con derrape moderado, 3 con record) y verificar la curva de ingreso por hito de la tabla §5; captura del toast de record (B) en GAMEPLAY.
