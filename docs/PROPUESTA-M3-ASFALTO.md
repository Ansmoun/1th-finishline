# M3 — Carretera: propuesta de cierre (parte HUMANO pendiente de veredicto)

Estado 2026-12-07. La parte IA de M3 está implementada y verificada; este
documento deja constancia de lo que existe y de los candidatos que necesitan
veredicto del admin (M3 es IA+HUMANO en PLAN-PRODUCTO §3).

## 1. Lo que ya existe (IA, verificado)

- **Asfalto tileable**: `assets/mundo_japon/road.png` con marcas viales
  horneadas, dibujado por el ribbon de la ruta con textura repetida.
- **UV métrica** (B3/#19, commit f2e667d): coordenada de textura por **lateral
  real en metros** anclada al eje (tile de 10 m) + 4 sub-quads por segmento en
  horquillas + mipmaps trilineales. El patrón no sufre cizalla ni
  estiramiento con el ancho variable ni dobla con la curva.
- **Tinte regional** (`RibbonTint`, src/japon.c ~3596): hormigón urbano claro
  y desaturado cerca de los dos pueblos (236,234,228 + town) frente a asfalto
  cálido rural/montaña (244,241,234).
- **Parches de repavimentación**: seno lento + hash por tramo de 24 m
  (±6%), para que el asfalto no sea un color plano.
- **Mojado por lluvia** (M12): el tinte se oscurece con el nivel de lluvia
  (no verificable en capturas de sandbox por la limitación de renderer
  documentada en PROPUESTA-P22-AMBIENTACION.md §6; el código sí aplica en
  GL 3.3 de escritorio).

## 2. Candidatos para el veredicto (elegir 1, combinables)

### A) Mantener el actual y pulir parámetros (recomendado, coste ~0)
El conjunto tileable + UV métrica + tinte regional + parches ya cubre el
criterio "no repite ni gira". Ajuste fino posible: intensidad de los parches
(hoy ±6%) y contraste del tinte urbano/rural.

### B) Segunda variación por región: touge más oscuro/frío
Añadir una tercera rama en `RibbonTint` para tramos de cota alta (touge,
criterio M4: cota ≥ 560 m): asfalto más oscuro y frío (p. ej. 210,212,218).
Coste bajo (una función ya regionalizada), cambio visible en las horquillas
de montaña. **Reversible en una rama de `if`.**

### C) Textura por región horneada (2-3 tiles)
Hornear `road_town.png` / `road_touge.png` desde tools/mundo_japon/ y
seleccionar material por chunk. Salto visual mayor pero coste medio (regen +
cadena de horneado) y riesgo de costura entre regiones. Solo si A/B no
convencen.

## 3. Evidencia

- Capturas de asfalto urbano: `docs/verificacion/mundo/m12/m12_maebashi_seco.png`
  y `m12_maebashi_lluvia.png` (14h, Maebashi).
- Captura de asfalto de montaña con vegetación: `docs/verificacion/mundo/m9/m9d_otono_centro.png`.
- UV métrica verificada en la sesión B3 (commit f2e667d).

## 4. Recomendación

A + B (una línea de tinte para el touge). Espera veredicto; no se implementa
sin él porque es una decisión de identidad visual.
