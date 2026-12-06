> **DIRECCIÓN CANCELADA (ACTUALIZACION-2026-12-05).** El porteo de coches de otros
> juegos (VDrift/Stunt Rally/fuentes externas) fue CANCELADO. Solo referencia histórica
> de fuentes con licencia. Plan vigente: `docs/PLAN-PRODUCTO.md`.

# Informe: coches mid-poly estilo PS2/NFSU, $0, aptos para vinilos

Investigación (sin código de juego). Objetivo: modelos mid-poly con silueta reconocible
y detalles reales, referencia a coches reales, licencia libre, y estructura apta para el
sistema de vinilos con PNGs del jugador (material de carrocería separado de
cristales/faros/rines, atlas de UV, textura de pintura intercambiable).

## 1. Stunt Rally — VERIFICADA en sandbox (opción principal)

- Fuente: https://github.com/stuntrally/stuntrally → `data/cars/` (27 coches).
- Licencias: cada coche trae `about.txt` con autor, licencia y URL del modelo original.
  Todas CC-BY / CC-BY-SA / CC0 (la política del juego solo acepta esas).
- Formato: OGRE `.mesh` binario v1.41, con **mallas separadas por pieza**:
  `*_body`, `*_glass`, `*_interior`, `*_wheel`, `*_brake` — exactamente la estructura
  que exige el sistema de vinilos.
- Texturas: por pieza, con **variantes de color de carrocería intercambiables**
  (p.ej. ES: `ES_body00_add.png`, `ES_body00_red.png`), glass, interior con normal map,
  refl, spec. El "cambiar pintura" ya existe como concepto nativo.
- Peso (vértices medidos parseando los .mesh, total del coche con interior):
  ES 16.5K, XZ 15K, V1 9.5K, V2 9.5K, O 8.4K, FR4 7.6K, SZ 22.6K, LK4 24.4K,
  FN 27.8K, S8 31.1K, HR 32.3K, V3 48.9K, SX 52.8K. Los interiores son la mayor
  parte; sin interior (arcade no lo necesita) el cuerpo se queda en ~2-8K tris.
  Descartables por peso: U6/U8 (bicicleta/camión, 90-145K).
- Coches de calle/tuner identificados (vista previa + about.txt):
  - **ES** — Mitsubishi Lancer Evo 9 (CC-BY-SA, retopology por scrawl) — JDM puro.
  - **SX** — Subaru BRZ Varis (CC-BY 4.0, Sketchfab, por Socksthecat) — drift actual.
  - **SZ** — compacto tipo Subaru Impreza con rack (CC-BY).
  - **XZ** — cupé tipo Toyota Supra (CC-BY).
  - **V3** — cupé tipo Nissan 370Z (CC-BY).
  - **S8** — hatchback tipo Toyota Yaris (CC-BY-SA).
  - **FN** — hatchback tipo Honda Fit/Jazz (CC-BY-SA).
  - **V1** — hatchback tipo Hyundai i30 (CC0) — CC0, ideal piloto del sistema de vinilos.
  - **LK4** — todoterreno tipo Mercedes Clase G (CC0) — útil para tráfico/policía ciudad.
  - También hay: pickup clásica (FR4), Jeep (TW), Humvee (HR), camiones (OT, U8),
    monster truck (MO), sci-fi (BE, 3B) y motos (BV, U6).
- Hoja de contactos con las vistas previas oficiales: `docs/sr_cars_contact_sheet.jpg`.
- Conversión a GLB: assimp tiene importer de OGRE (binario y XML). En tu máquina ya
  usamos assimp 5.4 para FBX→GLB; si no lee el binario 1.41 directamente, se pasa por
  `OgreMeshUpgrader`/exporter a XML y de ahí a GLB. Riesgo bajo, trabajo medio.
- Código/licencia del juego Stunt Rally: GPL-2.0+ para código; el arte es CC por coche
  (verificar cada about.txt al copiar). Compatible con nuestra decisión GPL por TORCS.

## 2. VDrift — VERIFICADA con la data real descargada (opción JDM clásica)

- Fuente de los 47 coches: SVN de SourceForge
  http://sourceforge.net/p/vdrift/code/HEAD/tree/vdrift-data/cars/
  (el repo GitHub VDrift/vdrift NO incluye la data; solo código y docs).
- **Descarga resuelta en sandbox**: curl/wget están bloqueados, pero Python
  (`requests`) accede al SVN HTTP de SourceForge. Se descargaron 5 coches
  completos recursivamente (listado HTML de directorios): TL2, XS, M3, NS, M7.
- **Polycounts reales medidos parseando los .joe** (magic 0x32504449 verificado):

  | Coche | Real | body | glass | wheel | interior | total |
  |---|---|---|---|---|---|---|
  | TL2 | Toyota Levin (AE86) | 4916 | 92 | 464 | 610 | ~6082 |
  | XS | Honda S2000 | 3875 | 108 | 620 | 474 | ~5077 |
  | M3 | BMW E30 M3 | 5752 | 50 | — | 2268 | ~8070 |
  | NS | Nissan Skyline R32 | 2968 | 152 | 270 | 866 | ~4256 |
  | M7 | Mazda RX-7 FD | 4200 | 186 | — | 562 | ~4948 |

  Encaja exacto en el rango objetivo 4K-15K (las caras ya vienen trianguladas,
  cara = triángulo).
- **Estructura por piezas** como SR: body.joe + glass.joe + wheel.joe +
  interior.joe + collision.joe, cada una con su PNG: `body00.png` (1024x1024 en
  TL2/XS/M3, 512 NS, 256 M7), `glass.png`, `interior.png`, `oem_wheel.png`,
  **`brake.png`** (versión con luces de freno encendidas) y `reverse.png`.
  Base natural para el fix de faros y para liveries/vinilos.
- Thumbs oficiales (256x256) en `docs/vdrift_cars_contact_sheet.jpg`: siluetas
  reconocibles de los cinco; el examen visual fino toca hacerlo en el visor.
- Formato JOE v3 binario con especificación pública completa
  (`docs/JOE_format.md`: magic 0x32504449, cabecera, caras, UVs, flags de sombreado)
  → parser Python a OBJ/GLB (riesgo bajo). Scripts oficiales de Blender:
  https://github.com/VDrift/blender-scripts
- Licencia: el juego es GPL v3; la data no trae COPYING global, cada coche
  identifica autoría en about.txt (Dick Maurer, Chris Guirl, FlashG, Zachary,
  Cougar). Bajo la decisión ya tomada (juego GPL por TORCS), es compatible;
  conviene conservar los about.txt por coche.


## 3. Sketchfab con filtros CC — el pipeline que usa el propio Stunt Rally

- La documentación oficial de SR recomienda literalmente buscar en Sketchfab
  (descargable + licencias CC-BY-SA/CC-BY/CC0) y Blendswap, y hacer trabajo de
  limpieza (decimate, unwrap, interior, bake AO). URL exacta que ellos usan:
  https://sketchfab.com/search?category=cars-vehicles&features=downloadable&licenses=7c23a1ba438d4306920229c12afcb5f9&licenses=b9ddc40b93e34cdca1fc152f39b9f375&licenses=322a749bcfa841b29dff1e8a1bb74b0b&sort_by=-likeCount&type=models
- Colecciones curadas útiles (filtros por polis y descargable, todas CC):
  - Mid-poly 25-50K: https://sketchfab.com/apatel/collections/mid-poly-dl-cars-and-vehicles-25-to-50k-tris-a78d8f2176cc4d6383751600f40b55b4
  - 7-25K: https://sketchfab.com/apatel/collections/low-poly-dl-cars-and-vehicles-7k-to-25k-tris
  - <7K: https://sketchfab.com/apatel/collections/low-poly-dl-cars-and-vehicles-below-7k-tris-23c333ad497d4fbd88355b7188987d18
- Ventaja: aquí están los modelos individuales de calidad NFSU-like (por ejemplo el
  BRZ Varis de SX viene de aquí). Desventaja: revisión licencia por licencia y
  limpieza manual uno a uno (el mismo problema del visor que ya hicimos).

## 4. Descartadas (verificado o razonado)

Nota de acceso: la vía para descargar de SourceForge desde el sandbox quedó
documentada en `docs/SANDBOX_LIMITACIONES.md` (Python requests sobre el SVN HTTP).

- **Speed Dreams**: la data base trae UN solo coche (sc-cavallo-360, licencia Free Art)
  con ~676 verts / ~2K tris medidos — tan bajo como lo que ya rechazaste. El pack
  "hq-cars-and-tracks" es marcado por el propio equipo como "unverified licensed
  content". Descartado como fuente principal.
- **Smithsonian 3D**: escaneos de museo, cientos de miles de tris, sin UVs de juego.
- **Mods GTA SA**: licencia de assets de Rockstar no permite redistribución; riesgo legal real.
- **Packs itch.io low-poly** (reodesuxz "54 PS1-style cars", etc.): mismo estilo chibi/flat que ya rechazamos.

## 5. Recomendación final (orden)

1. **Stunt Rally: ES (Evo 9), SX (BRZ Varis), XZ (Supra), V3 (370Z), SZ (Impreza)** como
   flota JDM piloto + V1/LK4/S8/FN como tráfico urbano. Conversión OGRE→GLB con assimp.
   Es lo más rápido de tener corriendo y la estructura de piezas/texturas es exactamente
   la del sistema de vinilos.
2. **VDrift: TL2 (AE86), XS (S2000), M3 (BMW E30), NS (Skyline R32), M7 (RX-7)** —
   la tanda Initial D por excelencia. La data ya se baja desde el sandbox (verificado);
   solo falta el parser JOE→GLB (especificación pública, riesgo bajo).
3. **Sketchfab/BlendSwap CC filtrado** para rellenar huecos específicos (policía, taxi,
   coupés 2000s) con revisión de licencia pieza a pieza.

Nota: SR y VDrift ya resuelven también el problema de las luces blancas de cosmo:
traen materiales/texturas de faros separados (SR: glass+brake; VDrift: brake.png).

## 6. Siguiente paso propuesto (requiere tu OK)

- Descargo la data de VDrift (SVN) en tu máquina local y armo el visor de candidatos
  mid-poly (SR convertidos + VDrift convertidos) con el mismo sistema de veredictos
  que ya usaste para cosmo/kenney.

## Verificacion de orientacion (sesion actual, 14/14 PASS)

Metodo determinista (tools/cars/check_glb.py), sin juicio visual:
- Las posiciones de los nodos de rueda de cada GLB se contrastan con el
  ground truth de la fisica: data/carsim/*.car de Stunt Rally (etiquetas
  FR/FL/RR/RL: x=dcha, y=morro, z=arriba) y camaras hood/chase de VDrift
  (morro=+y). Coinciden al centimetro en los 14 coches.
- Eje delantero hacia -Z, rueda derecha en +X, eje de giro de rueda en X
  lateral, ruedas bajo el centro: PASS 14/14.
- Cadena del codigo fuente de SR (ConvertV2to1 + Axes::toOgre + qFixCar +
  rot_fix de CarModel_Create.cpp:488) reproduce exactamente los mapas del
  conversor; documentado en tools/cars/convert.py.
- A/B contra previews oficiales del juego (docs/verificacion/sr_*.jpg):
  ES confirmado morro correcto; XZ/SZ sin inversion.
- Aprendizaje: el analizador visual LLM dio veredictos contradictorios
  (mismo modelo, veredictos opuestos en minutos); se descarto como evidencia.

Mejoras incluidas: interiores recuperados en sr_fn/sr_lk4/sr_v3, nodos de
rueda duplicados eliminados en sr_sz. Imagenes: docs/verificacion/.

## Fix evo9 (ES): marco de malla y-down (root cause de la carroceria invertida)

El marco de las mallas SR no-rot_fix es x+=atras, y+=ABAJO, z+=derecha
(comentario del propio SR en CarModel_Create.cpp:496). Evidencia ES:

- Anclaje exhaust (2.13, 0.31, 0.40) en ES.car: el escape esta en x_m=+2.13,
  justo donde termina la carroceria (+2.138). Un escape no puede estar en el
  morro => atras=+x_m, frente=-x_m. La componente y=0.31 (bajo el origen)
  deja el escape a ~0.44 m del suelo => y+=down.
- Con y-down, el bbox del cuerpo y_m [-0.902,+0.474] se mapea a juego
  y [-0.47,+0.90]: umbral con 28 cm de altura libre (suelo del juego en
  -0.75) y techo a 1.65 m. Con y-up (mapa antiguo) el umbral quedaba 15 cm
  BAJO el suelo y el techo a 0.53 m del suelo: la carroceria iba boca abajo
  ("el techo de el coche de el lado de las llantas", reporte del usuario).
- Aleron del Evo: 50 verts formando estructura lateral de 1.18 m de ancho en
  la cola (+z juego, y 1.15-1.38 m) y CERO estructura equivalente en el
  morro => frente en -Z confirmado por geometria.
- Techo: masa de verts altos (y>0.7) en z juego [0,+1.5], cabina corrida
  hacia atras, proporciones de sedan con morro largo.

Mapa corregido en convert.py para no-rot_fix: game = (z_m, -y_m, x_m)
(rotacion propia, det=+1). rot_fix no cambia (-x, y, -z). Ruedas no cambian.

Otros hallazgos de esta sesion:

- interiorOffset NO se aplica en SR: vPofs se calcula en CarModel::Create
  (linea 496) pero CreatePart nunca lo usa (parametro muerto). Los GLB
  siguen omitiendolo, igual que el juego original.
- Textura del cuerpo de ES: la embebida en el GLB es exactamente
  ES_body00_red.png (correlacion de pixeles 1.000 con el fuente), el albedo
  rojo; NO la mascara aditiva del intento anterior.
- Root cause de la saga de verificacion: el screenshot de RLSW (renderer
  software del sandbox) guarda el framebuffer invertido en Y, por lo que las
  hojas visuales anteriores mostraban los modelos correctos boca abajo y los
  invertidos "bien". Documentado y mitigado en carsnap (ver
  docs/SANDBOX_LIMITACIONES.md). En la GPU real del usuario esto no existe.

Estado: evo9.glb regenerado y verificado (check_glb 14/14 PASS + pruebas
geometricas + renders legibles en docs/verificacion/evo9_v2_*.png). Pendiente
de aprobacion visual del usuario en su maquina ANTES de replicar el mapa a
brz/sr_s8/sr_fn (mismo marco no-rot_fix).

## Fix evo9 (2a pasada): albedo compuesto como el shader de SR

El usuario aprobo la geometria del evo9 pero reporto texturas mal puestas.
Causa: el GLB incrustaba {code}_body00_red.png tal cual, y esa textura NO es
el albedo: en el material car_body (data/materials/scene/car.mat) es el
carPaintMap (mascara de pintura, canal R); el diffuseMap real es
{code}_body00_add.png (faros, pilotos, molduras, sombreado AO). El shader
(materials/main.shader:396-398, shLerp=mix de shiny/Extra/core.h) compone:

    albedo = add.rgb * add.a + carColour * carPaint.r * (1 - add.a)

(la capa de pintura se ve solo donde la textura add es transparente; SR
ademas intercambia add <-> body00_brake al frenar, CarModel_Update:599).
Verificado empiricamente: con el flip V actual, techo/capo/puertas/cola
muestrean pintura (alfa bajo, R alto); sin flip muestrearian detalles
opacos oscuros (techo alfa 185) - el flip V (1-v) es correcto y se conserva.

carColour (color de jugador en SR) se toma de la carroceria del preview
oficial de cada coche (tabla CAR_PAINT en convert.py; ES = 0.914,0.541,0.043
muestreado de sr_ES.jpg), blanco como fallback.

Resultado: cuerpo naranja con huecos de ventana oscuros, faros y detalles
(del analizador: pintura uniforme + detalles visibles, silueta identica a la
version geometrica, IoU 0.97-1.0). Evidencia: docs/verificacion/ab_evo9_v3.png

## Fix evo9 (3a pasada): el flip V sobraba (correccion de la pasada anterior)

El usuario reporto texturas del bajo/luces/interior por toda la carroceria.
Test por NORMALES DE CARA (mas fiable que el de regiones por vertices de la
pasada anterior, que contaminaba el techo con sus caras interiores): con el
flip 1-v, el 48% de las caras exteriores muestrea detalles oscuros del atlas
y solo 42% pintura; sin flip, 58% pintura y 14% detalles (ventanas/luces,
legitimos). Ogre guarda las UV en espacio imagen (v=0 arriba), igual que
glTF: NO se voltea. Corregido en parse_ogre_full; afecta a todas las mallas
SR (cuerpo, interior, cristal, ruedas).

Interior: la textura ES_interior.png es muy oscura (brillo medio 22/255) y
sin el env-map de SR el habitaculo se ve vacio. Al hornear se aclaran x3.0
(brillo 66) y el material va doubleSided (desde fuera se ven caras traseras
a traves del cristal; raylib ademas no hace culling por defecto, pero queda
explicito en el GLB). El cristal ES_glass.png es 4x4 con alfa 51/255 (80%
transparente), correcto.

Verificado: embebido == compuesto fuente (diferencia 0.00), analizador
confirma paneles uniformes con detalles solo en ventanas/arcos/luces y
formas de salpicadero visibles por el parabrisas. Evidencia:
docs/verificacion/ab_evo9_v4.png

## Regeneracion completa de los 13 coches (metodologia evo9 + parches)

Regenerados desde dato fuente recien descargado (git sparse-clone de
stuntrally/stuntrally para data/cars + data/carsim; walker HTTP con python
requests para vdrift-data SVN: TL2/XS/M3/NS/M7). evo9.glb NO se toca.

Cambios hornados en los 13 GLB:
- Espejo de rueda/freno: la rueda izquierda es malla propia (X negado,
  winding invertido), no instanciadi de la derecha. Antes el lado izquierdo
  mostraba el disco de freno sin rin.
- Cristal opaco ahumado (RGB 28,32,40, BLEND->OPAQUE): las texturas de
  cristal de SR/VDrift eran 100% transparentes y se veia la carretera a
  traves del coche.
- Albedo de cuerpo compuesto como el shader de SR (add.rgb*a + carColour)
  con CAR_PAINT muestreado de los previews oficiales por coche.
- Interior aclarado x3.0 + doubleSided (metodologia evo9).
- Fix de tamaños mixtos de atlas: body00_add.png (1024) vs body00_red.png
  (512) se reescala con NEAREST antes de componer.

Orientacion (verificacion geometrica old-vs-new, Y de accessors):
- SX/brz estaba boca abajo (body Y[-0.69,+0.47], interior hasta -0.83,
  bajo el suelo -0.75); regenerado Y[-0.47,+0.69] con techo arriba, igual
  que evo9. S8/FN idem.
- rot_fix (XZ/V3/SZ/V1/LK4) y VDrift: geometria identica a la anterior
  (correcta), solo se anade el espejo de ruedas.
- sr_v1: el "body" (V1_body.mesh, 4579 verts) SIEMPRE estuvo en el GLB
  con material heredado 'V1_interior'; el informe anterior de "body
  perdido" era un falso negativo por nombre de material. V1 no lleva
  mesh de cristal (asi es el dato fuente).
- Nota: carsnap voltea la imagen (artefacto del renderizador, tambien en
  evo9 que es correcto en el juego); NO usar para juzgar orientacion.

Verificacion: check_glb 14/14 PASS (espejo FL/RL ±1e-3, cristal no-BLEND),
carga raylib 14/14 OK, smoke 25 s exit 124 sin fallos glTF. Capturas 34/
front/rear de los 13 en docs/verificacion/regen/ (rines ambos lados y
cristal opaco confirmados por analizador en muestra brz/sr_v1).
