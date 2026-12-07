# PAQUETE DE VEREDICTO — 15 personajes indeterminados (A6, backlog #14 P0)

Generado por ALFA el 2026-12-07 en sandbox (RLSW headless). **El veredicto
visual final sigue siendo del admin en su máquina con GL real** (limitación
conocida del sandbox: canal R/B intercambiado, iluminación plana, sin
vestuario fiel en algunos tejidos). Este paquete reúne lo que SÍ es fiable
desde aquí: geometría, coste de carga, presupuesto de draw calls/texturas y
capturas de silueta/composición.

## Qué hay y dónde

- **Capturas (4 vistas por modelo)**: `docs/personajes/veredicto15/capturas/`
  — `<id>.vrm_{front,side,rear,34}.png` (960x620, `tools/chars/vrm_viewer
  --snap`). En el sandbox los colores salen R/B invertidos: en la máquina del
  admin se ven correctos.
- **Métricas por modelo**: tabla inferior, generada con
  `tools/chars/vrm_metrics <archivo.vrm>` (nuevo, registrado en
  `tools/build_harnesses.sh`).

## Métricas (sandbox, CPU-only: gzip+parse+decode; sin subida a GPU)

`carga*` = tiempo de carga completa del VRM en sandbox. En GL real será menor
en la parte de texturas y mayor en subida a GPU; útil como orden de magnitud
relativo ENTRE modelos.

| Nombre | archivo | carga* | MB | meshes/mats | tris | huesos | draws | tex | tex MB |
|---|---|---|---|---|---|---|---|---|---|
| (sin metadatos) | `7844655845838998885` | 863.5 ms | 9.66 | 15/16 | 30985 | 67 | 15 | 15 | 59.2 |
| 1323 | `8292392264913500438` | 634.4 ms | 7.84 | 13/14 | 38983 | 106 | 13 | 13 | 56.0 |
| Alan | `3930719021866106395` | 662.9 ms | 8.73 | 14/15 | 38389 | 126 | 14 | 14 | 57.0 |
| Amy Kou (Classic) | `6419875341821205278` | 805.3 ms | 11.55 | 15/16 | 36382 | 110 | 15 | 15 | 70.2 |
| Ellis O'Donnelly (casual) | `2892192094985798905` | 839.0 ms | 13.05 | 18/19 | 38697 | 107 | 18 | 18 | 76.5 |
| Ellis O'Donnelly (Pre-Crash) | `178299437743975939` | 864.5 ms | 9.75 | 17/18 | 37837 | 109 | 17 | 17 | 77.0 |
| Kaori | `1483167862239011394` | 750.1 ms | 8.07 | 19/20 | 59273 | 157 | 19 | 19 | 94.2 |
| Male Free Model | `5839060371486938166` | 695.7 ms | 8.17 | 14/15 | 33741 | 104 | 14 | 14 | 56.5 |
| Male Free Model (2) | `8861982719771861728` | 725.6 ms | 8.27 | 12/13 | 34272 | 106 | 12 | 12 | 55.0 |
| Rarr Ura | `2907990081993398625` | 784.0 ms | 8.76 | 19/20 | 36251 | 143 | 19 | 19 | 79.0 |
| **Serika10th** | `7519101516443427808` | **1459.4 ms** | 16.40 | **90/34** | 50940 | 189 | **90** | 33 | **152.0** |
| siesta | `6346838305366110180` | 797.8 ms | 8.48 | 18/19 | 49495 | 149 | 18 | 18 | 88.2 |
| Tsukimoto Rei | `1671762933147905481` | 781.1 ms | 10.84 | 13/14 | 51829 | 83 | 13 | 13 | 69.0 |
| Yellow (Male Free Model) | `2531419525577818593` | 732.6 ms | 9.30 | 13/14 | 35455 | 105 | 13 | 13 | 67.2 |
| Zane | `6526036773750884460` | 789.4 ms | 9.48 | 15/16 | 32172 | 130 | 15 | 15 | 74.0 |

Referencias ya aprobadas por el admin (mismo método): Sierra
`1017081504982463872` = 663.6 ms / 7.7 MB / 30171 tris / 16 draws / 61 MB tex;
ALLMIND `1747537329115334711` ≈ similar (9.4 MB).

## Lectura para el veredicto

1. **Serika10th es el outlier absoluto**: 90 draw calls (6-7x el resto), 1.46 s
   de carga, 152 MB de texturas y 83 meshes. Si el admin lo quiere en el
   elenco, exige optimización previa (fusión de mallas/atlasing) o solo
   apariciones puntuales NO simultáneas con otros VRM. Recomendación ALFA:
   descartarlo del elenco base.
2. **Kaori y siesta** son los siguientes en coste (59k/49k tris, 19 draws,
   94/88 MB tex): asumibles como personajes de diálogo (1 simultáneo), no como
   NPCs simultáneos.
3. El resto (12-19 draws, 55-77 MB tex) es homogéneo y asumible con el
   presupuesto de la propuesta B (abajo).
4. `(sin metadatos)` `7844655845838998885`: carga bien y su coste es normal,
   pero sigue sin trazabilidad de origen → candidato natural a descarte salvo
   rescate explícito.
5. Alan `3930719021866106395`: sigue **sin ficha de licencia** (ver
   TRIAGE-2026-12-07.md): si el veredicto visual es positivo, resolver
   licencia antes de usarlo.

## Cómo hacer el veredicto en la máquina del admin

```sh
tools/build_harnesses.sh            # compila vrm_viewer y vrm_metrics
./build/vrm_viewer --snap /tmp/snaps            # TODOS los de assets/characters
# revisar /tmp/snaps con colores correctos y decidir QUEDA/DESCARTADO por modelo
./build/vrm_metrics assets/characters/<id>.vrm  # coste por modelo en GL real
```

## Proceso correcto de medicion en sandbox (hallazgo de esta sesion)

- **Un modelo por proceso para metricas de texturas**: RLSW tiene un tope por
  proceso (~128 objetos de textura); a partir de ~5 modelos en el mismo
  proceso las subidas fallan ("TEXTURE: Failed to load texture") y se miden
  "0 texturas" falsas. `vrm_metrics` toma un modelo por invocación por esto.
- **Temporales de /tmp por PID**: `vrm_loader.h` ahora escribe
  `/tmp/1th_vrm_<pid>_<modelo>.glb` (antes dos procesos que cargaban el mismo
  modelo colisionaban y uno leia un temporal truncado → fallo de carga
  intermitente, reproducido con `vrm_metrics` + `vrm_viewer` en paralelo).
  En juego (1 proceso, 1 hilo de carga) el problema no se daba, pero afectaba
  a las herramientas en paralelo.

## Hallazgos A6 aplicados al juego (además del paquete)

- **El juego cargaba SIEMPRE los VRM completos de `assets/characters/`
  (7-16 MB gzip cada uno) aunque existen optimizados en `assets/characters_opt/`
  que nadie referenciaba.** Ahora `portrait.c` prefiere
  `characters_opt/<id>__lo16000.vrm` (fallback `__lo6000`, fallback original).
  Medición sandbox (Sierra): 663.6 ms original → 307.7 ms lo16000 → 107.1 ms
  lo6000 (**2.2x-6.2x**); texturas 61 → 37 → 6.2 MB.
- **Precarga de retratos al iniciar escena de diálogo** (`dialog_ui.c`):
  los VRM se cargan fuera del primer frame del diálogo, no a mitad de la
  conversación.
- **Instrumentación**: `LoadPortraitVrm` registra en el log el coste real de
  cada carga (`Portrait: <nombre> (<ruta) cargado en N ms`) para el triage del
  admin con GL.
- **Animación**: el horneado de un clip cuesta ~11 ms y 1.9 MB por retrato, y
  UpdateModelAnimation mueve 67-189 transforms/frame por retrato animado. El
  coste por frame NO escala con la complejidad del modelo; escala con huesos.
  Recomendación: máx 2 retratos animados simultáneos (ya es el caso: panel de
  diálogo), mantener estáticos los del HUD (ya lo están).
