# INVENTARIO DE ASSETS NECESARIOS — recapitulación (2026-12)

Estado por categoría según veredicto del admin. Fuentes verificadas:
Sketchfab API (CC-BY/CC0, con créditos en `ia-read/scan-assets-cc0/`),
OpenGameArt (CC0), PolyHaven (CC0), Kenney (CC0), portales JP de música.

## 1. COCHES — estado y pendientes

APROBADO:
- Garaje Lexyc16 (16 coches, un solo autor, CC-BY): estándar del juego.
- Extras: S15 Spec R Aero, MR2 SW20, Mustang GT 2005, 180SX, S2000 AP1,
  Civic EG6, Integra DB8 (Lexyc16), Integra DC2 (Victorcstr), R33/R35
  (BlackSnow02), Altezza/Celica/Clio/Aston (Car2022), TT 2003, S2000 toon.

DESCARTADO:
- AZ-1 low-poly (demasiado boxy).
- neon_city (entorno).
- Kenney: NADA de Kenney para coches (regla del admin).
- 240SX/S13 con vinilo estilo Miku: cuidado — ver nota de vinilos abajo.

FALTANTES (búsqueda pendiente):
- Cappuccino (solo piezas/subframes; el "GT Concept" de Manhattanese es un
  concept, no el kei real — pendiente veredicto del admin). SONDEO 2026-12-12
  (BRAVO): no existe ningun Cappuccino EA21R descargable completo en
  Sketchfab (queries "Suzuki Cappuccino"/"EA21R"/"カプチーノ": solo subframe,
  shifter y downpipes + el concept). Unico candidato completo: "2009 Suzuki
  Capuccino GT Concept | Manhattanese" (_rememberWHO_yo, uid
  039e011e4545497ca288f9e131dcfe5b, CC-BY): 97 mallas / 42420 tris, sin
  extensiones requeridas, materiales genericos (Material.0XX) PERO ruedas ya
  separadas por esquina y pieza (2 x-centros x 2 y: neumatico d0.42,
  rin cara d0.343 x2, rin barril d0.399, disco d0.135, buje d0.056, caliper
  naranja 0.615/0.378/0.015), cristal alpha 0.25, cuerpo rojo (malla mayor
  9668 tris) con acentos azules 0/0.572/0.837. Clasificable por color/bbox
  (mismo flujo S15). Lamina cruda: ia-read/lamina_cappu_concept.png. Es un
  concept widebody, NO el kei real: veredicto del admin (integrar o descartar).
- Alto Works: RESUELTO con el alternativo supercarmodels "2017 Suzuki
  Alto Works" (uid 0fda9e9048524ddba8f13e64de958f70, CC-BY): 20629 tris,
  clusters de rueda PERFECTAMENTE simetricos (1490x4 rines / 362x4
  neumaticos, r95 0.75/1.09), wheeltest 8/8 sets. Integrado como coche 27
  (assets/cars/alto2_toon.glb, lamina ia-read/lamina_hito5j_alto2.png). El
  EddyNL sigue descartado (preset alto como registro).
- S14: RESUELTO con el "Nissan 200SX Silvia S14" de Lexyc16 (uid
  f2a917a924734a89a020e7f970e55e7c, CC-BY 4.0): 18229 tris, 0.72 MB, ruedas
  ya separadas 3 piezas x 4 esquinas (ruedas=12 ciclo exacto), materiales
  genericos Material.0NN clasificados por sonda color+bbox (preset s14lx).
  Integrado como coche 29 (assets/cars/s14lx_toon.glb, lamina
  ia-read/lamina_hito5l_s14lx.png). El de ScanGallery sigue descartado.
  Otros Lexyc16 CC-BY disponibles sin integrar:
  Z Proto (36.9k, DESCARTADO por tiempo: ruedas fusionadas en la
  carroceria, requeriria corte geometrico tipo r34), SC300 (51.8k).
  911 (930) Turbo 1975: RESUELTO con Lexyc16 (uid
  de1ffd344c41481892511f7fd332c136, CC-BY 4.0): 61218 -> 38283 tris,
  1.40 MB, ruedas ya separadas x3 piezas (ruedas=12 ciclo exacto,
  rin_glb_probe 165 sets fallos=0), rin compartiendo Material.002 con trim
  -> rules_on "mesh". Integrado como coche 33 (assets/cars/p930_toon.glb,
  lamina ia-read/lamina_hito5p_p930.png).
  Evo IX 2006: RESUELTO con heynic/vecarz (uid
  c2b6b2d2cb384b2581913eda244de796, CC-BY 4.0): 30469 tris SIN decimar,
  1.90 MB, 226 mallas con materiales semanticos (Car_Body_Paint x107,
  Tyre_Wall/Tyre_Tread, Discs, Suspension, Lights_*), ruedas ya separadas
  por esquina (rin+2 tires+disco x4 = ruedas=12 ciclo exacto, rin_glb_probe
  170 sets fallos=0). Los otros dos "Wheel" son retrovisores con el mismo
  material: reglas exactas de rin primero. Morro +Y (yaw 0). Integrado como
  coche 34 (assets/cars/evo9h_toon.glb, lamina ia-read/lamina_5q_evo9h.png).
  Evo 6 1999: RESUELTO tambien con heynic/www.vecarz.com (uid
  c3d5dcd8ff724bc88c46760d92fc5188, CC-BY 4.0): 80904 -> 29631 tris
  (decimado cuerpo/interior/rines), 2.17 MB, 99 mallas a escala ~1/120,
  ruedas ya separadas por esquina (rin+tyre+rotor x4, ruedas=12 ciclo
  exacto, rin_glb_probe 175 sets fallos=0). OJO: el nombre de malla lleva
  el nombre glTF ORIGINAL del material ("_mm_ext_ext" = cuerpo) y hay
  variantes wheel1/wheel2/tyre1/tyre2 (preset evo6h, yaw 180). Integrado
  como coche 35 (assets/cars/evo6h_toon.glb, lamina
  ia-read/lamina_5r_evo6h.png).
  S2000: RESUELTO con JUSTGAME (uid 35b2e59eddd24c74a9544db7d789a13c,
  CC-BY 4.0): 25565 tris SIN decimar, 3.56 MB, 341 mallas con ruedas
  pre-separadas por pivot (tyres/Chrome/caliper x4, ruedas=12 ciclo
  exacto, rin_glb_probe 180 sets fallos=0). Solo 6 materiales genericos
  clasificados por nombre de malla (preset s2k, yaw 180). Sin mallas de
  faros nombradas: sin flares (como Elise). Integrado como coche 36
  (assets/cars/s2k_toon.glb, lamina ia-read/lamina_5s_s2k.png).
  DESCARTADO MR2 SW20 supercarmodels (uid 9f063dc76dc64af69b0bea6aec50d63f,
  CC-BY): 6 mallas / 10249 tris con transformaciones rotas por malla
  (d=(7.6,16.6,4.2) en una de ellas), ruedas fusionadas en la
  carroceria, rip tematico Initial D. Requeriria reconstruccion completa.
  DESCARTADO 3000GT 1999 throwbackthursdaymodels (uid
  51bd360e553741caa77b8f85eaf184b1, CC-BY): transformaciones rotas por
  malla (d=(17.5,7.3,2.5)), Rim x1 + Tire x1 FUSIONADOS (4 ruedas en una
  malla de 9360 tris). Mismo problema que el MR2.
  R32 GT-R 1989: RESUELTO con David_Holiday (uid
  d739b0650f6b49e7a3b80d46106ed749, CC-BY 4.0): 22714 tris SIN decimar,
  0.59 MB, 25 mallas con ruedas ya separadas x3 piezas (outer/inner/cap,
  ruedas=12 ciclo exacto, rin_glb_probe 185 sets fallos=0). Cuerpo
  granate -> blanco, barra trasera roja .011, faros .007/.009/.010
  (preset r32dh, yaw 180, escala 1.37 normalizada). Integrado como coche
  37 (assets/cars/r32dh_toon.glb, lamina ia-read/lamina_5t_r32.png).
  DESCARTADOS Civic EK9: Ashminggu/riftocloes (uid
  e3ed099d798b4c1cbd8cfa3ae1741314, CC-BY: descompuesto en atlas, todas
  las mallas de 12 tris con UN material compartido, sin semantica para
  clasificar) y tangwang920 (uid 3c63ce3347a84af6a845c8e31a783bc7,
  CC-BY: materiales semanticos hM_* PERO transformaciones de objeto
  rotas, todas las bboxes degeneradas d~0.01).
  DESCARTADOS por licencia NonCommercial: Evo X 2008 outpiston (27.5k,
  9ac3d7be859d4b018c480cf865d5b309, BY-NC-SA) e Impreza 2011 Hatchback
  ddiaz-design (34.3k, f7ce18246466400e8a2b99337b183b74, BY-NC-SA).
  "Evo IX MR 2006" ddiaz-design (f0509bed976d453c92dfcd83a5ac14e5, CC-BY):
  DESCARTADO con numeros — 464 mallas / 51920 tris, bounds Y,Z exactamente
  +-1.00 (geometria parasita/gizmos), 156+168 micro-mallas instanciadas de
  rueda/caliper, y el material interno dice "LancerEvolutionVIIF2_2002"
  (Evo VII, asset mal etiquetado por el uploader). Ruedas si separadas
  (rim badge x8) pero el coste de limpiar 464 mallas no compensa para un
  Evo duplicado (flota ya tiene Evo 9 x2 + Evo 6).
  Pendientes CC-BY sin integrar (verificar ruedas separadas antes de
  invertir tiempo): Impreza WRX STI 2006 ddiaz-design (52.4k, uid
  e1486bac59734e188401721aa3efd59f).
  NSX 1990: RESUELTO tambien con Lexyc16 (uid 1cc15628a00a4739a6b6c01128927c8d,
  CC-BY 4.0): 100362 -> 38740 tris (decimado agresivo, rines de 10.7k tris
  x4), 1.56 MB, ruedas ya separadas x4 piezas (ruedas=12 ciclo exacto,
  rin_glb_probe 160 sets fallos=0), faros retractiles .017, preset nsx.
  Integrado como coche 32 (assets/cars/nsx_toon.glb, lamina
  ia-read/lamina_hito5o_nsx.png).
  RX-7 FC: RESUELTO tambien con Lexyc16 (uid 8ac0df459f514950ab83ac37109a06ab,
  CC-BY 4.0): 40926 -> 37351 tris (decimado ligero interior/chasis/cristal),
  1.99 MB, ruedas ya separadas (rin .005 + tire .006 x4, ruedas=8 ciclo
  exacto), plano de sombra gigante eliminado (drop_matsubstr .010), morro
  +Y (parabrisas .015 texturizado alpha 0.42). Integrado como coche 30
  (assets/cars/fc_toon.glb, lamina ia-read/lamina_hito5m_fc.png).
- Miata MX-5 NA: RESUELTO con Lexyc16 (uid d51fcd44b74f4daf8012c41e0400c041,
  CC-BY 4.0): 51168 -> 36866 tris (decimado cuerpo/interior/rines), 1.15 MB,
  ruedas ya separadas x3 piezas (ruedas=12 ciclo exacto), nombres
  Cube.NNN_Material.NNN -> rules_on "mesh" (barra roja del piloto separada
  del cuerpo compartiendo Material.002), plano vertical parasito eliminado.
  Integrado como coche 31 (assets/cars/mx5_toon.glb, lamina
  ia-read/lamina_hito5n_mx5.png).
- Más generaciones de Impreza/Lancer si aparecen limpias.

CUBIERTOS 2026-12-12 (sesion BRAVO, pipeline toon, veredicto estetico pendiente
del admin — laminas en ia-read/lamina_hito5b..f):
- RX-8: rSquare, CC-BY, 9055 tris (assets/cars/rx8_toon.glb).
- Lotus Elise S2: ImperialBlue3D, CC-BY, 4968 tris (assets/cars/elise_toon.glb).
- Integra DC2: supercarmodels, CC-BY, 16198 tris (assets/cars/dc2_toon.glb).
- Acura RSX: SidewalkNZ, CC-BY, 23309 tris (assets/cars/rsx_toon.glb).
- Mitsubishi FTO GPX: niev, CC-BY, 38744 tris (assets/cars/fto_toon.glb).
- Nissan Silvia S13 K's: supercarmodels, CC-BY, 21906 tris
  (assets/cars/s13_toon.glb).
- Nissan Silvia S15 Spec-R: supercarmodels, CC-BY, 29177 tris, 1.74 MB
  (assets/cars/s15_toon.glb, lamina ia-read/lamina_hito5i_s15.png).
- Suzuki Alto Works 2017: supercarmodels, CC-BY, 20629 tris, 4.06 MB
  (assets/cars/alto2_toon.glb, lamina ia-read/lamina_hito5j_alto2.png).
- Honda Beat PP1: supercarmodels, CC-BY, 38888 tris (desde 989k), 1.5 MB
  (assets/cars/beat_toon.glb, lamina ia-read/lamina_hito5k_beat.png).

DESCARTADO 2026-12-12 (sesion BRAVO):
- Silvia S14 (ScanGallery, uid 1984cb98ab3b4bd4ba03c55f1b4cd5a6, CC-BY,
  19888 tris): UNA malla, UN material, UN textura atlas — sin semantica
  para clasificar carroceria/ruedas/luces/cristales (ni rules_on mesh
  posible: es una sola malla). Requeriria segmentacion de textura; no
  vale frente a S13/S15 ya integrados.

NOTA VINILOS: el recolor selectivo blanco (pipeline TOON-PIPELINE.md §5)
elimina cualquier vinilo que sea PINTURA en la textura base (naranja→blanco
generaliza a "hue→blanco" por zona). Si el vinilo vive en textura aparte o
canal decal, se limpia igual pero hay que detectar la textura extra en la
sonda de materiales. El 180SX de BlackSnow02 y el S13 con vinilo Miku se
pueden limpiar por esa vía ANTES de descartarlos.

## 2. TUNING — estado y pendientes

APROBADO:
- 10 rines DevPoly3D, pack alerones DevPoly3D, wheel pack Razor99,
  rin Spoon SW388, alerón BCL, parachoques S14 Zenki Vertex (solo S14).

DESCARTADO: ruedas todoterreno (1 del pack), todo Kenney-coches.

FALTANTES (búsqueda pendiente):
- Parachoques delanteros/traseros: PARCIALMENTE RESUELTO 2026-12-12 tarde
  (BRAVO): assets/tuning/bumpers trae S14 Supermade, 3 lips Evo VI,
  rear-universal (Dubina), rear-kit (Innova) y el par frear separado
  (bumper-front-frear + bumper-rear-frear, 1.70 m de ancho). Descartado el
  bumper "FR Legends" (derivado de otro juego).
- Capós con toma de aire: RESUELTO 2026-12-12 tarde (BRAVO):
  assets/tuning/capos/ capo-scoop-a/b/c (~1900-2270 tris, normalizados a
  ~0.57x1.20x0.35 m, laminas ia-read/laminas-capos-2026-12-12/).
- Escapes: RESUELTO 2026-12-12 tarde (BRAVO): assets/tuning/escapes/
  escape-tg001 (766 tris), escape-drift (8960, sistema completo 4.86 m),
  escape-muffler (7560); laminas ia-read/laminas-escapes-2026-12-12/.
- Alerones GT grandes: RESUELTO — 4 evo6 (tarde) + 4 universales 2a tanda
  (jolly/uni1/uni2/gt3rs) sumados a los 8 ya separados (5 BCL GT + 3
  DevPoly). Total 16 opciones de aleron.
- Interior de carreras: RESUELTO 2026-12-12 tarde (BRAVO):
  assets/tuning/interior/ jaula/baquet/volante universales.
- Faldones (side skirts) y overfenders: SIN OFERTA — 11 queries en
  Sketchfab 2026-12-12 (side skirt(s), car skirt, aero parts, over fender,
  fender flares, wide body kit, rocket bunny...) solo devuelven coches
  completos o ropa; unico "kit" es el spoiler Oppenheimer ya usado. Solo
  fabricacion propia o donacion del admin.
- Vinilos/stripes: SIN OFERTA — queries "car decal/racing decal/vinyl
  sticker/race livery decal/itasha decal" sin resultados descargables con
  licencia valida. Los vinilos del juego siguen siendo procedural
  (vinyl.c, territorio ALFA).
- Underglow/neones: geometria inventada con cubos para luces VETADA por
  el admin; requiere emision real (pendiente decision de pipeline).

## 3. ENTORNO — estado y pendientes

APROBADO:
- 3 casas japonesas reckzilla (instanciables), santuario, torii, props de
  calle JP, assets de tráfico JP, pack ciudad JP, árboles low-poly,
  máquina expendedora.
- Texturas asfalto PolyHaven CC0 (asphalt_01, aerial_asphalt_01).

DESCARTADO: neon_city.

- Barandas / guardrails / vallas de carretera (crítico para pistas de
  montaña tipo touge): RESUELTO PROCEDURAL — el guardarraya W-beam real
  (perfil AASHTO M180, postes cada ~2 m, extrusion con peralte y
  subdivision adaptativa en horquillas, reflectantes ambar B7 de noche)
  vive en src/japon.c C3 desde 2026-12-08 (kRailT/kRailY, RailSteel).
  ALTERNATIVAS GLB sondadas 2026-12-12 (BRAVO, NO integradas ni en
  assets/ — solo si el admin quiere rails instanciables con textura):
  "Parapet Guardrail Unit" teroker01 (uid b2a5382fdfdf46c0ac403c45986abbbe,
  CC-BY: 1 malla / 540 tris, segmento 2.8x0.54x1.12, estilo parapet JP) y
  "GuardRail and Terminal" xplanepilot (uid 693dee3dc6a1495f90ab0ba1f8237cb4,
  CC-BY: 2 mallas / 2936 tris, W-beam 4.34 m con terminal). Ambas limpias.
- Rocas y acantilados (low-poly, instanciables): PARCIAL — assets/decor/
  nature ya trae Rock_1..Rock_4 y Rock_Moss_1 cargados por el loader de
  arbustos (japon.c BUSH_GLBS); faltarian acantilados grandes.
- Calles japonesas COMO MALLAS (carretera touge con línea central, puentes,
  túneles), no solo texturas.
- Decorativos varios: postes eléctricos, señales JP, guardaganados (?), muros,
  buzones, aires acondicionados, cables.
  PARCIAL 2026-12-12 tarde (BRAVO): assets/decor/calle/ trae poste
  eléctrico PBR (9.09 m), semáforo JP, buzón JP y el kit "Japanese Street
  Props" (alienkatgames) separado en 17 props (marcas viales planas,
  poste 11.4 m, farolas, semáforo peatonal/vehicular, store-sign,
  transformador, fusebox, cables). Sin integrar en decor.c/japon.c.

## 4. PERSONAJES ANIME — NUEVO FRENTE, con advertencia

La mayoría de modelos de personajes anime en Sketchfab son rips de juegos
(Project Diva, etc.) — mismo riesgo que los autos rippeados, pero más severo
porque los personajes SÍ tienen identificación clara de origen.
Alternativas limpias a explorar:
- Personajes originales estilo anime con CC-BY (existen autores).
- VRM con licencia declarada (VRoid Hub tiene licencia por modelo; el motor
  ya usa VRMs — arreglar el pipeline VRM buggeado puede valer más que
  reemplazarlos).
- NPCs como siluetas estilizadas propias (toon + colores planos), que es lo
  que exige la identidad del juego de todos modos.

## 5. INTERIORES — NUEVO FRENTE

Faltantes: taller (garage interior con lift, llantas, compresor), habitación
del protagonista, adornos de interior, objetos random de relleno (clutter:
cajas, bidones, neumáticos apilados, estanterías, karting posters).
Búsqueda pendiente; misma metodología (CC-BY/CC0 + sonda + captura).
PARCIAL 2026-12-12 tarde (BRAVO): assets/decor/clutter/ trae pila de
llantas, bidón rustido, caja de herramientas y 3 pilas de basura (7 GLB);
sin lift ni estanterías ni habitación (búsqueda pendiente).

## 6. MÚSICA — verificación de portales JP (hecho hoy)

| Portal | Estado | Licencia declarada |
|---|---|---|
| Dova-Syndrome (dova-s.jp) | VIVO (HTTP 200) | 商用/無料/利用規約/ゲーム visibles — uso en juegos declarado |
| H/Mix Glassism (hmix.net) | VIVO (HTTP 200) | idem + crédito |
| Amacha (amachamusic.chagasi.com) | VIVO (HTTP 200) | idem |
| Maou Damashii (maoudamashii.com) | HTTP 502 (caído o bloqueado desde el sandbox hoy) | reintentar otro día |

Pendiente: veredicto del admin sobre las 9 piezas OGA (backlog #18) y luego
barrido Dova con filtro eurobeat 150-180 BPM sin vocales, según
docs/PROPUESTA-MUSICA-JAPONESA-LIBRE.md.

## 7. UI 2D — estado

Ya documentado: CONTRATO-UI.md, PROPUESTA-UI-ARCADE2000.md, U1-TIPOGRAFIA.
Faltantes si el estilo arcade-2000 lo pide: iconos (velocímetro, ícono
de pieza, dinero), texturas de HUD, marcos de menú. Kenney UI packs son
CC0 y sirven para UI (la regla de "nada Kenney" fue para COCHES).

## 8. Metodología invariable (recordatorio)

Toda nueva categoría sigue el mismo flujo: búsqueda con filtro de licencia
→ descarga → sonda (caras, texturas, materiales) → captura cruda → lámina
→ veredicto del admin → alta con créditos. Nada entra al juego sin entrada
en LICENSES/creditos.
