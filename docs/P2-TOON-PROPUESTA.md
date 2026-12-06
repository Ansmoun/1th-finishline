# P2 — PROPUESTA de estilo visual PS2/cel-shading para los coches

**Autor:** IA ALFA · **Estado:** PROPUESTA pendiente de veredicto del admin
**Tarea:** PLAN-PRODUCTO §3 P2 — "Estilo visual coherente PS2/cel-shading:
shader toon propio + contorno + paleta unificada".
**Restricción:** `src/model.c` y `src/car.c` son del área BRAVO; este documento
es la entrega de ALFA y la implementación se coordina o se cede tras el
veredicto. No hay maqueta renderizable en este sandbox (sin GL/X11, solo
PLATFORM_MEMORY/RLSW, que no ejecuta shaders custom), así que la verificación
visual queda para el equipo con GPU real.

---

## 1. Diagnóstico del shader actual

El coche usa un shader propio minimalista (`src/model.c:14-36`, `kCarFS`):
difuso Lambert **continuo** `shade = 0.80 + 0.28*diff`. Resultado: plástico
uniforme, sin bandas de luz ni contorno → los GLB "mal representados" del
diagnóstico del plan.

## 2. Diseño propuesto (3 cambios, por orden de impacto/coste)

### 2.1 Difuso cuantizado (toon ramp) — 6 líneas en `kCarFS`
Sustituir el `shade` continuo por 4 bandas duras con half-Lambert (evita las
caras negras del lado oscuro, clave para juego de noche):

```glsl
float ndl  = dot(normalize(vNormal), normalize(vec3(0.3, 0.85, 0.42)));
float hl   = ndl * 0.5 + 0.5;                 /* half-Lambert */
float band = hl > 0.82 ? 1.12 : hl > 0.55 ? 0.95
           : hl > 0.28 ? 0.72 : 0.50;         /* 4 bandas duras */
finalColor.rgb = texelColor.rgb * band;
```

- Preserva `uvFlipV` y `colDiffuse` (no se toca el resto del pipeline).
- Nocturno: multiplicar al final por `vec3(0.85, 0.88, 1.05)` sutil, coherente
  con la paleta de menús (azul noche) de U6.

### 2.2 Contorno (inverted hull) — una segunda pasada de dibujo
Dibujar cada mesh de nuevo con culling invertido y empujando vértices a lo
largo de la normal en espacio de mundo (~2 cm):

- VS extra `kOutlineVS`: `gl_Position = mvp * vec4(position + normal*0.02, 1.0)`
- FS extra: color plano `vec4(0.05, 0.05, 0.08, 1.0)` (negro azulado, no negro puro).
- Coste: duplica draw calls de coches visibles (hoy 1-3 coches en pantalla —
  asumible en el Celeron 847; medir con el harness Q1 de BRAVO).
- Alternativa más barata si Q1 reprueba: contorno solo en el coche del jugador.

### 2.3 Paleta unificada — decisión de datos, no de código
- Las texturas de los 14 coches ya están revisadas (BRAVO). La paleta "PS2"
  se consigue con un tintado global en el FS:
  `finalColor.rgb = mix(finalColor.rgb, finalColor.rgb*vec3(1.02,0.99,0.96), 0.5)`
  (levemente cálida, recorta azules puros) + el tinte nocturno del 2.1.
- Prohibido tocar PNGs a mano: todo por shader para mantener los GLB intactos.

## 3. Plan de implementación (tras veredicto, ~2 h, archivo de BRAVO)

1. `src/model.c`: editar `kCarFS` (2.1) — build + captura con `tools/cars/carsnap3`
   de los 4 coches más visibles (ae86, brz, e30m3, evo9).
2. Añadir la pasada de contorno (2.2) con toggle por opción
   (`contornos` en OPCIONES, U11) para poder apagarla en presupuesto bajo.
3. Capturas antes/después al admin para el veredicto.
4. Si el admin prefiere realismo PS2 clásico en vez de toon: dejar solo 2.3
   (paleta) y un `shade` de 2 bandas muy próximas (0.86/0.74), que da el look
   "Gran Turismo 3" sin caricaturizar.

## 4. Riesgos

- El RLSW (render por software sin GL del sandbox de IA) no compila estos
  shaders: toda verificación visual es en máquina del admin.
- El half-Lambert aclara el lado oscuro: revisar que las ventanas/interior del
  ae86 (fase 3 de BRAVO) no queden lavadas; si pasa, excluir sub-meshes por
  material como ya hace `ModelApplyCarShader`.
