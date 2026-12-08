# EXTRAS + SELECCION — verificación visual multi-resolución (U13/Q6)

Fecha: 2026-12-06 (sesión ALFA día 3). Harness: `tools/uisnap_extras.c`
(`build/uisnap_extras <dir> [w h]`). Capturas en `docs/verificacion/uisnap/multires/`,
9 pantallas x 4 resoluciones (640x360, 1280x720, 1920x1080, 2560x1440).

| Captura (sufijo `_<w>x<h>`)      | Pantalla                                            |
|----------------------------------|-----------------------------------------------------|
| `extras_menu_*`                  | Menú EXTRAS (HISTORIA/CAMPANA, liga, códigos)       |
| `extras_eventos_*`               | Navegador de eventos enriquecido                    |
| `extras_stats_*`                 | ESTADISTICAS (dinero, campaña, liga, códigos, records) |
| `extras_liga_*`                  | LIGA NOCTURNA (temporada)                           |
| `extras_codigo_ok_*`             | INGRESAR CODIGO con mensaje verde de éxito          |
| `extras_codigo_error_*`          | INGRESAR CODIGO con mensaje rojo de error           |
| `extras_creditos_*`              | CREDITOS DE ASSETS                                  |
| `extras_select_duelo_*`          | SELECCION DE PISTA con MODO: DUELO (dorado)         |
| `extras_select_crono_*`          | SELECCION DE PISTA con MODO: CONTRARRELOJ (azul)    |

## Navegador de eventos (mejora H2)

Cada evento muestra dos líneas: etiqueta por tipo con color propio
(`[DUELO]` salmón, `[CRONO]` azul, `[ENTREGA]` naranja, `[SPRINT]` dorado),
descripción y recompensa; debajo, pista y objetivo en formato `m:ss.hh`
(duelo añade el rival; sprint indica la meta como % de la ruta).

## Método de verificación (headless, RLSW)

El renderer por software intercambia R/B en la captura: GOLD (255,215,0) se
observa (0,215,255), rojo (255,90,90) se observa (90,90,255). Análisis por
píxeles (PIL, `Counter`) sobre las 36 capturas:

- títulos GOLD presentes en todas (43–4144 px según pantalla);
- `extras_eventos_*`: tags DUELO (90,120,255) 631 px, CRONO (255,191,102)
  965 px, GOLD sprint 1847 px (a 1280x720);
- `extras_codigo_ok_*`: mensaje LIME atenuado por antialias (47,158,0)
  290 px + texto blanco; `extras_codigo_error_*`: mensaje rojo (90,90,255)
  207 px;
- modo J1 a 640x360: `select_duelo` 397 px GOLD / 0 SKYBLUE y
  `select_crono` 43 px GOLD / 527 px SKYBLUE (la línea MODO cambia de color
  con la opción persistente `modo`; el GOLD residual en crono es la flecha
  de selección);
- sin capturas vacías (510–16210 colores distintos) ni solapamientos;
- idéntico conteo de píxeles de texto entre resoluciones (UI escalada, no
  reflow): p.ej. `codigo_ok` 294 px blancos en las 4 resoluciones.

Nota: los colores del juego son correctos; el intercambio R/B es solo del
snapshot headless (en desktop GL los colores son los esperados).
