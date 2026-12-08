# ORDEN BRAVO — 2026-12-09 (mundo, física y coches)

Lee primero: `ia-read/Only-Coordinator.md` (reglas transversales),
`ia-read/REGLA-REFERENCIAS-PRODUCTOS-TERMINADOS.md` y
`ia-read/FEEDBACK-ADMIN-2026-12-08.md` (quejas del admin + veredictos).
Los criterios de aceptación de esta orden salen de ahí.

## Sesión
7 horas 30 minutos de trabajo efectivo. La única condición de parada es
el reloj; si te quedas sin objetivos, auto-impónlos coherentes con el
FEEDBACK y SIGUE. Commit + push cada 20 min máximo, commits en español,
push a `main`.

## Entorno y verificación previa
1. Actualiza tu clon de `Ansmoun/1th-finishline` (`main`).
2. Compila raylib si no lo tienes (`git clone --depth 1
   https://github.com/raysan5/raylib && cd raylib/src && make
   PLATFORM=PLATFORM_DESKTOP`).
3. `RAYLIB_BASE=<ruta> RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`
   sin warnings + smoke 25 s (exit 124) + batería de tests verde
   (lista de tests en `.github/workflows/ci.yml`). Sin verde NO empiezas.
4. Raylib compilada para tests: `bash tools/build_harnesses.sh` y
   `bash tools/build_tools.sh`.

## Orden operativa (prioridad estricta)

### 1. GEOMETRÍA REAL de carretera y barrera — MÁXIMA PRIORIDAD
El admin la fijó como prioridad absoluta, **alcance: TODAS las trazadas
de golpe**, no por trazada piloto.
- Barrera/guardarraya: reemplazar el sistema actual de quads con textura
  (`japon.c:5904+` y afines) por un **perfil 3D extruido a lo largo de
  la curva**: perfil W-beam (viga ondulada) + postes, siguiendo el
  peralte y la curvatura reales del ribbon. Nada de billboards ni
  "pngs cortados".
- Calzada: mantener el ribbon (ya es geometría con peralte) pero pintar
  **líneas centrales y bordes en geometría** (mallas finas con color/
  emissive propio), no en el PNG tileado; el PNG queda solo como
  asfalto base con variación por chunk.
- Referencias obligatorias: fotos reales de touge japonés (Usui, Myogi,
  Akagi, Haruna — Street View), y el guardarraya W-beam real (perfil
  medible). Documentar en la ENTREGA qué patrón tomaste de cada
  referencia.
- Criterio de aceptación: (a) en horquillas el W-beam sigue la curva sin
  facetarse (comparar cuerda vs arco, test numérico por segmento);
  (b) cero mallas de terreno atravesando la calzada (walktest por
  trazada: sampleo terreno vs road height, tolerancia 0); (c) build +
  smoke + tests verdes; (d) presupuesto de rendimiento no peor que hoy
  (medir fps chunk a chunk con el harness estándar).

### 2. Fixes baratos confirmados (hígalos antes de seguir con 3)
- **Llantas girando al revés**: `car.c:203` (`wheelSpin -= ...`) con la
  convención `+x adelante`; verificar el signo correcto con la rotación
  de `model.c:632` y corregir. A/B visual (2 capturas antes/después
  analizadas + confirmación numérica del signo vs velocidad).
- **Árboles al revés**: carga de GLB Kenney en `decor.c` (sospecha:
  conversión Y-up/Z-up). Corregir y validar con 1 captura analizada.
- **Niebla/noche invisibles**: existen (`japon.c:296, 2744`) pero el
  default es tarde clara 15h con fogDist completo. Cambiar defaults
  para que la progresión horaria y la niebla se PERCIBAN (sin volver a
  la noche perpetua que el admin ya rechazó), y exponer hora/clima para
  la futura carrera rápida (API en `include/`, sin tocar `main.c`).
- **Peralte no perceptible**: subir amplitud en horquillas (Japón real
  lo tiene: más alto por fuera de la curva). A/B numérico de delta de
  altura por sección + 1 captura.
- **Descartar habitantes (peatones)**: fuera del juego. El tráfico se
  queda (se pule más adelante, no en esta sesión salvo que sobre tiempo).

### 3. Suspensión real (A3 del FEEDBACK)
- Modelo quarter-car por eje (muelle + amortiguador + límite de
  recorrido), excitado por peralte/imperfecciones ya horneadas,
  transferencia de carga y crestas. El visual (carrocería y ruedas
  independientes) sale del modelo.
- Criterio: respuesta medible a un desnivel estándar (frecuencia y
  asentamiento del oscilador, test numérico) + el coche ya no está
  "pegado al suelo" en crestas (2 capturas A/B).

### 4. Física de drift y frenada (A1-A2-A4 del FEEDBACK)
- Reescribir el bloque drift (`car.c:266-300+`) como equilibrio
  continuo: par de alineación que desaparece bajo potencia sostenida,
  volante amplio en drift, tracción proyectada según ángulo de deriva.
  Objetivo: drift sostenible a 30-45° con contra-volante, siguiendo una
  trayectoria, sin gate binaria.
- Frenada: la ganancia de giro debe venir de la carga delantera
  instantánea (trail-braking permitido), no solo de `vx`.
- Transmisión: añadir `driveAxle` (R/F/A) al spec y comportamiento
  distinto RWD (power-over), AWD (sobrepotencia + técnica), FWD (flick).
- **Referencias obligatorias**: cómo lo resuelven Assetto Corsa /
  rFactor (documentación de modelo de neumático), Ridge Racer / Initial
  D Arcade (drift arcade legible). Documentar el patrón tomado.
- Criterio: telemetría numérica (beta, yawRate, slip trasero) en 3
  curvas tipo, con y sin potencia; el coche NO se endereza al acelerar
  en drift asentado. Sin A/B, no cuenta como hecho.
- Nota: el dinero por drift (A5) es de ALFA (`economy.c`), no lo toques.

### 5. Si sobra tiempo (auto-objetivos, en este orden)
- Pulido del trancón de barreras / props (C2), composición del mundo
  (C4) con puntos de interés fotográficos.
- QA per-car (E1/E2): BRZ (interior, vidrio, piezas) y BMW
  (Z-fighting en llantas, `BakeWheel` en `tuning.c`).

## Reglas sagradas
NO tocar: `hud.c`, `menu.c`, `garage.c`, `vinyl.c`, `save.c`,
`economy.c`, `anim_vrm.c`, `dialog.c`, `capitulos.c`, `main.c`,
`audio_sys.c` (territorio ALFA). Para el minimapa: si necesitas la
polilínea de trazada disponible, expón la API en `include/*.h`
pública y documenta en la ENTREGA; el dibujo es de ALFA.

## Análisis de imagen
Máximo 20 llamadas por respuesta; resto con numpy/PIL o harness numérico.

## Cierre
Escribe `ia-read/ENTREGA-BRAVO-2026-12-09.md` (hitos, criterios
cumplidos con evidencia, HEAD final) y deja TODO pusheado en `main`.
