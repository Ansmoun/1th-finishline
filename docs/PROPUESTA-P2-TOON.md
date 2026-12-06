# PROPUESTA P2 — Estilo visual coherente PS2/cel-shading

Estado: **PROPUESTA pendiente de veredicto del admin** (P2 es
"IA propone → HUMANO aprueba"). No se ha tocado ningún shader ni material.

## 1. Evidencia visual (mocks sobre frames REALES del juego)

Frames base generados con el harness existente `rival_snap` (coche + rival +
pista + HUD, Alpina 1 y Alpina 3) y procesados con la equivalencia exacta de
lo que haría un post-proceso toon: **posterización de luminancia en 6 y 4
niveles + saturación +25% + contorno Sobel** en `docs/verificacion/p2_toon/`:

- `comparativa_base_alpina0.png` — original | toon 6 niveles | toon 4 niveles
- `comparativa_base_alpina2.png` — idem, variante nevada
- (frames sueltos: `base_*.png`, `toon_*_n6.png`, `toon_*_n4.png`)

En los mocks se aprecia el efecto buscado: cielo y asfalto con bandas planas,
coche y rival con lectura de "figura recortada", nieve con contraste limpio.
El look 6 niveles es el recomendado; 4 niveles es demasiado caricaturesco.

## 2. Receta propuesta (3 capas, de barata a cara)

1. **Paleta unificada** (casi gratis): cuantizar los tints de modelo y los
   colores de decorado a una paleta nocturna fija (12-16 colores). Se hace en
   `ModelCycleTint`/decor (ya existe la infraestructura de tints) y no toca
   render.
2. **Posterización de luz** (barata): bandas de iluminación a 6 niveles. Con
   RLSW (software) NO puede hacerse por shader: se implementaría como
   `LUT`/cuantización en el cálculo de luz del decorado y del coche, o como
   post-proceso solo en builds GL.
3. **Contorno** (cara): Sobel sobre luminancia ~1 px. **Coste medido en los
   mocks: ~10% de los píxeles de pantalla cambian a negro**; un post-proceso
   por frame en software sobre el Celeron 847 (presupuesto Q1) es
   probablemente inviable a 960x540.

## 3. Restricciones técnicas (lo que condiciona la decisión)

- `build.sh RAYLIB_PLATFORM=PLATFORM_MEMORY` usa RLSW (renderer software, sin
  shaders). Un shader toon solo funciona en builds GL (PLATFORM_DESKTOP).
- El contorno por "inverted hull" (segunda pasada de geometría) tocaría
  `model*.c`/`car.c` — **archivos de BRAVO**, fuera de mi alcance esta sesión.
- Mi opción nueva "Calidad de decorado" (`SaveGetOptionInt("decorq", 2)`) es
  el interruptor natural para esto: toon=ALTA, flat=MEDIA.

## 4. Plan de aplicación si se aprueba (por fases, cada una autosuficiente)

| Fase | Qué | Coste | Archivos |
|---|---|---|---|
| F1 | Paleta unificada de tints y colores de decor | nulo en frame-rate | ui/menu + datos (míos) |
| F2 | Posterización de luz a 6 niveles en decorado (lookup, no shader) | bajo | decor.c es de BRAVO → proponerle el parche |
| F3 | Contorno Sobel SOLO en builds GL, tras el render, detrás de la opción "Calidad de decorado" y desactivado por defecto | alto (GPU) | main.c (mío: el post-proceso es un DrawTexture fullscreen tras EndDrawing... requiere RenderTexture) |

Recomendación de la IA: aprobar **F1 ya** (mejora coherencia sin riesgo) y
decidir F2/F3 con BRAVO, con los mocks de §1 como referencia del objetivo.

Veredicto necesario del admin: ¿F1 sí/no? ¿F2/F3 se consultan con BRAVO o se
descartan? ¿Se aprueba el look 6 niveles de los mocks como objetivo?

## 5. Anexo (absorbido de docs/P2-TOON-PROPUESTA.md): vía shader para builds GL

El mock de la §1 aproxima con post-proceso lo que en builds GL (PLATFORM_DESKTOP)
se puede hacer dentro del shader del coche. Diagnóstico medido: el coche usa un
shader propio minimalista (`kCarFS`, model.c:14-36) con difuso Lambert **continuo**
`shade = 0.80 + 0.28*diff` → plástico uniforme, sin bandas ni contorno.

Toon ramp de 4 bandas con half-Lambert (evita caras negras de noche), para `kCarFS`:

```glsl
float ndl  = dot(normalize(vNormal), normalize(vec3(0.3, 0.85, 0.42)));
float hl   = ndl * 0.5 + 0.5;                 /* half-Lambert */
float band = hl > 0.82 ? 1.12 : hl > 0.55 ? 0.95
           : hl > 0.28 ? 0.72 : 0.50;         /* 4 bandas duras */
finalColor.rgb = texelColor.rgb * band;
```

- Preserva `uvFlipV` y `colDiffuse`; tinte nocturno opcional al final:
  `vec3(0.85, 0.88, 1.05)` (coherente con la paleta azul noche de U6).
- Contorno alternativo al Sobel (§2.3): **inverted hull** — segunda pasada con
  culling invertido y vértices empujados por la normal (~2 cm):
  `gl_Position = mvp * vec4(position + normal*0.02, 1.0)`, color plano
  `vec4(0.05, 0.05, 0.08, 1)`. Duplica draw calls de coches (1-3 en pantalla:
  asumible; si Q1 reprueba, solo en el coche del jugador).
- Alternativa de look si el admin prefiere "Gran Turismo 3" a caricatura:
  paleta (2.1) + `shade` de 2 bandas muy próximas (0.86/0.74), sin toon.
- Riesgo del half-Lambert: puede lavar ventanas/interior del ae86; excluir
  sub-meshes por material como ya hace `ModelApplyCarShader`.

Este anexo NO cambia el plan de la §4: F1 es aplicable ya; F2/F3 (y esta vía
shader) se deciden con BRAVO tras el veredicto.
