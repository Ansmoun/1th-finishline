# ENTREGA BRAVO — 2026-12-08 (jornada completa 7h30m)

Sesión de trabajo del agente BRAVO ("El mundo y las máquinas"). Rama
`vibe/bravo-1207`, todo pusheado a `origin`. Estado al cierre: árbol limpio,
build 0 warnings, japon_test TODO OK (0 fallos), mundo_test 3 OK/0 fallos,
phys_test TODO OK, ghost_test TODO OK, bench bajo budget, smoke 25 s exit 124.

## 1. Tareas hechas (cerradas)

Estado de §3 del PLAN-PRODUCTO al cierre: **M1-M12 ✓, C2-C9 ✓, J1-J6 ✓, Q1/Q5/Q7 ✓**.
M9 quedó COMPLETO en esta jornada (sus tres elementos pendientes cerrados).

### Trabajo de esta jornada (M9 completo + QA)

| Commit | Contenido |
|---|---|
| 104fe5d | **M9 canopia**: tinte de bosque en terreno lod1/lod2 (`GroundColorH`, src/japon.c ~4455): fk=clamp01((forest-0.50)/0.14)·(1-t2)·(1-0.5tr)·(1-0.7dtw), lerp hacia (56,92,48). A/B real 20.1% px>8, 3.4% px>30; sobrevive la noche (terreno unlit). Sonda temporal `JapNoiseDebug` eliminada |
| e184657 | **M9 variedad**: árboles 6→14 y arbustos 5→11 (GLB Quaternius CC0 ya en assets/decor/nature): 4 otoñales con campo de ruido propio, Grass en valle <620 m, TreeStump/WoodLog en borde de bosque, Rock_2/3/4 en ladera |
| d6c4788 | **Propuestas M3 y M9**: docs/PROPUESTA-M3-ASFALTO.md (candidatos A/B/C, recomendación A+B) y docs/PROPUESTA-M9-VEGETACION.md |
| 2024e4f | **Guard M9**: check nuevo en japon_test — los 25 GLB de vegetación deben existir en disco → japon_test 70 OK |
| 885d635 | **qa build_tools.sh**: compila las herramientas de QA con el entorno de build.sh. Motivo: build.sh NO recompila tools (una A/B se hizo contra captura_japon stale: 30 min perdidos). Verificado determinismo bit a bit del renderer |
| 00952a1 | **M9 vallas rurales**: `BuildFences3D` (src/japon.c ~4660), panel Kenney CC0 a ×5.6, tramos de 90 m por hash determinista, paneles cada ~2.6 m alineados a tangente, solo región rural, sin valla con guardarrail ni pendiente >0.35, cull 120 m, API `JaponFence3DCount` |
| 3f067e8 | **M9 campos rurales**: `BuildFields3D` (src/japon.c ~4700), manchas de Grass con ruido propio (GNoise2 0.0060 > 0.58), rejilla 8 m jitter ±5, densidad 65%, nunca sobre lecho (<9 m) ni pendiente >0.30, tope 36/chunk, API `JaponField3DCount`. **Con esto M9 cierra sus tres elementos** |
| 3058857 | Captura de identidad m9j_noche_lluvia.png (valle rural, 22h, lluvia 0.9) para la galería de veredicto |
| 866cac8 | **qa mundo_test**: tools/mundo_test.c nuevo — verificación de colocación M9 con build REAL del mundo (japon_test es data-level y no construye chunks): gating por región (0 vallas/campos en núcleo urbano), vegetación completa en valle rural, conteo determinista entre builds. 3 OK/0 fallos |
| (este) | **M7×M12 tráfico×lluvia**: en `JaponTrafficTick` (src/japon.c ~1334) el tráfico NPC modera la marcha con lluvia: `target *= 1.0f - 0.22f * JaponRainLevel()` tras el bloque de curvatura. Check nuevo en japon_test: mediana de desplazamiento de 14 coches en 4.8 s seco vs lluvia (49.7 m vs 36.5 m, −27%), robusta al reciclado. japon_test TODO OK |

### Evidencia numérica clave (en docs/verificacion/mundo/, gitignore override)

- m9/: canopia (base/tinte/noche), variedad (otono/hierba/rural), vallas (m9h), campos (m9i), identidad nocturna (m9j_noche_lluvia.png)
- m12/ y c2/: clima y rivales en duelo
- El render del sandbox es determinista bit a bit (captura regenerada idéntica)

## 2. Medias tareas (con file:line)

- Ninguna abierta por fallo. La única parcialidad: **el look visual de vallas/campos/otoñal espera veredicto del admin** (§3) — la colocación y el gating están verificados numéricamente.
- La A/B nocturna de canopia dio 0.00% en un primer intento por parejas de binarios mal elegidas (base2=canopia vs canopia+variedad); re-hecha correctamente (20.0% px>8 a las 21.5h). Lección anotada.

## 3. PROPUESTAS pendientes de veredicto (con capturas)

1. **M3 asfalto** (docs/PROPUESTA-M3-ASFALTO.md): A mantener actual + B touge más oscuro + C textura por región. Recomendación: A+B.
2. **M4 regiones** (ia-read/PROPUESTA-M4-REGIONES.md): mezcla 82.5% touge / 13.6% rural / 3.7% ciudad.
3. **M9 look**: vallas (panel ×5.6 puede estirar textura), campos (densidad 65% / escala), otoñal (umbral 0.60; 0.55 probado sin efecto visible). Capturas en docs/verificacion/mundo/m9/ (m9h_valla, m9i_campo, m9c_otono, m9j_noche_lluvia).

## 4. Decisiones sin veredicto (tomadas por BRAVO, revertibles)

- **Default hora 20.5→15.0h** (src/japon.c ~301): las capturas de día muestran mejor la identidad del mundo; reversible en una línea.
- **Bruma urbana PROBADA Y DESCARTADA**: factor de niebla ×(1+0.18·town) en FogColor; con ×3.5 la ciudad solo cambió 0.10% px (max 14) — el gradiente queda oculto tras edificios desde las cámaras de juego. Revertido, nunca commiteado.
- **Umbral otoñal 0.60** (0.55 probado: 0.21→0.24% px, no rentable).
- **Tintes de material no verificables en sandbox**: RLSW ignora material diffuse con vertex colors (documentado en PROPUESTA-P22-AMBIENTACION.md §6).
- **Factor lluvia-tráfico 0.22**: moderación del estándar del género; un solo número, trivial de ajustar con el check de japon_test como red de seguridad.

## 5. Objetivos auto-asignados de esta jornada

M9 completo (canopia+variedad+vallas+campos), guard GLB, mundo_test, build_tools.sh,
propuestas M3/M9, tráfico×lluvia. Guiados por el criterio 2 de §1 ("mundo con
identidad") con verificación numérica disponible en cada paso.

## 6. Ganchos para ALFA (APIs listas, sin consumidor todavía)

| API (include/japon.h) | Uso previsto |
|---|---|
| `JaponAdvanceTime` | si ALFA la llama por vuelta/minuto hay ciclo día-noche en carrera |
| `JaponRegionAt/Name/AmbienceQuery` | terna región/hora/lluvia para mezclar el loop de audio (M11) |
| `JaponRainLevel` | hook de sonido de lluvia + (nuevo) ya consume el tráfico internamente |
| `JaponFence3DCount` / `JaponField3DCount` | telemetría de colocación M9 |
| `ModelDrawCarLights`, `ModelRimMake` | farolas/faros y llantas |
| `ModelAnchorGet` | receptor Wings (main.c de ALFA) |

## 7. Primera tarea recomendada de la sesión siguiente

1. **Veredicto visual del admin sobre docs/verificacion/mundo/m9/** (galería lista) y, si aprueba, aplicar **M3-B** (touge más oscuro) con la batería A/B ya montada.
2. Si el admin no aparece: continuar pulido de identidad — candidatos: variación estacional de la canopia por región, farolas encendidas bajo lluvia diurna intensa (M10×M12), A/B del factor lluvia-tráfico en duelos (C2) para que el rival también module.

## 8. Lecciones de proceso (repetir si aparece el patrón)

- build.sh NO recompila tools → usar build_tools.sh (trampa que costó 30 min).
- Lanzar diffs solo tras confirmar que el PNG de la captura existe y su mtime es posterior al lanzamiento.
- Documentar las parejas A/B de binarios explícitamente en cada commit.
- Análisis de imagen del sandbox: presupuesto agotado (20 llamadas) → verificación 100% numérica con numpy/PIL.
- roads.bin: registros de 26 B leídos con fseek/fread (structs C con padding dan 28 B).
