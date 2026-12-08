# FEEDBACK DE PRUEBA DEL ADMIN — 2026-12-08

Fuente: sesión de prueba del admin sobre el estado actual de `main`
(commit `9176373`, árbol idéntico al merge verificado de BRAVO+ALFA;
el aligerado no tocó código). Este documento analiza cada queja contra
el código real, la clasifica y propone arreglo. Ningún fix está hecho aún.

**Advertencia transversal**: varios sistemas que el admin reporta como
"no existen" SÍ existen en código (ciclo día/noche M5, peralte B4/#27,
lluvia M12, drift-hold B7/#29). El problema real es que **no son
perceptibles ni alcanzables jugando**. Clasificación usada:
`[BUG]` confirmado en código · `[INVISIBLE]` implementado pero no
perceptible/accesible · `[FALTANTE]` no existe · `[A-INVESTIGAR]`.

---

## A. CONDUCCIÓN — prioridad máxima (P0)

### A1. El drift no es una herramienta del jugador [BUG]
- **Síntoma**: al driftear, acelerar endereza el coche automáticamente;
  solo desliza hacia adelante. Imposible seguir una trayectoria.
- **Diagnóstico** (`src/car.c`):
  - `driftHold` (car.c:266-278) suelta agarre trasero bajo potencia, pero
    su gate exige `betaDrift > 0.10` y lo corta en `betaDrift > 0.55`:
    fuera de esa ventana estrecha, el par de alineación del salvavidas
    (car.c:380-387, `CAR_SPIN_GAIN`) endereza el coche con fuerza total.
  - El assist de dirección (car.c:279-300) clampea `steerEff` a la
    banda `velAligned ± assistR`: el volante del jugador pelea contra un
    clamp que apunta a la dirección de la velocidad, no a la trayectoria
    deseada. En drift el jugador no puede "apuntar" la nariz del coche.
  - `FyR *= 1 - CAR_DRIFT_HOLD_GRIP * driftHold` (car.c:323) reduce
    agarre trasero, pero `Fx` (tracción) sigue empujando en el eje del
    coche: con beta pequeño el empuje mata el ángulo de deriva.
- **Causa raíz**: el drift se modeló como un "modo" con gate binaria
  (beta en ventana + acelerador) en vez de física continua. Al acelerar
  fuera de la ventana gana la alineación, y dentro de la ventana el
  ángulo se sostiene pero la trayectoria no es controlable (no hay
  equilibrio empuje/giro que el jugador module con acelerador + volante).
- **Propuesta**: reescribir el bloque de drift como equilibrio continuo:
  1. El par de alineación debe escalar con el deslizamiento trasero y
     desaparecer por completo bajo potencia sostenida (no gate binaria).
  2. El clamp de dirección debe ampliarse con el ángulo de deriva real
     (permitir ángulos grandes de volante en drift, no banda estrecha).
  3. La tracción en drift debe proyectar fuerza según el ángulo de
     deriva (el coche avanza hacia donde apuntan las ruedas + deriva),
     para que acelerar MÁS abra el ángulo y soltarlo lo cierre.
  4. Eliminar/retocar el salvavidas anti-trompo para que entre solo
     pasado ~60° (evitar donut sin matar el drift a 30-45°).
- **A4 (transmisión)**: hoy no hay diferencia AWD/RWD/FWD en el modelo
  (`Fx` es un único eje de empuje). Añadir al spec (`sp`): `driveAxle`
  (R/F/A) y reparto de empuje; el drift nace distinto: RWD = power-over
  (lo que ya intenta driftHold), AWD = sobrepotencia con técnica (freno +
  acelerador, trasero más cargado), FWD = flick/freno de mano apenas.

### A2. Frenar no mejora el giro en el momento correcto [BUG]
- **Síntoma**: la mejora de giro aparece al SOLTAR todas las teclas, no
  mientras se frena.
- **Diagnóstico**: la transferencia de carga sí existe (car.c:236-238,
  `transfer` con `cgHeight`) y frenar sube `loadFront` → más agarre
  delantero real. Pero el giro perceptible lo domina el assist
  (car.c:282-287): `assistR = atan(wheelBase*g*tireD/(vx*vx))` crece al
  caer `vx` — y el freno baja `vx` con retardo del integrador, mientras
  que soltar el acelerador baja `vx` de forma continua. Además, la gate
  del drift excluye freno (`hb <= 0.0f`, y freno ≠ hb) así que la
  técnica clásica freno+giro (trail braking) no tiene soporte.
- **Propuesta**: (1) hacer la ganancia de giro función directa de la
  carga delantera instantánea (ya calculada) en vez de solo `vx`;
  (2) permitir `driftHold`/soltado de trasero también con freno parcial
  (trail-braking) con una constante propia.

### A3. Suspensión inerte [FALTANTE]
- **Síntoma**: el coche está pegado al suelo; cero respuesta a
  desniveles, tracción o carga.
- **Diagnóstico** (`src/car.c`): no hay dinámica vertical ni muelles.
  Solo inclinaciones VISUALES: `rollTarget` (car.c:485) y pitch, a partir
  de `accelLocal`. La posición vertical se pega al sampler del terreno.
- **Propuesta**: modelo quarter-car por eje (2 osciladores: front/rear,
  muelle + amortiguador + límite de recorrido), excitado por (a) el
  peralte/imperfecciones ya horneadas (japon.c:819-910), (b) la
  transferencia de carga ya calculada, (c) aterrizajes de crestas.
  El visual (carrocería + ruedas por separado) sale gratis del modelo.
  Moderado en esfuerzo, altísimo en sensación.

### A5. Regla de diseño: el drift NO debe dar dinero [BUG de economía]
- Hoy `Economy_DriftPending()` paga drift en cualquier modo.
- **Propuesta**: pagar puntos de drift SOLO en modo/evento drift. En
  carreras normales el drift queda como herramienta (y descalifica o
  penaliza tiempo si se abusa, decisión del admin).

---

## B. PERSONALIZACIÓN — P1

### B1. La pintura tiñe TODO el coche [BUG confirmado]
- **Síntoma**: tiñe cartelería, líneas de contorno, luces y ruedas.
- **Diagnóstico** (`src/model.c:390` `ApplyTint`, y `src/tuning.c:342-356`):
  el criterio de tinte es "material con textura albedo" → tiñe cualquier
  material que tenga textura, incluidos decals, luces y llantas.
- **Propuesta**: etiquetado de materiales por nombre/convención en el
  GLB (body-paint vs glass vs light vs decal vs wheel). Tint SOLO
  body-paint; vidrio con tinte translúcido propio; luces y decals
  intocables. Requiere una pasada del pipeline de coches marcando
  materiales (o heurística por nombre de material si ya lo traen).

### B2. Vinilos rotos [BUG / A-INVESTIGAR]
- **Síntoma**: el vinilo del jugador no aparece en ninguna parte; debería
  verse por defecto en el costado que el jugador mira.
- **Diagnóstico**: el pipeline existe (bake `tools/cars/vinyl_snap.c`,
  aplicación `src/model.c:1096` `ModelApplyVinyl`, restore al cargar
  `model.c:676`). El reporte del admin indica que el bake/restore no
  llega al modelo visible en el juego normal. A investigar: si el vinilo
  se aplica solo por la ruta del garage y no al modelo de carrera, o si
  el bake falla silenciosamente (el test `vinyl_test`/CI pasa con los
  14 coches, pero quizá con vinilos de prueba, no con el del jugador).
- **Propuesta**: (1) reproducir: seleccionar vinilo en garage → carrera →
  ¿aparece?; (2) default: si el jugador tiene vinilo guardado, aplicarlo
  por defecto en el lateral visible al entrar al garage; (3) vista
  previa giratoria en el selector.

### B3. Rines: sistema no funcional [BUG]
- **Síntoma**: no hay más rines ni alternancia entre modelos.
- **Diagnóstico**: `ModelRimBuildMesh` (tuning.c:419) genera rines
  procedurales por estilo, y `wheeltest` (CI) valida 14 coches x 8 sets.
  El fallo está en la UI/estado: la selección no cambia el rin efectivo
  del coche del jugador (o el catálogo no está expuesto). A investigar
  la ruta garage → `tuning.style` → bake.

### B4. Alerones malos [FALTANTE]
- **Síntoma**: parecen hechos a mano, no se acoplan a la carrocería.
- **Diagnóstico**: los spoilers son meshes genéricos anclados con offsets
  fijos (tuning.c:203-217, colores `kSpoilerCols`); no hay anclaje por
  carrocería.
- **Propuesta**: anclaje por coche (punto de anclaje medido del GLB,
  como ya se mide `dia/wid` de rueda en tuning.c:262) + 3-4 diseños
  serios (ducktail, GT wing, lip) modelados de una vez, no placeholders.

---

## C. MUNDO Y TRAZADA — P1

### C1. La malla de la montaña atraviesa la carretera [BUG]
- Diagnóstico a hacer: colisión terreno-carretera en los chunks (el
  terreno LOD acompaña el peralte según japon.c:6131, pero hay puntos
  donde el LOD1/2 domina la malla). Reproducir por trazada y corregir
  con muestreo del ribbon al generar terreno.

### C2. Bug gráfico del "trancón de barreras" [BUG, reproducir]
- Barreras apiladas/mal instanciadas. A investigar el instanciador de
  props (decor.c / pois.c): probable instancia con offset incorrecto o
  LOD que no descarta.

### C3. La carretera es "un png girando" [FALTANTE de calidad]
- El ribbon usa una textura repetida con offset; sin marcas pintadas en
  geometría, sin variación por chunk, sin desgaste.
- **Propuesta**: atlas de asfalto con banda pintada + variación por
  chunk (ya hay sistema de chunks); añadir línea central discontinua y
  bordes en la geometría del ribbon (2 mallas extra o UV animadas no
  uniformes). Es el cambio visual con mejor relación esfuerzo/impacto.

### C4. Mundo vacío, composición mala [FALTANTE]
- Los props existen (B1-B7 de BRAVO) pero la composición no convence.
- **Propuesta**: pasar de "rellenar con props" a componer por vista:
  puntos de interés fotográficos (curva famosa + árbol + valla), densidad
  creciente cerca de la vía, silencio visual en crestas. Alinear con el
  admin qué trazadas priorizar.

### C5. "Siempre es de día" [INVISIBLE]
- **Diagnóstico**: el ciclo día/noche EXISTE (japon.c:319-328, 2647:
  8 paradas horarias, noche fija tras 21:00). La hora de inicio y la
  progresión hacen que una partida corta sea siempre de día. Además el
  admin ya rechazó antes la "noche perpetua" como base.
- **Propuesta**: (1) permitir elegir hora en carrera rápida; (2) que la
  progresión horaria avance de forma perceptible (1 min juego = 1 h real
  aprox.); (3) re-verificar la iluminación nocturna: faros del coche
  proyectando, luminarias, glow de ventanas (ya hay alpha de ventana
  glow en japon.c:119).

### C6. "No note inclinación en ninguna trazada" [INVISIBLE]
- **Diagnóstico**: el peralte transversal existe (japon.c:819-910,
  antisimétrico, rampa a 0 fuera de calzada) y el terreno lo acompaña
  (japon.c:6131), pero es sutil o no está en las secciones que probó.
- **Propuesta**: subir amplitud en horquillas (medir con A/B numérico
  como el estándar BRAVO: captura + delta) y validar con la suspensión
  de A3 (el peralte recién se "siente" cuando el coche lo responde).

### C7. Nombres de secciones poco descriptivos + trazada invisible [FALTANTE]
- **Propuesta**: nombrar las secciones por hitos reales de Gunma
  (Usui, Myogi, Akagi, Haruna — coherente con el lore del juego) y
  pintar la trazada completa en el minimapa/world map con progreso.

### C8. Minimapa inútil [BUG de diseño]
- **Síntoma**: mismo mapa pequeño para trazadas distintas, no muestra la
  ruta, tapa pantalla sin dar información.
- **Diagnóstico** (`src/hud.c:494-565,740`): en Japon el minimapa delega
  en `JaponDebugMinimapDraw` — literalmente el mapa de DEBUG pintado a
  tamaño fijo 220 px, sin ruta, sin orientación.
- **Propuesta**: minimapa rotativo centrado en el coche (norte dinámico),
  trazada completa dibujada con el tramo próximo resaltado, tamaño
  configurable, y GPS con la próxima curva (icono de curva + distancia).
  Fuente de datos: el ribbon ya tiene la polilínea de la trazada.

---

## D. HUD / UI — P2

### D1. El tutorial sigue apareciendo [BUG]
- El flag existe y se persiste (tutorial.c:69, save con regla #32). Si
  reaparece: o el flag se guarda en un slot que no es el activo, o se
  muestra por capítulo ignorando el flag. Reproducir y arreglar.

### D2. Indicador de drift enorme y superpuesto [BUG visual]
- `hud.c:282-289` bloque drift. Reducir, reposicionar (cerca del coche o
  en el cluster), escalar con resolución.

### D3. Cluster básico de números [FALTANTE]
- **Propuesta**: cluster digital estilo LFA (tacómetro circular central,
  velocidad grande, marchas con shift-light) renderizado en textura;
  opción de elegir entre 2-3 estilos (analógico, digital, minimal) en
  opciones. Es ALFA-domain (hud.c).

---

## E. CALIDAD DE MODELOS DE COCHE — P1

### E1. Coches malos: BRZ (interior ausente, vidrio gris, piezas), otros
- El Ferrari Italia y el Porsche salieron bien → el pipeline funciona,
  la calidad depende del GLB origen y de sus materiales.
- **Propuesta**: auditoría visual per-car (el pipeline `cars_sr` de
  verificación ya hace capturas); para los malos: arreglar materiales de
  vidrio (transparencia/negro), añadir interior simple (volante + salpicadero
  low-poly), completar piezas faltantes. Definir un checklist de
  aceptación por coche (vidrio, interior, luces, ruedas, bajo).

### E2. BMW: Z-fighting en las llantas [BUG]
- Superposición de meshes del rin/llanta en el GLB o en el bake de
  rines (`BakeWheel`, tuning.c:305). Corregir offset del disco o
  descartar la malla del rin original cuando se usa `ModelRimBuildMesh`.

---

## F. ESTRUCTURA DE JUEGO — P1

### F1. Sistema de eventos (NO historia) [FALTANTE]
- Existe un esqueleto (`src/eventos.c`, `include/eventos.h:54` exclusión
  mutua de modos A2/#16), pero no un sistema de eventos jugable.
- **Propuesta**: eventos = plantilla (modo + trazada + hora + clima +
  tráfico + rivales + requisitos + recompensa) instanciables y
  encadenables en tablón/lista. Sin narrativa. El modo historia ya
  existe por su cuenta (capitulos.c) — separar claramente.

### F2. Carrera rápida configurable [FALTANTE]
- **Propuesta**: pantalla de setup con: modo de carrera (sprint, duelo,
  time attack, drift, tráfico), trazada + sentido, coche propio, clima
  (seco/lluvia/hora del día), tráfico (off/ligero/denso), rival
  (elección de coche y nivel). Todo esto YA existe como sistemas sueltos
  (clima JaponSetRainAuto, tráfico, duelo, modos): la carrera rápida es
  principalmente una pantalla que los componga.

---

## G. PLAN DE TRABAJO PROPUESTO (por tandas)

| Tanda | Contenido | Por qué primero |
|---|---|---|
| 1 | A1-A2-A4 (drift + frenada + transmisión) + A5 (economía drift) | Núcleo del juego: si conducir no es satisfactorio, nada más importa |
| 2 | C8 (minimapa con trazada) + C5 (noche visible) + C6 (peralte perceptible) | Existe código; hacerlo perceptible es barato y cambia la percepción |
| 3 | A3 (suspensión) + C1 (malla atravesando carretera) | Sensación física y pulido del mundo |
| 4 | B1 (tinte por material) + B2/B3 (vinilos y rines) | Personalización creíble |
| 5 | F1+F2 (eventos + carrera rápida) | Componen lo existente en juego real |
| 6 | C3 (carretera con geometría) + C4 (composición) + E1/E2 (coches) | Pulido visual |
| 7 | D1-D3 (HUD: tutorial, indicador drift, cluster LFA) + B4 (alerones) | Pulido final |

Cada tanda con su criterio de aceptación y A/B numérico estándar del
repo. El orden exacto y el alcance lo decide el admin.

## I. VEREDICTOS DEL ADMIN — sesión 2026-12-08 (2ª ronda de feedback)

Nueva ronda de prueba del admin (mismo build). Hallazgos verificados en
código tras esta ronda:

- **Llantas giran al revés**: `car.c:203` (`wheelSpin -= wheelOmega*dt`)
  con convención `+x adelante` produce giro invertido; validar signo en
  A/B y corregir (una línea, pero con verificación visual).
- **Niebla/noche "no existen"**: existen pero los DEFAULTS las esconden
  (`japon.c:326-327`: tarde clara 15h con fogDist completo). Patrón
  repetido: sistemas implementados, defaults invisibles. Los defaults
  deben cambiar junto con la carrera rápida (elección de hora/clima).
- **Árboles al revés**: sospechoso = conversión Y-up/Z-up en la carga de
  GLB de Kenney (`decor.c`). Localizar y corregir.
- **Distribución de árboles**: mala (siembra uniforme); pasar a
  composición por vista (C4).

Decisiones tomadas por el admin (vínculo con las secciones anteriores):

1. **C3 (carretera/barrera geometría real): MÁXIMA PRIORIDAD y alcance
   "todas las trazadas de golpe".** Reescribir el generador de chunks:
   barrera/guardarraya como perfil 3D extruido a lo largo de la curva
   (W-beam + postes, siguiendo el peralte) y líneas de la calzada
   pintadas en geometría, no en el PNG tileado. Fuera trucos de quads
   con textura (`japon.c:5904+`).
2. **Tráfico/habitantes: descartar los habitantes (peatones) ya;**
   el tráfico se pule después con modelos CC0 nuevos conservando la
   lógica de marcha M7xM12.
3. **Assets OpenGameArt autorizados** (la petición convencional estaba
   bloqueada): música CC-BY aceptada con atribución en LICENSES.md
   (CI ya lo verifica; CC0 preferido cuando exista). Modelos 3D de OGA
   en general NO; 2D sí es útil (menús/HUD/texturas).
4. **Catálogo de modos a crear** (extiende F1/F2): Circuito, Sprint,
   Contrarreloj, Checkpoint de velocidad, SP-VS (duelos tipo Canyon),
   Drift. Y carrera rápida que componga modo + trazada + coche +
   clima/hora + tráfico + rival.
5. **Estética UI elegida: arcade años 2000** (era Initial-D dorada):
   bordes duros, gradientes, itálicas agresivas, para menús, logo,
   fuente, HUD y cluster. Coordinación BRAVO/ALFA pendiente de definir
   (menu.c/hud.c son de ALFA).
6. **Inclinación/peralte**: el admin no lo notó; Japón real sí lo tiene
   (más alto fuera de la curva, más bajo dentro). Subir amplitud en
   horquillas y validar con A/B + suspensión (A3/C6).

El plan de tandas de la sección G se reordena: la tanda 1 pasa a ser
el punto 1 de esta lista (geometría real de carretera/barrera en todas
las trazadas) + fixes baratos de esta ronda (llantas, árboles).

1. ¿Qué trazada(s) probaste? Para reproducir C1/C2/C6 en los mismos
   puntos (los nombres de sección en juego no describen el lugar — C7).
2. ¿El dinero por drift debe desaparecer por completo fuera del modo
   drift, o solo bajar drásticamente? (A5)
3. Para el cluster: ¿estilo LFA único o selector de estilos? (D3)
4. ¿Priorizamos la carrera rápida (F2) antes del pulido de física, o la
   física manda? (La propuesta de arriba pone física primero.)
