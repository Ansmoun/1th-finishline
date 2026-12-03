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

## 2. VDrift — VERIFICADA parcialmente (opción JDM clásica)

- Fuente de los 47 coches: SVN de SourceForge
  http://sourceforge.net/p/vdrift/code/HEAD/tree/vdrift-data/cars/
  (el repo GitHub VDrift/vdrift NO incluye la data; solo código y docs).
- En el sandbox no pude descargarla (sin svn ni wget); sí verifiqué su documentación
  desde el código fuente clonado:
  - Objetivo del proyecto: **~3500 faces carrocería+cristales, rueda <1000 faces**
    → ~4-6K tris por coche. Encaja exacto en nuestro rango 4K-15K.
  - Coches basados en vehículos REALES: **Toyota Levin (TL/TL2 = AE86, directo de
    Initial D)**, Mazda RX-7 FD, RX-8, Nissan Skyline R32, 350Z, Honda S2000,
    BMW E30 M3 / 330cxi, Audi TT, Ford Mustang GT/GT40, Chevrolet Corvette Z06,
    Ferrari F40/360/Enzo, Lamborghini Miura, Mini Cooper, Escort MKII Rally, etc.
  - Estructura por piezas como SR: body.joe + glass.joe + wheel.joe + interior,
    una textura PNG 512x512 por pieza, y **brake.png** (versión de la textura con
    luces de freno encendidas) — base natural para el fix de faros y para liveries.
  - Formato JOE v3 binario con especificación pública completa
    (`docs/JOE_format.md`: magic 0x32504449, cabecera, caras, UVs, flags de sombreado)
    → un parser Python de ~100 líneas lo convierte a OBJ/GLB. También hay scripts
    oficiales de Blender: https://github.com/VDrift/blender-scripts
- Limitación para vinilos: textura de carrocería de 512x512 (atlas por pieza).
  Se puede rehacer el atlas a 1024/2048 respetando las UVs existentes.
- Licencia: el juego es GPL; cada coche tiene su about.txt (hay que revisarlos al
  descargar, en la máquina local).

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
   la tanda Initial D por excelencia. Requiere descargar el SVN en tu máquina y un
   parser JOE→GLB (especificación pública, riesgo bajo).
3. **Sketchfab/BlendSwap CC filtrado** para rellenar huecos específicos (policía, taxi,
   coupés 2000s) con revisión de licencia pieza a pieza.

Nota: SR y VDrift ya resuelven también el problema de las luces blancas de cosmo:
traen materiales/texturas de faros separados (SR: glass+brake; VDrift: brake.png).

## 6. Siguiente paso propuesto (requiere tu OK)

- Descargo la data de VDrift (SVN) en tu máquina local y armo el visor de candidatos
  mid-poly (SR convertidos + VDrift convertidos) con el mismo sistema de veredictos
  que ya usaste para cosmo/kenney.
