# CARS_PIEZAS.md — Autos separables en piezas tuneables (investigación 2026-12-04)

Pregunta del administrador: ¿cómo hacemos autos separables en piezas
tuneables (estilo NFSU2/Juiced)? Este documento reemplaza a la pregunta
abierta y se basa en lo ya verificado en `docs/INFORME_CARS_MIDPOLY.md`.

## 1. Qué tenemos HOY (verificado en repo)

- 13 coches GLB completos (`assets/cars/`) ya con **separación interna por
  nodo**: `body`, `glass`, `interior`, `wheel_FL/FR/RL/RR`, `brake_*`
  (verificado leyendo el JSON de los GLB de evo9/ae86/s2000).
- **Material de carrocería separado** del resto (body/glass/interior/rines)
  y el albedo del cuerpo ya se compone con la fórmula del shader de SR
  (`add.rgb*a + carColour`) en el pipeline python: el "repintar" ya tiene
  infraestructura.
- `src/parts.c`: catálogo de piezas **mecánicas** (motores, cajas con
  relaciones reales por coche) que ya alimenta la simulación. Lo mecánico
  NO es el problema.
- **Limitación del render actual**: el coche se carga como UN modelo raylib
  (`LoadModel` del GLB) y raylib hornea las transformaciones de nodos
  estáticos → las ruedas **no giran ni giran de dirección** visualmente,
  y no hay forma de intercambiar sub-mallas dentro de ese modelo. El
  sistema de piezas necesita un render por componentes (ver §4).

## 2. Qué NO existe en el mundo de assets libres (hallazgo duro)

Se buscó un "kit de piezas de tuning" CC0/libre, mid-poly, coherente con
nuestros coches (bumpers, capós, faldones, alerones, rines sueltos):

- Sketchfab "CAR TUNING COLLECTION" (30+ rines/bumpers/spoilers/capós):
  **sin licencia visible en ficha y sin descarga libre** (comentarios de
  2022 pidiendo saber cómo descargar, sin respuesta). Descartado.
- Kenney Car Kit (CC0): separado por piezas pero estética "Kenney" que el
  administrador ya vetó como arte final ("tomar con pinzas"). Solo sirve
  de placeholder para probar el sistema de anclaje.
- Quaternius LowPoly Cars (CC0): coches enteros, no piezas.
- CGTrader/TurboSquid: packs de piezas existen pero propietarios o
  "editorial use" → incompatibles con GPL.
- Conclusión: **el catálogo de piezas estilo NFSU2 es arte propietario por
  naturaleza** (era el core comercial de esos juegos). No hay atajo de
  descarga: las piezas se derivan o se generan.

## 3. La vía recomendada: piezas DERIVADAS/paramétricas del propio auto

En vez de buscar piezas ajenas, se generan desde la malla base que ya
tenemos, con el pipeline python que ya existe (`parse_ogre_full`,
`check_glb`, `carsnap`). Ventajas: encaje garantizado (misma geometría
madre), estilo coherente, licencia propia (GPL/CC0), escala a 13 coches.

Categorías y método de generación (todas mid-poly, aristas marcadas):

| Categoría | Método | Dificultad |
|---|---|---|
| Lip/paragolpes del. y tras. | extrusión de la sección inferior del body (shell offset hacia afuera) | media |
| Faldones laterales | extrusión lateral inferior siguiendo el perfil | media |
| Alerones | paramétrico (perfiles + soportes); el evo9 ya trae uno como referencia de forma/estilo | baja |
| Capós (con tomas de aire) | recorte de la región del capó + variantes de relieve/agujeros | media |
| Widebody/fenders | offset de los arcos de rueda hacia afuera | media-alta |
| Rines | **generador paramétrico** (radio, N brazos, labio, profundidad, freno visible) — geometría simple, gran impacto visual | baja-media |
| Neón/escape | geometría simple bajo el coche | baja |

Cada pieza sale como GLB propio, posicionada en **espacio del coche**
(mismo origen y ejes del GLB base): el anclaje es trivial.

## 4. Diseño técnico (formato + motor)

- **catálogo**: `assets/cars/parts/<categoria>/<pieza>.glb` + un
  `parts.json` por pieza (nombre visible, precio, stats opcionales, clase
  de coche compatible: sedan/coupe/hatch/offroad).
- **por coche**: `assets/cars/<id>/car.json` con los **sockets**
  (`bumper_f`, `bumper_r`, `skirt_l/r`, `hood`, `spoiler`, `rims`) y su
  transform (posición/rotación) + pieza default (`oem` = la que ya trae).
  Los sockets se miden UNA vez por coche (bbox de la región correspondiente
  del body, medible con python).
- **render por componentes**: el coche se dibuja como
  `body_model + glass + interior + 4 ruedas + piezas activas`. raylib
  permite cargar cada pieza como Model y componer con
  `MatrixMultiply(socket, bodyTransform)`.
- **ruedas girando** (bonus que desbloquea esto): extraer las 4 ruedas a
  GLB propios con el pipeline existente (ya son nodos separados) y
  rotarlas con `wheelOmega` que `car.c` YA calcula
  (`wheelOmega = vx / wheelRadius`, src/car.c:190). Dirección: rotación en
  Y del eje para las delanteras con el ángulo de steer ya simulado.
- **pintura**: material body separado → cambiar color = recomponer el
  albedo con la fórmula SR ya implementada (CPU, cache por color) o pasar
  `carColour` como uniform en shader (mejor en GPU real; el sandbox RLSW
  exige bake CPU — coherente con la política de smoke tests).
- **vinilos** (PNG del jugador): capa decal con alfa hornearla sobre el
  albedo del body en CPU (`ImageAlphaBlend`) usando MISMAS UV que ya
  existen. Sin segundo canal UV. El compositing ya demostrado en el
  informe anterior hace esto natural.

## 5. Plan por fases (aprobación pendiente del administrador)

- **F0 — ruedas independientes + giro/dirección visual** (1 sesión):
  extraer ruedas a GLB, componer el render por componentes, girar con
  wheelOmega. Impacto visual inmediato en TODOS los coches.
- **F1 — sockets + attach** (1 sesión): car.json por coche, loader de
  piezas, garage dibuja el coche con piezas activas.
- **F2 — generador de piezas exteriores** (1-2 sesiones): lips, faldones,
  alerones, capós (3 variantes por categoría), aplicables por clase.
- **F3 — generador de rines** (1 sesión): 6-8 diseños paramétricos.
- **F4 — vinilos CPU-bake** (1 sesión): PNG del jugador sobre el body.
- Garage UI (menú, precios, preview giratorio): sesiones aparte, depende
  del avance del menú actual.

Riesgos: (a) el offset de malla para bumpers/faldones puede necesitar
ajuste manual por coche — mitigar midiendo perfiles con python; (b) RLSW
del sandbox no es fiel para juzgar materiales — las decisiones visuales
finales las toma el administrador en su PC (como ya se acordó).
