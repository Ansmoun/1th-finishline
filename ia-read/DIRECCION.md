# DIRECCIÓN del juego — la verdad sobre QUÉ es este producto

Este documento fija la **dirección final del juego** y las **políticas de
trabajo** decididas por el administrador. Ningún documento viejo (hojas de
ruta, informes) puede interpretarse en contra de lo que se dice aquí.
Orden de mando único (2026-12-05): **órdenes del administrador en
conversación directa > DIRECCION (este documento) > PRIMORDIAL > handovers
vigentes > documentos de rol > cualquier otro doc**; ante un choque manda
el de mayor rango, y nadie puede "enmendar" a uno de rango superior.
Última actualización: 2026-12-05.

## 1. Identidad del producto (lo que define al juego)

El juego se define por TRES pilares, en este orden de importancia:

1. **Personalización extrema** — es el LOGO del juego. Presets de coche,
   piezas visuales, vinilos/pegatinas propias (PNG del usuario compuestos en
   CPU). El jugador debe poder hacer SU coche.
2. **Modo historia profundo** — la mayoría de los juegos de carreras tienen
   historias mediocres; este NO debe ser uno de ellos. La progresión
   (dinero, coches, piezas, eventos) debe servir a una narrativa real.
3. **Tuning extremo + corre en casi cualquier máquina** — física ajustable
   por piezas y specs, presupuesto Celeron 847 (C puro + raylib, cero PBR,
   cero postproceso).

Toda decisión de diseño se valida contra estos tres pilares. Si una feature
no sirve a ninguno, es candidata a descarte.

## 1bis. Visión del producto final — CONSTANCIA del administrador (2026-12-04)

Respuestas literales (parafraseadas al mínimo) del administrador sobre cómo
ve el juego terminado. Esta sección es la referencia máxima de diseño: los
pilares de §1 se interpretan a través de esto.

### Historia: episódica + sandbox con eventos

- Narrativa prototipo: **un estudiante que, por x/y acontecimientos, termina
  involucrado en carreras clandestinas y debe balancear su vida personal con
  su vida nocturna**.
- Estructura: **capítulos episódicos + eventos emergentes de sandbox** (híbrido).
- Tras completar el arco del protagonista, **la historia se puede rejugar
  desde la perspectiva de los demás personajes** (arcos alternativos).
- **Los rivales son personajes con tramas y subtramas**, no cuadros de
  nombre anónimos; además hay NPCs de relleno con vida propia.
- Hay un **sistema de grupos y bandas** planeado (clanes, crews).

### Ambientación: Japón por necesidad técnica, no por decisión estética

- El administrador NO quiere fijar época ni país. Pero el plan técnico usa
  **heightmaps de trazados reales de Japón y ciudades respaldadas por
  OpenStreetMap**, así que la ambientación **es Japón** — declarada por
  necesidad técnica, no como decisión estética cerrada.
- El producto final incluye: **trazados touge, ciudades modernas, calles
  desoladas y rurales**, etc.

### Formato de juego: mundo abierto con carreras de todo tipo

- Es **mundo abierto**: los eventos te encuentran conduciendo, **te pueden
  retar aleatoriamente**. Combinación de sesiones cortas, eventos largos y
  mundo libre.
- Tipos de carrera planeados: **duelos de touge, circuitos callejeros,
  sprints, checkpoints por tiempo, carreras de drift por puntos**, etc.

### Economía: dinero + reputación + apuestas

- Se gana **dinero Y reputación** en carreras (ambos, en paralelo).
- Se puede **apostar dinero Y COCHES** en carreras (apuestas = mecánica
  central, no cosmética).
- Compras: coches, piezas, personalización (todo de §1bis personalización).

### Personalización: el estándar es Juiced / NFSU2 / FR Legends

Referencias explícitas del administrador: **Juiced, NFS Underground 2 y un
poco de FR Legends**. Concretamente:

- **Cada pieza del bodykit** se elige por separado (parachoques, faldones,
  alerones, llantas, etc.).
- **Cantidad libre de pegatinas/vinilos con PNG propios** del jugador
  (composición en CPU — ver plan de vinilos).
- **Cada pieza mecánica** se elige individualmente y con **atributos
  seteables** (no solo presets cerrados).
- "Etc etc": el listado anterior es el PISO, no el techo.

### Lo que este juego NO es (límites duros)

- **NO simulador puro** y **NO arcade puro**: simcade propio del proyecto
  (ver README, física v2).
- **NO microtransacciones**, nada. **Licencia: GPL 3 para el CÓDIGO** — el
  juego es libre. Los **assets NO son propiedad del proyecto**: cada asset
  conserva la licencia de su creador (documentada con fuente+autor+enlace en
  el LICENSES de su carpeta) y el juego las lista. Por eso NO es obligatorio
  usar solo CC0: valen CC-BY, CC-BY-SA, OFL y cualquier licencia libre que
  permita redistribución en el juego y crédito correcto. Lo que sigue
  prohibido: "personal use only", licencias sin redistribución, y assets de
  origen incierto.
- **NO estética flat-chibi** en ningún asset destacable. Los packs Kenney
  (y cualquier estilo similar) se toman **con pinzas**: solo si encajan con
  un look serio/realista low-poly bien acabado.
- **NO un producto de mal acabado, mal optimizado o estilo visual tosco**.
  El juego HOY se ve "horrible" (palabra del administrador) pero estamos en
  **fase prototípica**: el look actual es un placeholder, no la meta. La
  barra de calidad visual/rendimiento del producto final es alta.

### Ronda 2 de respuestas (mismo día, 2026-12-04)

**Plataformas y distribución.** El código DEBE ser multiplataforma:
**Linux, Windows y Android** (Android comparte la salida binaria con la
entrada táctil — el teclado es ciudadano de primera). itch.io es un
posible canal de distribución (no descartado). El administrador no tiene
mando para testear: teclado primero, gamepad después.

**Nombres de coches.** Las MARCAS tienen copyright, pero los NOMBRES DE
MODELO no: **mk4, ae86, toyobaru, etc. son válidos** como nombres de coches.

**Policía.** En debate, pero el administrador se declara positivo: "me
encantaría meterla". Trátala como probable, no como descartada.

**Día/noche y vida cotidiana (referencia: Persona).** Ciclo día/noche real.
El jugador decide su día a día: puede correr toda la noche, o decidir no ir.
**El mantenimiento del coche consume tiempo** (tiempo = recurso de juego).
Se puede pasar el tiempo con los personajes del crew o en actividades
aleatorias (a definir).

**Traducciones.** Prioridad baja por diseño: el juego NO tiene voces; el
administrador mismo traducirá a cualquier lenguaje. No sobre-ingeniería
de i18n, pero textos externalizables.

**Música.** Habrá música con licencia libre, Y el jugador podrá usar su
**música local propia** mientras juega (reproductor de archivos del
usuario) — así la licencia nunca es un bloqueo.

**Apuestas (detalle).** No se puede apostar si solo tienes un coche. El NPC
que te ganó el coche **lo usa** (lo verás circulando en su poder) y puedes
retarle para recuperarlo.

### Ronda 3 de respuestas (mismo día, 2026-12-04)

**Nombre.** Sin nombre final todavía ("1th-finishline" es nombre de repo,
no de producto). No inventar branding: queda abierto.

**Estética visual (la más delicada — atención máxima de ALFA).**

- **Personajes estilo anime 3D de formas simples PERO con animaciones
  fluidas que les den vida.** El juego entero con estética **vibrante y
  emocionante**: entremedio entre lo oscuro/callejero de NFSU2/Juiced y el
  look documental de Initial D. Ni un extremo ni el otro.
- Imagen mental del administrador: **modelos mid-poly corriendo por
  carreteras abandonadas con apenas señales de tránsito**, y pasar poco a
  poco, a toda velocidad, a una **ciudad semirural**.
- **Los personajes también se personalizan** (no solo el coche).
- ⚠️ **Mayor preocupación del administrador: los assets.** "No encontrar un
  ajuste a esto sería catastrófico". Toda selección de assets nuevos debe
  buscar este look (vibrante, mid-poly, anime-3D de formas simples, NO
  chibi, NO Kenney plano). Si un asset no encaja, no se fuerza: se
  documenta por qué no encaja.

**Cámaras.** Se quieren MÁS cámaras (no solo persecución). Además, fix
pendiente: la cámara actual está **muy lejos y se aleja aún más con la
velocidad** — eso va contra el feel deseado. Tarea de cámara para ALFA:
acercar y reconsiderar la dependencia con velocidad.

**Dificultad.** Decisión aplazada: el administrador la elegirá a futuro. No
construir mecanicas de dificultad rígidas que cuesten deshacer.

**Monetización.** Ninguna: GPL siempre. El juego es 100% libre.

**MVP ("la versión que me emociona").** Carreras rápidas donde: modificar
mi coche → elegir pista → correr, **con visuales hermosos y escuchando mi
música favorita**. Ese es el primer producto que cuenta como "juego": no
historia todavía, sino el loop corto con brillo visual y música propia.

**Crew: social Y mecánico.** Ambos: según la relación con cada miembro se
desbloquean eventos distintos **y beneficios distintos** (mecánicos).

**Ciudad.** "Una ciudad es una ciudad": el mundo abierto debe ser un MUNDO
de verdad. El presupuesto Celeron 847 no recorta la ambición: se resuelve
con optimización (mallas, texturas, **LOD**, no renderizar lo que no se
ve, culling). La escala de la ciudad no se pide menor; se pide bien
optimizada.

## 2. Las pistas TORCS son SOLO de prueba

Las 9 pistas de `assets/tracks/` (aalborg, alpine, corkscrew, eroad,
g-track-3, ole-road-1, street-1, wheel-1) existen **única y exclusivamente
para probar la física y los sistemas**. **NO son parte del producto final.**
El producto final tendrá sus propias pistas/mundos (touge propio, ciudad,
conectores — ver `docs/MUNDO_ABIERTO.md`). No inviertas esfuerzo en embellecer
pistas TORCS: úsalas como banco de pruebas.

## 3. Roles: ALFA y BETA, nada más (corrección del administrador)

> **ACTUALIZADO 2026-12-05 (orden del admin, rango superior):** los roles VIGENTES ahora
> son **ALFA y BRAVO** definidos en `docs/PLAN-PRODUCTO.md` §2 (ALFA = cara y progresión,
> BRAVO = mundo y máquinas; ramas `vibe/alfa` / `vibe/bravo`; misión = PLAN-PRODUCTO §3;
> sin presupuestos horarios por tarea; parada ÚNICA a 7h30m, §0). El par ALFA/BETA de esta
> sección y sus documentos (`ia-read/ALFA.md`, `ia-read/BETA.md`) son HISTÓRICOS y
> fueron ELIMINADOS del repo (2026-12-05).

Solo existen **DOS roles** de agente, elegidos por logística:

- **ALFA** — assets, coches, texturas, sonido, personalización visual
  (vinilos, presets, piezas visuales). Doc original eliminado (2026-12-05).
- **BETA** — sistemas y mundo: economía con propósito (garaje, tienda,
  piezas comprables, vinilos, apuestas), modo historia, y el mundo abierto
  (hereda el trabajo que hizo BRAVO: `src/world.c`,
  `docs/MUNDO_ABIERTO.md`). Doc original eliminado (2026-12-05).

OMEGA y BRAVO como roles NO existen. BRAVO fue un rol de la primera noche
(noche real de trabajo ya integrada en main); su alcance pertenece a BETA.
Toda mención a OMEGA en documentos viejos debe leerse como BETA.

## 4. Tipos de sesión (el administrador indica cuál al arrancar)

- **SESIÓN PASIVA** (el administrador duerme): los dos agentes (o uno, según
  la orden de arranque) trabajan coordinados bajo una hoja de ruta vigente.
  Autonomía total, cero esperas. **Prohibido pushear a main**: cada agente
  trabaja en su rama y PR; el administrador integra (o lo ordena) al
  despertar, después de su verificación manual.
- **SESIÓN ACTIVA** (el administrador despierto y presente): el administrador
  gestiona a los agentes y **prueba el juego cada vez que un agente cumple un
  objetivo**. Puede dirigir a uno solo. El agente entrega por unidades
  pequeñas verificables y espera el veredicto del administrador antes de
  dar por cerrado cada objetivo. **En sesión activa SÍ se puede pushear a
  main** (regla del administrador, 2026-12-04): él está presente, prueba cada
  objetivo y puede revertir cualquier cambio al momento. Empezar el trabajo
  desde main actualizado y mantener main verde (compilando + smoke OK).

En ambos tipos rige PRIMORDIAL §0 (contrato de parada). En sesión activa,
además, el objetivo no está "hecho" hasta que el administrador lo prueba.

## 5. El veredicto del usuario (cómo se acepta el trabajo)

El administrador **NO da veredictos por issues ni por formularios**: su
veredicto visual es **compilar y probar el juego manualmente**, en dos
momentos:

- tras el cierre de una **sesión pasiva** (cuando despierta), y
- durante una **sesión activa**, a cada objetivo cumplido.

Consecuencias para los agentes:

- Tu verificación en sandbox (build, tests, smoke, capturas) es
  **necesaria pero nunca suficiente**: lo que el administrador pruebe en su
  máquina manda.
- Deja el trabajo SIEMPRE en estado compilable y probado por smoke, porque
  puede ser probado por el administrador en cualquier momento.
- En tus reportes, incluye exactamente QUÉ debe probar el administrador a
  mano (qué menú, qué pista, qué tecla) para verificar lo nuevo.

## 6. Política de `main` (única fuente de verdad sobre esto)

- `main` es la rama del administrador. **Regla por tipo de sesión** (última
  actualización 2026-12-04, anula lecturas anteriores):
  - **SESIÓN PASIVA** (el administrador duerme): **PROHIBIDO pushear a main**
    sin orden explícita previa del administrador. Cada agente trabaja en su
    rama y PR draft; main se integra al despertar, tras su verificación.
  - **SESIÓN ACTIVA** (el administrador presente): **push a main PERMITIDO**
    después de que cada objetivo pase la verificación en sandbox (compila +
    smoke OK), porque el administrador está mirando y puede revertir.
    Nunca force-push: si main avanza, integra con merge.
- Esto anula la lectura contraria de PRIMORDIAL #2.7 para los agentes:
  la regla correcta es "en pasiva NO sin orden explícita; en activa SÍ con
  verificación". **Este §6 es la ÚNICA fuente del régimen de push a main**
  (2026-12-05): ningún handover ni documento de rol lo enmienda por su
  cuenta; solo una orden explícita del administrador dada en conversación
  lo modifica, y solo para la sesión en que se da.

## 7. Agent Skills (conocimiento empaquetado para IAs, 2026-12-04)

El repositorio incluye skills de IA vendorizadas en `docs/ai-skills/`
(blender-staged-scene-construction, concept-target-visual-gate,
blender-rig-verification, voxel-diorama-blender,
blender-mcp-isolated-sessions; licencia MIT, ver su README).

Instrucción permanente para toda IA que trabaje en este repo:

1. **Al arrancar una tarea**, revisa si existe una skill pertinente en
   `docs/ai-skills/` y léela ANTES de improvisar (ej. cualquier trabajo 3D en
   Blender → staged-scene-construction + rig-verification).
2. **Si una skill te ahorra ensayo y error, úsala tal cual**; si el contexto
   del proyecto la contradice (convención de cámaras Y-up, presupuesto
   Celeron), manda el proyecto.
3. **Si aprendes una técnica nueva que otra IA necesitará** (ej. cómo hacer
   contorno inverted-hull en Cycles), documéntala como sección nueva en `docs/TECNICAS.md`
   para que la próxima IA no la redescubra.

Fuente: estas skills son guías hechas PARA IAs (repositorio público del
administrador, confirmado 2026-12-04). No son código del juego ni
dependencias: son conocimiento operativo.
