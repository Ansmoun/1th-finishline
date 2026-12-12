# ORDEN ALFA — 2026-12-12 [C] — Demandas del admin organizadas (sustituye a [B])

## Sesión: 7 horas 30 minutos de trabajo efectivo

SESIÓN ACTIVA. Reloj corriendo; la ÚNICA condición de parada es el reloj.
**PROHIBIDO PARAR ANTES DE HORA BAJO NINGUNA CIRCUNSTANCIA**: la jornada
termina SOLO cuando se cumplan las 7 h 30 m. Cualquier intento de parar,
pausar o "esperar instrucciones" antes de esa hora es UN ERROR. Si
cumples todos los objetivos y sobra tiempo, NO pidas permiso ni te
detengas: propón y ejecuta tus PROPIOS objetivos adicionales (pulido,
tests, mejoras de tu territorio) hasta que el reloj llegue al final de
la jornada.
Commit + push cada 20 minutos como máximo (WIP vale, commits en español,
directo a `main`). Prohibido sleeps largos (proceso en background + poll
cada 5-15 s). Máximo 20 llamadas de análisis de imagen POR RESPUESTA; el
resto de verificación, numérica o con los harness del repo. Sin secretos
ni recursos públicos jamás.

## Entorno: verificar ANTES DE EMPEZAR (sin esto NO se empieza)

`git pull --rebase`; raylib compilada; `build.sh PLATFORM_MEMORY` con
**0 warnings**; smoke 25 s (**exit 124**); batería de tests de CI
**verde**. Si no está verde, arreglar primero y reportarlo en la ENTREGA.

## Las demandas del admin, organizadas (18 en total, ninguna se pierde)

### Tanda 0 — Quick wins (~1 h, hazlas primero, una por commit)

1. **Pausa: pausar TODO el juego** — hoy solo congela el coche jugador;
   tráfico/rivales/clima/relor siguen. Que el estado de pausa detenga
   todo update del mundo.
   - Aceptación: en pausa, sondas de posición de tráfico/rival y reloj
     de clima CONGELADOS (test que compara 2 frames).
2. **Pausa: 2 pies de página superpuestos** — fallo gráfico en el menú
   de pausa; quedar UNO.
   - Aceptación: captura + conteo de líneas del footer = 1 (sonda de
     texto dibujado, no a ojo).
3. **Rival: elegir coche o aleatorio** — en carrera contra rivales,
   selector del coche del rival (del catálogo) + opción ALEATORIO.
   - Aceptación: la elección persiste y el rival arranca con ese modelo
     (sonda del id en `RivalCarStart`); ALEATORIO cambia entre partidas.

### Hito 1 — Físicas de drift y manejo: mejor game feel posible (NÚCLEO)

El admin: "determinar qué físicas son falsas en exceso y buscar el mejor
game feel posible", y "el drift anula la tracción, cosa que no es así ni
en los juegos ni en la vida real".

- Primero AUDITORÍA documentada: lista de comportamiento actual
  (`car.c`) marcado como falso en exceso, con la referencia de cómo
  funciona de verdad (drift = tracción parcial conservada, transferencia
  de peso, contra-volante recupera control; NO un interruptor de
  tracción on/off). Cada falsedad con su fix propuesto.
- Aplicar los fixes con la mayor ganancia de feel por riesgo. Es juego
  arcade: el objetivo es que SE SIENTA bien, no simulación.
- Efectos de cámara al servicio del feel (inclinación en curva, FOV con
  velocidad, kick en contacto) coordinados con el Hito 2.

- Aceptación: (a) documento de auditoría falsedad→fix en la ENTREGA;
  (b) A/B numérico del comportamiento de drift antes/después (curvas de
  velocidad/ángulo por sonda, mismo circuito); (c) drift NO corta la
  tracción a cero: durante derrape el coche sigue acelerable y
  recuperable (test de la curva de tracción vs ángulo).

### Hito 2 — Cámaras: presets + editor

- Presets: perseguida (la actual), capó, parachoques, y las que el
  feel pida (lejanía arcade, cinematica). Ciclo con una tecla, persisted
  por partida.
- Editor de cámara: modificar altura, posición (distancia/lateral) y
  ángulo (picada) de la cámara perseguida, con preview en vivo y
  valores persistidos en save.

- Aceptación: (a) los presets renderizan y se ciclan en juego (sonda de
  posición/orientación de cámara por preset); (b) los 3 parámetros del
  editor cambian la vista de forma medible (A/B de matriz de cámara) y
  sobreviven reinicio; (c) `uisnap`/HUD sin solapes con ninguna cámara.

### Hito 3 — Arranque por revoluciones + HUD vivo

- **Semáforo y arranque perfecto según revoluciones**: cuenta atrás con
  semáforo; largada PERFECTA si aceleras en la ventana de revoluciones
  correcta (bonificación), quemada si aceleras antes (penalización).
  Investigar el estándar del género (burnout/launch) y aplicarlo.
- **HUD dinámico según velocidad/inclinación**: investigar referencias
  (NFS/U2, Wangan) y jugar creativo: micro-sacudidas con velocidad,
  inclinación con G laterales, respiración con nitro. SUTIL: nada que
  impida leer el HUD.

- Aceptación: (a) semáforo visible con estados verificables (sonda de
  fase) y largada perfecta/quemada determinadas por la ventana de
  revs (test); (b) el HUD se transforma con velocidad/inclinación (A/B
  numérico de la geometría HUD a 2 velocidades); (c) legibilidad
  verificada (uisnap + capturas).

### Hito 4 — Ghost de contrarreloj + modos de carrera REALES

- **Ghost**: hoy es replay genérico (`track.c`). Que sea la SILUETA del
  coche que hizo la marca, A COLOR, y que se vuelva progresivamente
  MÁS TRANSPARENTE cuanto más cerca esté el jugador (nunca estorbar).
- **Modos de carrera reales**: hoy "casi de adornos y completamente
  buggeados". Reproducir cada modo, armar la matriz modo→bug→fix, y
  dejar cada modo COMPLETABLE de principio a fin con reglas que se
  entienden y resultado que se premia.

- Aceptación: (a) ghost con silueta del coche correcto y transparencia
  creciente por proximidad (A/B de alpha vs distancia, medido); (b)
  matriz de modos con estado antes/después; (c) un run completo por
  modo sin crash y con resultado abonado; (d) regresiones de modos
  verdes.

### Hito 5 — IA rival: investigar, luego aplicar

- FASE 1 (obligatoria): investigación documentada de recursos y
  ejemplos — qué puede usar este motor (trazada del rival, waypoints,
  rivales.txt existente), y 2-3 referencias de cómo lo resuelven juegos
  arcade (racing lines, catch-up, errores por nivel). Documento en
  `ia-read/`.
- FASE 2: aplicar lo aprendido: rivales que siguen trazada legible,
  frenan anticipado de forma PERCIBIBLE, con errores según nivel y
  catch-up justo.

- Aceptación: (a) documento de investigación en `ia-read/`; (b)
  carrera de duelo completa en sondas: rival en trazada con separación
  coherente por nivel; (c) A/B del comportamiento antes/después.

### Hito 6 — Atmósfera y rendimiento (INVESTIGACIÓN + PARCHES SUGERIDOS)

Los archivos del mundo (`japon.c`, `track*.c`) están en la sesión
ACTIVA de BRAVO: NO los edites hoy. Para estos 5 puntos entrega
investigación + parches sugeridos en la ENTREGA; la coordinadora los
canaliza (o te transfiere el territorio en una siguiente sesión):

7. **Iluminación optimizada, niebla, lluvia y ambientación**: la lluvia
   existe pero es "fea e ilógica por la rapidez que viene y va".
   Investigar métodos baratos (fog por distancia, luz optimizada,
   lluvia persistente con transición) con costo en el presupuesto
   Celeron 847. **RECORDATORIO del admin: la niebla y la noche deben
   ser REALES, no decorado** — reflejarlo en el documento y en los
   parches sugeridos a BRAVO.
9. **Optimización de carga/descarga de mallas y objetos** (streaming).
10. **LOD + frustum culling**: no renderizar lo que la cámara no ve.

(MOVIDO A BRAVO por orden del admin: minimapa en torcs (#11), más
pistas de torcs (#12), aura transparente de árboles torcs (#16).)

### Hito 7 — Coches: partes y estadísticas + colisiones + pulido

- **Sistema de partes y estadísticas por coche**: según la lista de
  coches del catálogo, cada coche con stats base (velocidad, aceleración,
  manejo, peso...) y un catálogo de partes que MODIFIQUE esas stats de
  forma medible. Nada cosmético-disfrazado: cada parte cambia números
  verificables.
- **Colisiones más precisas**: reproducir la imprecisión actual
  (casos concretos), diagnosticar y mejorar; test de regresión por caso.
- **Humo ligero** de drift (barato, presupuesto Celeron).
- **Vinilos optimizados**: al mover el vinilo va entrecortado —
  perfilar la causa (redraw completo, textura regenerada por frame) y
  dejarlo fluido (medición de frame time A/B).

- **Aceptación**: (a) stats base + deltas por parte verificables por
  test y visibles en taller; (b) matriz de casos de colisión antes/
  después; (c) frame time del editor de vinilos antes/después (números);
  (d) humo visible en drift por A/B con coste medido.

### Hito 8 — Daños: deformación de malla + desgaste y reparación

**OJO del admin (IMPORTANTE): esto SOLO cuando el sistema de físicas
(Hito 1) esté COMPLETAMENTE pulido.** Si al llegar aquí el Hito 1 no
está cerrado, primero se cierra el Hito 1.

- Deformación de malla LIGERA para daños del coche (impactos deforman
  la zona; barata, presupuesto Celeron).
- Desgaste de las partes del Hito 7 por uso + reparación en taller
  (economía y persistencia por coche).

- **Aceptación**: (a) impacto medido deforma la zona (sonda de vértices
  desplazados + captura) y es persistente durante la carrera; (b) ciclo
  desgaste→reparación con números (estado antes/después, coste) y
  persistencia en save; (c) frame time dentro de presupuesto.

### Hito 9 — Campeonato por puntos

Modo campeonato: varias carreras, tabla de puntos por posición,
clasificación general persistente, premio final. Reutiliza eventos/
modos existentes.

- **Aceptación**: campeonato completo jugable (>= 3 fechas), puntos
  correctos por test, clasificación sobrevive reinicio (save).

### Hito 10 — Sistema de cinemáticas

Sistema ligero de cinemáticas (cámara scripted sobre rutas: intro de
carrera, llegada, presentación de coche/trazada) reutilizable, con
reproductor data-driven (poses/rutas de cámara desde datos) y skip.

- **Aceptación**: (a) 2 cinemáticas de ejemplo reproducidas en juego
  (sonda de cámara keyframe a keyframe); (b) skip funcional; (c) sin
  solapes con HUD (uisnap) ni crash al saltar.

### Headlights (recordatorio del admin, integrado a tu front)

Los coches deben tener **faros reales**: investiga cómo lo simulaban
los juegos clásicos (cono de luz falso en el suelo, billboards/flare
aditivo, quad proyectado) y aplica lo que mejor siente con el
presupuesto Celeron, coordinado con la noche REAL. La parte del mundo
que recibe la luz va en los parches sugeridos a BRAVO (Hito 6 de
investigación).


13. **Opciones por secciones**: reorganizar el panel de OPCIONES en
    secciones (pantalla/audio/controles/juego/cámara...). Este SÍ es
    tuyo (`options.c`), hazlo cuando el reloj lo permita (después de la
    Tanda 0, antes del Hito 4 si vas bien de tiempo).
    - Aceptación: navegación por secciones con teclado, todas las
      opciones existentes alcanzables (matriz opción→sección), uisnap
      limpio.

## Orden de ejecución recomendado

Tanda 0 → Hito 1 (NÚCLEO, debe quedar COMPLETAMENTE pulido) → Hito 2 →
Hito 3 → Hito 4 → Hito 5 → Hito 7 (partes/stats/colisiones) → Hito 8
(daños, solo con Hito 1 pulido) → Hito 9 (campeonato) → Hito 10
(cinemáticas) → Hito 6 (investigación) / OPCIONES por secciones, según
reloj. La sesion NO alcanza para todo: el reloj manda y la ENTREGA
documenta lo alcanzado con los mismos criterios.

## Reglas sagradas (territorio — actualizado a esta orden)

- TUYOS HOY: `hud.c`, `menu.c`, `garage.c`, `vinyl.c`, `save.c`,
  `economy.c`, `anim_vrm.c`, `dialog.c`, `capitulos.c`, `main.c`,
  `audio_sys.c`, `options.c`, `eventos.c`, `qrsetup.c`, `select.c`,
  `rival*.c`, `duelo.c`, **`car.c`** (física de conducción pasa a ALFA
  por esta orden) y **`camera.c`** (cámaras pasan a ALFA), A-/H-/U-
  series.
- DE BRAVO, SESIÓN ACTIVA (PROHIBIDO editar hoy): `model.c`,
  `model_vd.c`, `tuning.c`, `parts.c`, `japon.c`, `track*.c`, `decor.c`,
  `pois.c`, `route.c`. Para los puntos 7/9/10/11/12/16: investigación y
  parches sugeridos, no edición directa.
- Interfaces entre agentes en `include/*.h`; peticiones a BRAVO van
  anotadas en la ENTREGA.
- No commitear assets binarios nuevos (REPO_PESO).

## Cierre

`ia-read/ENTREGA-ALFA-2026-12-12.md` con: qué se hizo por demanda
(enumerada igual que aquí), criterios de aceptación cumplidos (con
números/AB), la auditoría de físicas, el documento de investigación de
IA y de atmósfera, HEAD final y peticiones a BRAVO. TODO pusheado. Sin
entregable, la sesión cuenta como fallida.
