> **DIRECCIÓN CANCELADA (ACTUALIZACION-2026-12-05).** La sustitución/porteo de coches
> fue cancelada por el admin: los coches nuevos se modelan en Wings 3D. Solo referencia
> histórica de investigación. Plan vigente: `docs/PLAN-PRODUCTO.md`.

# CARS_PIEZAS.md — Autos separables en piezas tuneables (investigación 2026-12-04, 2a pasada)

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

## 2. Assets libres de piezas: SÍ existen (2a pasada de búsqueda, corregida)

La primera pasada fue superficial. Buscando en Sketchfab con filtros
(descargable + licencia) hay material real, verificado página por página:

| Asset | Autor | Licencia | Sirve para |
|---|---|---|---|
| Ultimate Car Spoiler Pack (varios tipos) | DevPoly3D | **CC-BY** | alerones |
| Car Wheels Pack — 10 diseños de rin | DevPoly3D | CC-BY (a confirmar en ficha al descargar) | rines |
| Realistic JDM Rim Pack (4 diseños JDM) | Visthéique | **CC-BY** | rines |
| Universal Spoiler 1 | the 86 guy | **CC-BY** | alerón |
| Toyota GR86 Custom Widebody Kit | Zener Designs | **CC-BY** | kit COMPLETO para nuestro chasis BRZ (GR86 = gemelo) |
| BMW E30 (widebody) | zacharyfrs | **CC-BY** | kit para nuestro chasis E30 |
| Camaro WideBody Kit | metarex.4d | **CC-BY** | kit genérico músculo |
| The_Breakers_Yard Part 1 (kitbash: motor, bumpers, spoiler, interior) | britdawgmasterfunk | **CC0** | piezas sueltas realistas |
| Rowen Subaru BRZ RR Street Zero kit | Ddiaz Design | CC-BY-**NC**-SA | kit BRZ (solo si el juego queda no-comercial) |
| Toyota GT86 HGK Body Kit | Quore | CC-BY-**NC** | kit GT86/BRZ (idem) |

- **Flujo igual que VRoid Hub**: Sketchfab exige cuenta para descargar →
  el administrador descarga manualmente los elegidos y los sube al repo;
  las IAs verifican la licencia de cada ficha pública (los textos de
  licencia ya salieron en los fetch de esta sesión) y hacen el fitting.
- **Decisión pendiente del administrador**: ¿aceptamos CC-BY-NC (obliga
  a que el juego NUNCA sea comercial) o solo CC-BY/CC0 estricto? Con
  "GPL siempre, sin monetizar" NC sería válido hoy, pero cierra puertas.
- Los kits vienen para el chasis REAL completo (ej. GR86 de Zener incluye
  o referencia el coche base de otro autor): se toman SOLO las piezas del
  kit y se acoplan a NUESTRO GLB con escala/offset (pipeline python ya
  existente). Nada del coche-base del donante entra al repo.
- Poly Pizza tiene además cuerpos sueltos ("Dominus Body v2", "Mazda
  RX-7" de IvOfficial) útiles como DONANTES de secciones (paragolpes,
  capós) con licencia por modelo (verificar ficha por ficha).

Las piezas que no salgan de donantes (por encaje o estilo) se generan
paramétricas (§3). Es un plan HÍBRIDO, no exclusivo.

### Chequeo de salud de los GLB actuales (respuesta a "el parser los llenó de fallas")

Medido programáticamente (JSON de cada GLB, numpy): **0 NaN, 0 primitivas
sin UV, 0 sin normales**, triángulos degenerados: ae86 0/6546, s2000
0/5697, e30m3 2/8998, r32 0/4526, rx7fd 0/5876, evo9 0/24137, brz
2/56092, sr_xz 107/22503 (0.5%, artefacto del dato fuente SR).
La estructura es SANA: los GLB de VDrift no están corruptos. Si el
administrador ve fallas visuales en su máquina (texturas mal puestas,
sombras, espejos), son problemas de MATERIAL/shading, no de geometría:
reportar screenshot y coche concreto para atacar el caso específico.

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

- **F0 — ruedas independientes + giro/dirección visual** —
  **IMPLEMENTADO** (sesión activa 2026-12-04): `ModelSplitWheels`
  (src/model.c) detecta los meshes de rueda/freno geométricamente (caja
  pequeña + pegada al costado + baja; umbrales calibrados con las cajas
  reales de los 14 coches, incluye el monster truck sr_mo), los separa en
  sub-Modelos que comparten buffers/materiales y los dibuja girando con
  `Car.wheelSpin` (acumulado en car.c con wheelOmega) y dirección
  `steerAngle` en las delanteras (front = -Z). El cuerpo se dibuja con
  `ModelDrawBody` saltando esos meshes. Verificado en sandbox: 14/14
  coches split OK, el giro mueve solo la región de las ruedas.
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

## 6. Verificacion visual de los portados VDrift (orden del administrador)

Se renderizaron los 7 coches con carsnap (3 vistas cada uno, camara cerca
`d = len*1.05+0.4`) y se analizaron las capturas + los GLB por dentro
(texturas extraidas, materiales, gradientes). Referencias Stunt Rally:
evo9 y brz. Capturas crudas en el sandbox (no commiteadas, RLSW no es fiel
para el veredicto final del administrador).

### 6.1 Defectos confirmados (con causa raiz)

1. **Cristales = agujeros negros (TODOS los coches, incluso evo9/brz).**
   Material `glass`: textura 4x4 color plano (28,32,40) con alpha 255.
   **ARREGLADO** (sesion activa 2026-12-04, `tools/cars/fix_glass.py`,
   aplicado a los 13 GLB): textura RGBA nueva con alpha 107 horneado +
   `alphaMode: BLEND` + nodo glass movido al final del orden (debe
   dibujarse DESPUES del interior o el depth test lo tapa). Verificado
   con carsnap: pixeles de fondo visible a traves del cristal 10 -> 2669
   en la vista 3/4 del ae86. Raylib ignora alphaMode, pero su blend por
   defecto es alpha y el shader multiplica texelColor*colDiffuse.

2. **Carroceria sin detalle pintado (ae86, s2000, e30m3).**
   Gradiente medio del albedo del body: ae86 0.92 (plano), s2000 1.37,
   e30m3 2.16, frente a r32 6.70 / rx7fd 5.74 / evo9 3.74. Faros, rejilla,
   lineas de puerta y manijas NO estan en la textura: el coche se ve como
   una masa de color lisa. El ae86 es el peor pese a ser 1024x1024: su
   albedo es casi un color plano.
   FIX: no se recupera del GLB; requiere repintado del atlas (piesa por
   pieza) o reemplazo de modelo (kits Sketchfab / nuevos donantes).

3. **Texturas de body de baja resolucion (rx7fd 256x256).**
   rx7fd usa 256x256 para la carroceria → borrosa de cerca; ae86 1024
   pero plano (ver punto 2); s2000/e30m3/r32 512. evo9/brz (SR) usan
   1024 en todo → nítidos.

4. **Geometria con costuras/huecos y proporciones fuera (rx7fd, s2000,
   e30m3).** El analisis visual de las capturas cercanas reporta
   deformacion y costuras visibles en el FD y el S2000; r32 y ae86
   geometricamente limpios. Coincide con la impresion del administrador
   ("la mayoria tiene fallas").

5. **Ruedas heterogeneas.** s2000: llanta lisa (cilindro sin radios);
   ae86/e30m3/r32/rx7fd: llanta con detalle. Las texturas de rueda son
   espejos (misma imagen FL/FR 512x512). evo9/brz llevan brake disc
   separado; los VDrift portados NO (perdio el brake mesh).

6. **Interior 256x256 y oscuro** (ae86 medio RGB 35,34,41) — irrelevante
   hoy porque el cristal es opaco, pero sera visible cuando se arregle
   el punto 1.

### 6.1b Patologia de nombres en sr_hr (hallazgo 2026-12-05, ALFA)

El export de Stunt Rally de sr_hr invierte los nombres: el SHELL EXTERIOR
(carroceria + ventanas pintadas, 11979 verts, textura 1024 oscura) esta en
el nodo "HR_glass", y el nodo "HR_interior" de MAS vertices (15983, textura
512 blanca PLANA) es el interior, casi invisible desde fuera (129/63319 px
en probe). Consecuencias ya tratadas:

- `VinylEnsureBase` elegia el interior (mayor malla) y los vinilos de
  sr_hr eran invisibles -> arreglado en runtime: se salta candidatos con
  albedo plano de un solo color (src/vinyl.c, verificado 14/14).
- El fix_interior de este dia aclaro la textura 1024 del material
  "HR_interior" (media 59->94), que es el habitaculo visible por las
  ventanas: efecto correcto. La textura del shell (HR_glass, media 59)
  es la pintura gris oscuro DEL COCHE, no un error.
- REGLA para trabajo futuro (kits widebody, repintados, donantes): en
  sr_hr NO fiarse del nombre del nodo; el shell visible se identifica
  por ser la malla con textura NO plana con mas vertices.

### 6.2 Que NO esta roto

- Estructura de nodos (body/glass/interior/wheel_fl..rr) intacta en los 7.
- 0 NaN, 0 UV faltantes, 0 normales faltantes (check previo).
- Orientacion frente=-Z correcta (flecha verde de carsnap alineada).
- evo9 y brz (Stunt Rally) muy por encima: 1024², faros y rejilla
  pintados, ruedas con disco de freno. SR es la barra de calidad.

### 6.3 Implicaciones para la ruta de tuning

- Los 5 VDrift NO sirven como base "bonita" para el modo tuning tal
  cual estan: el punto 2 (albedo plano) mata la personalizacion visual
  (los vinilos caerian sobre una superficie sin detalle).
- Orden recomendado: (1) FIX cristal translucido — 1 linea de pipeline,
  mejora todos los coches de inmediato; (2) F0 ruedas girando; (3)
  decidir por coche: repintar atlas (r32/rx7fd son candidatos viables
  por tener textura con contenido) vs reemplazar el modelo (ae86/s2000
  /e30m3) con donantes Sketchfab descargados por el administrador.

---

## Actualizacion 2026-12-05 (ALFA): que ya esta IMPLEMENTADO de este plan

- **Ruedas giran y giran de direccion**: la limitacion del render cayo.
  `ModelSplitWheels` (src/model.c) separa las mallas wheel_*/brake_* en
  sub-Modelos que comparten buffers del padre y `ModelDrawWheels` los dibuja
  con pivote `T(-ctr) -> RotateX(spin) -> [RotateY(steer) si delantera] ->
  T(ctr)` en TODOS los 14 coches (4 u 8 mallas de rueda).
- **Alerones parametricos**: `src/tuning.c` genera oem/ducktail/GT/biplano
  desde la bbox (4 colores). Teclas T/Y en el garaje.
- **Rines reemplazables**: 8 sets del Kenney Car Kit (CC0, verificado 2x)
  en `assets/tuning/llantas/`, tecla U, escala horneada al diametro original
  con ancho X limitado (los sets de tractor son anchisimos). Detalles y
  verificacion en `docs/TUNING_PACKS_CANDIDATOS.md` y `docs/SISTEMAS.md` s3.
- **Persistencia**: tinte (C), aleron/color (T/Y), llantas (U) y vinilo (V)
  se guardan por coche en `build/save.ini` (`SaveSetCarColor`,
  `SaveSetCarTuning`, `SaveSetCarVinyl`) y se restauran al cargar
  (`TuningRestore`, `VinylRestore`). Verificado con save_test y
  `tools/cars/tuning_restore_test.c`.
- **Interiores aclarados (2026-12-05, 2a pasada)**: con el cristal
  translucido del §6.1-1 el interior quedo visible, y 11 de los 14 GLB
  tenian albedo de interior medio 36-66/255 (pozo negro). `tools/cars/
  fix_interior.py` los aclaro a media 68-94 (nivel r32/rx7fd 106-108)
  con ganancia lineal techo 2.6x, solo sobre texturas de uso
  exclusivo-interior. Verificado: los 14 GLB cargan (meshCount>=7),
  smoke 25 s OK, suite de tests 3/3.
- **Audio de motor completo (2026-12-05)**: los 9 coches que llegaron sin
  `engine.wav` (brz, evo9 y 7 de SR) tienen ahora placeholders
  procedurales generados por `tools/gen_engine_wav.py` (armonicos del
  firing freq a 2600 RPM, 4/6/8 cilindros, beat racional que cierra el
  loop, CC0 propio, filas en `assets/cars/LICENSES.md`). Los 5 samples
  reales GPL (VDrift) NO se tocaron. Si el admin aporta samples reales
  por el canal Drive, se sustituyen y se revierte la tabla.
- **Audio: sustitucion de placeholders por samples VDrift (2026-12-05,
  post-feedback "audio sobresaturado y roto")**: auditoria del SVN de
  vdrift-data revelo que VDrift reusa ~6 sonidos entre 36+ coches (md5
  identicos). Mapeo por IGCD/wiki: ae86=TL2 (era correcto), s2000=XS
  (correcto), e30m3=M3 (correcto), r32=NS (mismo sample que M3, asi lo
  tenia), rx7fd pasaba por TL2 y ahora usa el grupo 360/3S/F40,
  evo9 usa ATT/TC6 (turbo rally), brz usa DSN, y los 7 SR usan grupos
  reales (350Z/CS/TC6/DSN/3S). Ya no queda ningun WAV sintetico en el
  juego; `tools/gen_engine_wav.py` queda como utilidad historica.
  Ademas en `src/audio_sys.c`: interpolacion lineal en el resampleo del
  loop (antes aliasaba duro a pitch alto), WAV_MAX_PITCH 3.2->2.2,
  mezcla de motor bajada (0.38+0.50+0.12 -> 0.24+0.34+0.07) y ganancias
  de skid/rumble/whoosh reducidas (rumble picaba a 1.1 = clipping).
- **Robustez de carga auditada (2026-12-05)**: GLB truncados al 90%, 55%
  y 2 KB son rechazados limpiamente por raylib (meshCount=0, sin crash)
  y saltados por `TryOneRel` con fallback. La ruta gzip de los .vrm
  valida cabecera, payload y escritura del temporal.
- **Pendiente de este plan** (canal Drive + decision del admin): kits
  widebody de Sketchfab (GR86/E30/Camaro) y packs de rines CC-BY de mayor
  detalle; decision sobre CC-BY-NC.

### 6.2b Diagnostico numerico del "albedo plano" (r32/rx7fd, 2026-12-05 noche)

Analisis UV de la malla body contra el atlas 512x512 (8x8 celdas, media/
desviacion tipica por celda) para decidir si el repintado del atlas es
viable o hay que re-UV + repintar:

- **r32**: body 2410 verts; 1505 (62%) caen en la celda (u 0-1/8,
  v 7/8-1) del atlas: media 81, var 62 (zonas de ventanas/sombras, con
  contenido). El resto se reparte por todo el atlas (var 40-100 en la
  mayoria). El atlas r32 SI tiene detalle; la sensacion de "masa lisa"
  viene de que los paneles grandes comparten una sola celda.
- **rx7fd**: body 2842 verts; 1489 (53%) caen en la celda (0,0) que es
  casi NEGRA (media 3/255, var 22) y 900 (32%) en la celda (2,0) con
  detalle (media 68, var 74). Ademas las 2 filas inferiores del atlas
  (v 6/8-1, 16 celdas) son un plano gris uniforme (media ~165, var ~4):
  area muerta de 1/4 del atlas. El body del rx7fd esta pintando la
  mitad de sus poligonos con una region negra: causa numerica directa
  de que se vea plano/oscuro.
- Consecuencia: en rx7fd NO basta repintar el atlas; hay que re-mapear
  UVs (o re-exportar). En r32 un repintado con detalle extra en la celda
  densa si podria ayudar. Refuerza la alternativa de reemplazar el
  modelo por donante (kits Sketchfab en el canal Drive).
- Script de analisis: tools/cars/uv_atlas_report.py (histograma UV +
  varianza por celda sobre GLB, sin raylib).

### 6.2c Rangos UV rotos en sr_* + celda plana de rx7fd (2026-12-05, fix bugs #3)

Causa real del look "buggeado" de los coches VDrift/SR, hallada con
`tools/cars/uv_atlas_report.py` (densidad de vertices por celda del atlas):

| Coche | Defecto | Fix (`tools/cars/fix_uvranges.py`) |
|---|---|---|
| sr_fn | u,v en [0.5,1.5] (atlas muestreado desplazado) | shift -0.5 |
| sr_s8 | u,v en [-1,1] (atlas repetido x2) | mod 1.0 |
| sr_mo | u 4 vueltas, v 11 vueltas fuera de rango | mod 1.0 |
| sr_hr | v colapsado a +/-0.05 (solo 5% del atlas) | u mod 1 + v re-expandido por z |
| rx7fd | 53% del body pinta de UNA celda azul lisa (39,65,135) | `enrich_paint_cells.py`: celda repintada con gradiente vertical, sombreado de bordes y costuras (base 48,81,169) |

Las UVs se parchean in-place en el accessor TEXCOORD_0 del body (mismo
tamano, determinista). La textura nueva de rx7fd se ANADE al GLB y el
material del body se retargetea; la textura original no se toca.
r32 NO se toco: su celda densa es la de ventanas/sombras (remapearla
destruiria el modelo; necesita re-UV propio, pendiente).
Capturas antes/despues: `docs/verificacion/cars_sr/` (carsnap renderiza
sin shader del juego = color plano; la verificacion de texturas es
numerica por rango UV + validacion en juego del admin).
