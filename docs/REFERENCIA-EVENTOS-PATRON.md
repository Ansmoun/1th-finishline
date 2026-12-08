# REFERENCIA — Patrón de eventos y carrera rápida (F1-F2, orden 2026-12-09)

Documento de referencia exigido por `ia-read/REGLA-REFERENCIAS-PRODUCTOS-TERMINADOS.md`
y por la orden (sección 6): qué productos terminados se estudiaron, qué patrón
se extrajo y dónde se aplicó en este repo. Patrón, no assets.

## 1. Productos estudiados

- **Initial D Arcade Stage (Sega, 1998-2007)**: Legend of the Streets
  (eventos por curso con rival fijado), Time Attack, Bunta Challenge.
  Selección en cascada curso → rival, con cada evento definiendo sentido,
  hora, clima, condición seca/mojada y puntos por condición (fuente:
  FAQs de GameFAQs 27921/17484/33906, guía de traducción de Extreme
  Stage: "course select → rival select").
- **Tokyo Xtreme Racer / Wangan Midnight (Genki)**: duelo tipo "SP-VS"
  (cruce en autopista, victoria por distancia/recorrido), tablón de
  rivales con estado (pendiente/vencido), recompensa única por rival.
- **Ridge Racer / Forza Horizon**: carrera rápida como PANTALLA DE SETUP
  que compone modo + trazada + coche + condiciones; el evento nunca
  pide más de una decisión por paso (jerarquía de 3 palancas del
  CONTRATO-UI §1).

## 2. Patrón extraído (reglas, no copias)

1. **Un evento = ficha de datos, no código**: pista, modo/tipo, objetivo
   con UNIDAD explícita, recompensa, descripción legible. El catálogo
   vive en datos y el motor lo interpreta (en Initial D cada evento es
   una fila sobre el mismo curso; nada está cableado).
2. **Objetivo medible y mostrado en carrera**: el HUD recuerda el
   objetivo activo (en Initial D la condición del rival queda visible:
   sentido/hora/clima). Sin recordatorio en pantalla el evento "no
   existe" para el jugador.
3. **Pago de UNA sola vez por evento** (las fichas de Initial D marcan
   el rival como vencido; repetirlo no repite recompensa).
4. **La entrega exige estado limpio** (entrega = mercancía intacta;
   en Initial D chocar en carrera con carga te quita puntos).
5. **Cascada de selección corta**: modo/trazada → coche → correr. Máximo
   una decisión por pantalla; nada de formularios largos.
6. **Duelo (SP-VS)**: victoria por condición de carrera (no por tiempo
   absoluto): en TXR/Wangan el rival se vence por distancia; en nuestro
   motor, `EventosNotifyDuel(pista, won)`.
7. **Modos separados por QUÉ se mide**: tiempo de vuelta (Contrarreloj),
   tiempo de tramo (Sprint), velocidad instantánea en un punto
   (Checkpoint de velocidad), puntos de derrape por vuelta (Drift),
   posición/cara-a-cara (Circuito/SP-VS).

## 3. Dónde se aplicó en este repo

| Patrón | Aplicación |
|---|---|
| Ficha de datos | `assets/data/eventos.txt` (`[id]` + `tipo/pista/objetivo/meta/recompensa/desc`), interpretado por `src/eventos.c` |
| Unidad del objetivo por tipo | `tiempo/entrega` = segundos de vuelta, `sprint` = s al progreso `meta`, `velocidad` = km/h en vivo, `drift` = puntos/vuelta, `duelo` = condición victoria (fix 0b0aecd: `EventosNotifyLap` solo evalúa tipos por tiempo de vuelta) |
| Recordatorio en carrera | toasts 4 s + HUD de objetivo del evento armado (`EventosArmada()`), recordatorio en selección de pista |
| Pago único | opción de save `ev:<id>`; `EventosIsDone` |
| Entrega limpia | `EventosNotifyLap(..., clean)` exige vuelta sin choques |
| Cascada corta | carrera rápida: Circuito directo desde CARRERA RÁPIDA; resto armado desde el navegador de EXTRAS que salta a pista+coche |
| SP-VS | `EventosNotifyDuel` (tipo `duelo`, `rival` + `rival_time`) |
| 6 modos del catálogo | Circuito, Sprint, Contrarreloj, Checkpoint de velocidad, SP-VS (duelo), Drift — verificación `modos_test` 18 checks + smoke por modo (`1TH_AUTOPLAY_EVENTO`) |

## 4. No aplicado (y por qué)

- **Temporadas/tableros con progresión** (Initial D Legend of the
  Streets): la orden pide eventos instanciables, NO historia; la
  progresión por temporadas queda como propuesta futura si el admin la
  pide (necesitaría estado por temporada en save y balance de
  recompensas).
- **Clima/hora por evento**: la API de hora/clima la aporta BRAVO en
  `include/` (orden §6). El catálogo ya tiene campo de pista y tipo;
  cuando BRAVO exponga clima/hora, `eventos.txt` puede crecer con
  `clima =`/`hora =` sin tocar el motor.
