# ENTREGA BRAVO — sesión 2026-12-09 (jornada pasiva 7h30m)

Ventana: inicio 06:16 UTC (continúa sesión abierta desde la madrugada),
cierre 12:53 UTC 2026-12-08. HEAD final: ver §10.

Previa obligatoria: clon actualizado (`git pull --rebase`), raylib
compilada (`/workspace/raylib`), `build.sh` PLATFORM_MEMORY con **0
warnings**, smoke 25 s (**exit 124**), batería de tests de CI **verde
35/35** (los 4 harness de `tools/cars/` recompilados desde su ruta real
tras un fallo de ruta de mi script, no del repo). Sin verde no se empezó.

---

## 1. C4 — Composición del mundo por vista (FEEDBACK C4) — COMPLETO

Commit `03cf1da` (con WIP previo `73b4642`).

- **Crestas (15 miradores)**: máximo local del perfil (ventana ±150 m,
  prominencia 12 m, separación 250 m) con silencio visual de 55 m
  (0 árboles 3D / bushes / billboards ×0.15 en el anillo 12-45 m: 16
  sondas × 4 radios por cresta = **100 % despejadas**).
- **Hitos fotográficos (8)**: árbol solitario grande (scale 2.1-2.5,
  frondoso) en las horquillas más cerradas (r<70 m, ápice local no
  estricto, sep 200 m), lado exterior a half+14 m. Verificación antes de
  aceptar: `Tree3DCandidate()` (colocable) + `RoadQuery` (dist 12-30 m) y
  nunca a <60 m de una cresta (el bypass de hito rompería el silencio).
- **Bosque aprieta la vía**: near=38 > far=18 (probe pareado 14 m vs 70 m).
- Causa raíz del fallo anterior (silencio=0): sondas a 34/45 m de la
  cresta 4 caían a 5.5/8.6 m del hito 1 (<9 m, bypass del hito). Fix:
  comparación de ápice no estricta con ventana de cresta, gates nuevos de
  verificación, contadores de rechazo como telemetría (apex=44 rejTree=14
  rejDist=0 rejCrest=1 → 8 hitos finales, todos probe=1).
- Test C4 en `tools/japon_test.c`: **TODO OK — crestas=15 silencio=1
  hitos=8 onRoad+probe=1 near=38>far=18**. Herramienta de diagnóstico
  temporal `tools/c4_diag.c` borrada tras el hallazgo.

## 2. C2 — "Trancón de barreras": causa raíz medida y arreglada — COMPLETO

Commit `2ddaa9a`.

- **No era el instanciador**: en `roads.bin` el bucle de la cima de Akagi
  recorre dos corredores dos veces (carriageways paralelos de OSM: ida y
  vuelta anti-paralelas a 0.9-1.6 m en XZ con dY<0.1 m, tramos de 168-232
  m). Dos lechos de half=5 m se solapaban y los W-beam de ambas patas se
  intercalaban. Diagnóstico con rejilla espacial: 394 puntos de ruta con
  otra pata a <3 m (mín 0.02 m); 2 zonas verdaderamente duplicadas
  (dot≈-1.0, d<3.5 m) frente a 13 cruces a nivel legítimos (dot med 0.42).
- **Fix reproducible** (post-proceso del asset versionado):
  `tools/mundo_japon/dedupe_corredor.py` — desplaza lateralmente la pata
  de vuelta a separación 11 m (corredor bidireccional 5+5+1) con offset
  pleno dentro de la zona y rampa sinusoidal de 64 m (TAPER=8 pts) en la
  región divergente (C0 garantizado). Los cruces a nivel amplios se
  conservan. Backup del original en /tmp antes de tocar.
- **A/B**: pares anti-paralelos <9 m a misma cota **129 → 5** (residuo =
  transiciones de rampa), pts con solape plano **108 → 22**, 71 pts
  movidos (máx 10.10 m), s final +0.01 %.
- Regresión: japon_test TODO OK (75; incluye walktest C3 revalidado sobre
  los lechos movidos), phys_test OK, mundo_test OK, smoke 124.

## 2b. C2 residual — pinches anti-paralelos a misma cota (pase 2) — COMPLETO

Commit `55125ce`.

- **Riesgo**: 3 zonas donde la pata de vuelta queda a <10.2 m
  (= halfL+halfR, solape de lechos) a misma cota con la pata de ida y
  anti-paralela (dot<-0.85): allí los W-beam de ambas patas pueden
  intercalarse (mini-trancón). Escáner numpy independiente: corredor 1
  taper (dmin 9.54), zona A (dmin 4.97), zona B (dmin 1.93).
- **Fix**: pase 2 "pinches" en `tools/mundo_japon/dedupe_corredor.py`
  (find_pinch_zones + displace_zone): desplaza la pata de vuelta a
  SEP_MIN=11 m con taper sinusoidal TAPER=8. Gates anti-regresión:
  sólo multi-par o dmin<6 (un pinch marginal dmin 8.08 single-par queda
  intacto), y guard j<=i+2 para no tocar cruces anchos legítimos.
- **A/B**: 3 zonas de riesgo -> **0**. 4 desplazamientos: corredor1
  36 pts/1.46 m, zona A 20 pts/7.05 m, zona B 19 pts/9.07 m, descenso
  18 pts/1.87 m. s final 52687.4 -> 52688.5 m (+0.002 %). Los 20 pts de
  solape plano restantes son cruces anchos legítimos (dot>-0.55).
- **Bonus**: al fallar ghost_test con el asset nuevo se diagnosticó (por
  instrumentación de track.c/RunLap) una carrera del PROPIO test: el poll
  tras el cruce esperaba la traza legada `ghost_3.bin` en vez de la del
  coche activo; con coche 2 la legada ya existía y el ghost de 10 Hz nunca
  muestreaba el wrap -> `ghost_3_2.bin` no se escribía. Fix:
  `GhostFileSizeRun()` espera el archivo del coche activo. A/B: TODO OK con
  asset nuevo y viejo (el fix es independiente del asset).
- Validación: japon_test/phys_test/drift_test/mundo_test/ghost_test TODO
  OK, build.sh 0 warnings, smoke 25 s exit 124.
- Continuidad del taper (numpy sobre el asset): 3 runs desplazados
  (zona A+B 35 pts, max 9.07 m; corredor1 34 pts, max 1.46 m; descenso
  16 pts, max 1.87 m). Salto lateral maximo 1.70 m/pt = pico de derivada
  del taper sinusoidal diseniado (pi/2 * 9.07/8 = 1.78): rampa suave, sin
  discontinuidades (C0/C1). Mobiliario y senales se derivan de la ruta en
  runtime (FurnitureBuild usa s_routeP, solo nucleos urbanos) -> los
  desplazamientos no dejan props flotantes. A/B visual zona A (captura
  punto 9657,4525, asset viejo vs nuevo): 73.0 % px distintos.
- Revalidación C8 sobre el asset con pinches (minimap_snap): u=0.55 ->
  r=42.4 m ROJO (997 px del icono en captura), u=0.085 -> r=40.5 ROJO
  (1049 px), u=0.45 -> r=113.7 acento; rotación activa (phi 185/257/240
  grados). GPS y secciones íntegros tras el +1.1 m de ruta.

## 3. C7 — Secciones nombradas por hitos reales de Gunma — COMPLETO

Commit `8584789`.

- Boundaries derivados del perfil (no fracciones fijas): Pueblo de Ogo
  [0, 0.7 km), Subida al Akagi [0.7, 11.4), **Cima del Akagi [11.4, 31.3)**
  (macizo ≥1350 m, contiene el máximo real 1500 m en s=27.7 km), Bajada al
  Onuma [31.3, 41.6), Orilla del Onuma [41.6, 50.3), Regreso a Ogo
  [50.3, fin). Fallback genérico por tercios si no hay macizo.
- **API para ALFA (GANCHO, include/japon.h)**: `JaponSectionCount()`,
  `JaponSectionName(i)`, `JaponSectionStart(i)`, `JaponSectionAt(sM)`,
  y (pulido posterior, `85117e0`) **`JaponRouteLength()`** para convertir
  la fracción de `JaponProgressAt` a metros de sección.
- Test nuevo en japon_test: contigüidad, nombres no vacíos, alt máxima
  dentro de Cima, SectionAt en extremos. bench imprime las 6 secciones.
  TODO OK (76).

## 4. C8 — Minimapa rotativo centrado en el coche — COMPLETO + pulidos

Commits `d10c16a`, `85117e0`, `a5af4b4` (hud.c/main.c sin tocar; misma
firma `JaponDebugMinimapDraw`).

- Vista local rotativa ±420 m (1 px ≈ 3.8 m) con recorte circular
  (scissor + anillo), rumbo desde la tangente de la ruta (conservado si
  el jugador está a >60 m de la vía), fondo preview.png con zoom+rotación
  solidaria, trazada completa (base blanca 0.75) con tramo próximo de
  400 m resaltado, GPS de próxima curva (primer pico r<120 m en 500 m)
  con icono C + distancia sujeta al borde, POIs y mobiliario en vista,
  triángulo del jugador fijo, N dinámica. Leyenda estática retirada.
- **Verificación de rotación**: `minimap_snap` imprime phi y el delta
  rotado a +200 m: u=0.336 phi=49.9° → (rx=96, ry=-9) — la ruta en las
  horquillas gira a la derecha de verdad y el render coincide.
- **Pulido 1** (`85117e0`): etiqueta de la sección actual bajo el anillo
  (usa C7). A/B por captura+numpy: "Cima del Akagi" 201 px ancho 76;
  "Subida al Akagi" 237 px ancho 82; mismo centro x=838.
- **Pulido 2** (`a5af4b4`): severidad del GPS — horquilla ciega r<55 m =
  RED semántico; 55-120 m = UI_ACCENT. A/B numérico: control u=0.45
  (r=137.2 m, sin icono) **0 px rojos**; horquilla u=0.55 (r=42.4 m)
  **126 px rojos**; horquillas u=0.085/0.116/0.339 → r=40.5/25.5/16.3 m
  (ROJO, verificado con la réplica del bucle en minimap_snap).
  Fronteras de sección: raya perpendicular blanca ENCIMA del resaltado
  dorado; +25/+21 px blancos full-alpha con frontera en vista
  (u=0.5915/0.5925).
- **API para ALFA (GANCHO, include/japon_debug.h)**:
  `JaponDebugMinimapSetSize(px)` (120-420, default 220).

## 5. H2 — Adopción del acento unificado (patch de ALFA) — COMPLETO

Commit `5da9701`. `GOLD` #FFD700 → `UI_ACCENT` #FFB300 en japon_debug.c
(resaltado de tramo, GPS, marcador de taller) y pois.c (etiquetas de
marcadores del mundo). Los `SKY_GOLD`/`AMB_GOLD` de japon.c son colores de
cielo/ambiente, no de UI: sin cambio. RED reservado a peligro.
Verificación por píxel (captura RLSW, R/B intercambiados): UI_ACCENT
(0,179,255) = **412 px presentes**; GOLD viejo (0,215,255) = **0 px**.

## 6. QA dirigido BRZ / BMW (objetivo autoimpuesto) — COMPLETO

Commit `271873b`. Doc: `docs/verificacion/coches/QA-BRZ-BMW-BRAVO.md`.

- **Luces**: los 3 GLB (brz/sr_xz/sr_lk4) no traen materiales de luz y es
  por diseño — las luces son procedurales (`ModelDrawCarLights`,
  model.c:593) posicionadas con la bbox real y `dimsValid` (brz 4.47 m,
  sr_xz 4.75 m).
- **Bajo**: cierre geométrico verificado parseando el binario del GLB
  (caras normal.y<-0.7 en banda inferior del 8 % de altura): brz **226**,
  sr_xz **95**, sr_lk4 **644** — ninguno es concha abierta.
- **E2 Z-fighting de rines revalidado** (`rim_zprobe` recompilado):
  sr_xz **3080→0**, sr_lk4 **3072→0** caras coplanares con el rin
  procedural; flota 16/16 `ZFIX OK`; wheeltest 16/16.
- **Quirk magenta sr_xz (94 px) diagnosticado**: speckle aislado del
  sampler RLSW en costuras de caliper (NN mediana 1.0 px, densidad 0.004,
  sin blobs, calipers rojos intercambiados (0,0,255)), no región de
  textura faltante. Sin acción sobre asset ni render.

## 7. Fixes confirmados del orden — verificados (preexistentes)

- **C3 geometría real** (sesión anterior, criterios a/b/d): walktest
  calzada **21234 → 0 violaciones** (`28561ce`); W-beam extruido sin
  facetarse (criterio a, `1afad9b`); presupuesto bench no peor (§9).
- **Llantas**: `wheelSpin +=` (fix del signo, CERRADO en backlog #7).
- **Árboles GLB Kenney** y **niebla/noche defaults**: corregidos en
  sesión anterior; F2 de ALFA (`ad2cfdb`) añade selectores de hora/clima
  que consumen mis APIs `JaponSetTimeOfDay/ClockAuto/Rain/RainAuto`.
  **Evidencia fresca de perceptibilidad** (captura_japon + numpy, vistas
  town 960x540): noche 21.5 h vs atardecer 17.5 h → cielo 123.4→40.2 de
  luz (−67 %), px oscuros (lum<40) 4304→93506 (**×21.7**), brillo medio
  94.5→74.3 — la noche se percibe sin volver a la noche perpetua
  rechazada. Lluvia 0.7 vs despejado → **40.00 % de px distintos**
  (207368), brillo 94.5→102.6 (lavado atmosférico). La niebla de
  distancia no se manifiesta en la vista corta del pueblo (contraste de
  horizonte 7.36 vs 7.39) — validada en la sesión anterior desde
  miradores de cota.
- **Peralte en horquillas (C6)**: causa raíz medida (`19a00d9` — BankBuild
  se llamaba antes de `s_dataLoaded` y `s_bank` sin copiar; clamp
  ±0.22→0.26, `6646598`): probe en 242 horquillas, |delta9m| medio
  **0.125→0.624 m (5.0×)**, sección en ápice i=2725: caída 2.44 m en 12 m.
- **Peatones descartados**: commit `defa957`; stubs `JaponPedCount/Pos`
  devuelven 0 por compatibilidad del gancho de ALFA.
- **A3 suspensión quarter-car por eje** y **A1/A2 drift equilibrio
  continuo + trail-braking + RWD/FWD/AWD**: preexistentes y verificados
  (car.c:61, car.c:48 CAR_DRIFT_TRAIL_BR, factores power-over por
  tracción; phys_test/drift_test verdes en la batería).
- **B4 alerones**: spoiler_anclaje **64/64, 16 coches** (diseños
  oem/ducktail/GT/biplano/lip).

## 7b. C3 Mundo — guardarraya W-beam REAL en la pista Mundo — COMPLETO

Commits `533299c`, `a0a0c40` (08:00 UTC), `bff3958` (08:02 UTC).

- **Hueco detectado**: la MÁXIMA PRIORIDAD pedía geometría real de
  carretera Y barrera en TODAS las trazadas; el touge lo tenía (C3 de
  sesiones previas) pero la pista Mundo (prototipo) solo tenía
  delineadores cada 8 m — sin barrera.
- **Fix**: `BuildRailsMesh` en world.c (mi territorio; patrón copiado de
  `RailCross`/`RailPost` de japon.c): perfil W-beam AASHTO M180 (canto
  0.31 m, cresta superior 0.75 m, crestas hacia la calzada) extruido a
  ambos lados del ribbon a edge+0.10 m, altura interpolada entre
  `RoadYAtS` de los extremos del segmento, subdivision adaptativa
  (sagitta < 5 cm, max 8), postes cada 4 m de arco (2 quads cruzados,
  8 tris) detrás de la viga a edge+0.24 m. Color acero por vértice con
  niebla horneada de `MB_Vert` (igual que el resto de mallas del Mundo).
- **Evidencia**: `WorldRailsTris()` = 38272 tris (check nuevo en
  world_test: 20k-400k); presupuesto total de región 359080 < 600k tris
  (world_test TODO OK). build 0 warnings, smoke 25 s exit 124.
- **Regresión E2E** (harness autoplay de ALFA, binario real, 40 s/modo):
  6/6 modos rc=124 sin segfault y evento armado (entrega_ogo,
  sprint_alpina1_mitad, reto_alpina1, velocidad_mundo_recta,
  duelo_rin_mundo, drift_mundo_touge).
- **Lineas viales en GEOMETRIA en el Mundo** (`6084059`, 08:20 UTC):
  la MAXIMA PRIORIDAD pide lineas de la calzada en geometria en TODAS
  las trazadas; el touge lo tenia (C3 previo) pero el Mundo las pintaba
  en textura procedural. Portado el patron touge (japon.c C3):
  `BuildLinesMesh` en world.c — borde continua blanca a 0.45 m del canto
  (ancho 0.15 m) y central discontinua 5 m trazo / 5 m hueco anclada a
  la metrica s, doble cara, +0.015 m sobre el asfalto; la textura queda
  como asfalto base (fuera doble dibujo). APIs `WorldLineTris()` /
  `WorldLineVertsNear()` (world.h). Evidencia: world_rail_qa 9/9 TODO
  OK (borde L=18 R=12, desvio lateral max 0.0096 m, central 14 verts,
  h 0.055 sobre calzada); world_test 371388 tris < 600k; build 0
  warnings; smoke 124.
- **Regresion E2E tras lineas+bordillos+composicion** (08:33 UTC,
  binario real, 40 s/modo): 6/6 modos rc=124, "evento armado" y 0
  segfault (entrega_ogo, sprint_alpina1_mitad, reto_alpina1,
  velocidad_mundo_recta, duelo_rin_mundo, drift_mundo_touge).
- **Bordillos rojo-blanco en el Mundo** (`dcbcfa8`, 08:29 UTC): portado
  el patron touge (japon.c `BuildCurbsChunk`) a `BuildLinesMesh` — en
  segmentos de alta curvatura (2ª diferencia > 0.55, |dn| > 0.30) tira
  rojo-blanca alternada de 0.85 m en el canto (half−0.90..half−0.05),
  tope +0.07, cara frontal 0.12 m. world_rail_qa 10/10 TODO OK (33
  verts de bordillo en el apex, desvio max 0.0109 m); world_test
  387872 tris < 600k; build 0 warnings; smoke 124.
- **C4 Mundo: composicion por vista** (`a777de1`, 08:26 UTC; feedback
  admin C4 "Mundo vacio, composicion mala"): POI fotografico en la
  horquilla de maxima curvatura (3 arboles grandes + valla de madera de
  11 postes con 2 rieles en el exterior a 7 m), banda densa de arboles
  15-30 m a ambos lados de la via, silencio visual en crestas (sin
  props a <20 m de los top-8 maximos locales, aplicado a todas las
  pasadas). API `WorldDecorVertsNear()` + harness `world_compo_qa`.
  A/B: decorado 4106→10592 verts, densidad 15-35/35-80 m 2.73→21.24,
  POI apex 0→810 verts, crestas 0→0. world_test 374928 tris < 600k,
  world_rail_qa 9/9, build 0 warnings, smoke 124.
- **QA geometrico del rail en horquilla** (world_rail_qa, accesor
  `WorldRailVertsNear()` en world.h): verificacion sobre los VERTICES
  REALES de la malla proyectados contra la polilinea (ajuste por offset,
  inmune al corredor paralelo de la horquilla): viga L=40 R=40,
  desvio lateral max 0.0000 m, error de altura sobre calzada 0.000 m,
  postes tope +0.63 (esperado +0.62), continuidad 5/5 muestras a lo
  largo de la curva (apex giro 43.4 grados). Captura en primera linea
  `build/mundo_rail_qa.png`: 24792 px de acero con tinte de niebla
  esperado (115,146,162) vs teorico (104,133,148) — el W-beam se
  renderiza y cruza todo el encuadre (verificado numpy con swap R/B
  del renderer software). Harness anadido a build_harnesses.sh.
- **Alineacion rail-colision** (`bff3958`): detectado que `WorldWallHit`
  colisiona a WORLD_ROAD_HALF+WORLD_WALL_MARGIN = 4.65 m mientras el rail
  visual quedaba a 3.6 m (el coche atravesaria la viga 1.05 m). Fix: viga
  a `WORLD_ROAD_HALF + WORLD_WALL_MARGIN - 0.05` (cara exterior 4.638 m <
  muro 4.65: el coche para EN la viga), postes a +0.09 detras (4.74 m),
  delineadores montados SOBRE la viga (patron touge real). world_test
  TODO OK (muro 4.65 intacto, 16 impactos).
- API nueva: `TrackIsWorldTrack()` (track.h; ALFA §27 lo sorteaba con
  strncmp por nombre) y `WorldRailsTris()` (world.h).

## 7c. C6/Mundo — PERALTE real en la pista Mundo — COMPLETO

FEEDBACK admin C6 + MÁXIMA PRIORIDAD ("guardarraya W-beam extruido
siguiendo el peralte"). Antes la calzada del Mundo era plana
transversal (`WorldSurfaceY` devolvía la cota del eje).

Implementación (`9ac9c99`, patrón touge japon.c:819-910):
- Banco antisimétrico `amp = -K*k` (K=14, clamp ±0.45 m) por curvatura
  con signo, suavizado 2 pasadas ventana ±5 (`BuildBank`, `BankAmpAt`).
- Perfil `BankYAt(s,lat)`: lineal dentro de la calzada (|lat|<=3.5),
  rampa a 0 en 8 m fuera del canto.
- Aplicado a TODA la geometría, no solo el asfalto: asfalto y física
  (`WorldSurfaceY` calzada+shoulder), guardarraya W-beam (yBase/yNext
  por lado), postes detrás de la viga, delineadores, líneas de borde,
  línea central discontinua y bordillos (cada vértice suma
  `BankYAt(s,lat)` según su lateral). El coche hereda el banco
  automáticamente vía `WorldHeightAt/WorldSlopeAt`.
- APIs QA en world.h: `WorldBankY(s,lat)`, `WorldRouteSAt(i)`.

Evidencia (A/B numérico):
- `world_rail_qa` **11/11 TODO OK** (check nuevo de peralte): apex de la
  horquilla (i=905, giro 43.4°): **interior-exterior = -0.213 m (antes
  0.000, esperado teórico -0.351 con K=14 sin suavizar)** — exterior
  levantado, signo correcto.
- Viga: error de altura sobre calzada (descontando banco) 0.000 m;
  postes tope +0.63 (esperado +0.62); desvío lateral viga 0.0000 m;
  continuidad 5/5; líneas borde L=12/R=17 desvío 0.0096; bordillo 26
  verts desvío 0.0109.
- `world_test` TODO OK (387872 tris < 600k); `world_compo_qa` TODO OK
  (los props se asientan sobre la superficie con banco).
- Batería 10/10 (traffic_api, trafico, drift, ghost, minimap_align,
  sectors, sprint_meta, eventos, duelo, modos) + build 0 warnings +
  smoke 25 s rc=124 + E2E 6/6 (rc=124, evento armado, 0 segfault).
- Captura `build/mundo_rail_qa.png` verificada por numpy (swap R/B):
  12190 px de acero.

## 7d. C3/Mundo criterio (b) — walktest terreno-vs-calzada — COMPLETO

Criterio (b) de la orden ("cero mallas de terreno atravesando la
calzada") aplicado a la pista Mundo, necesario tras el peralte:

- Nuevo harness `tools/world_walktest.c`: 75040 muestras (secciones
  transversales lat -3.4..3.4 cada 0.20 m, en muestras y puntos medios
  de TODA la trazada) comparan la malla del terreno (rejilla 4 m
  bilineal replicada) contra el asfalto.
- **A/B: 2797 violaciones (poke max 1.377 m) -> 0 violaciones (poke max
  0.000 m, margen min 0.0455 m)**.
- Fix (`07da88f`): patron touge `japon.c JapTerrainClamp` portado como
  `WorldTerrainNodeY` (API en world.h): los nodos del terreno a menos de
  ROAD_HALF+4 m del corredor se saturan a cota de asfalto (con peralte)
  - pad 0.06; multi-segmento (horquillas) y extrapolado en los extremos
  de la ruta (poke residual en i=0). Solo malla visual: la fisica
  (`WorldSurfaceY`) no cambia.

## 7e. B5/#28/Mundo — chevrones en horquillas — COMPLETO

- Patron touge `japon.c EmitChevron/BuildChevronsChunk` (B5/#28)
  portado a `BuildChevronsMesh` (`e4a02a3`): chevron amarillo-negro
  (3 franjas, placa +1.10..+1.86 m) sobre poste en el EXTERIOR de
  curvas r<30 m, detras de la guardarraya (4.9 m), cara al conductor
  que llega. Dibujado/unload/contado como el resto de mallas.
- API QA: `WorldChevronVertsNear(x,z,r,...)` (world.h).
- Evidencia: `world_rail_qa` **12/12 TODO OK** (check nuevo: 104 verts
  de chevron a <14 m del apex, 68 de placa en banda de altura);
  world_test / compo_qa / walktest TODO OK; build 0 warnings; smoke
  rc=124; E2E drift_mundo_touge rc=124 armado.

## 8. Infra de tests

- **ghost_test #18**: métrica robusta (`03cf1da`) — p99<10 s +
  outliers>5 s <1 % (med 0.033, p95 0.05, p99 0.05, outliers 3/13172;
  |max| 34.5 s documentado como limitación de cruces a nivel agravada por
  C1; ghost_test no es criterio de CI).
- **ghost_test integrado a CI** (`cfa81c2`) + **fix de segfault en GL de
  escritorio** (`1c5a136`): `JaponBuild` sube mallas a GL y el test no
  creaba contexto (local PLATFORM_MEMORY no lo exige, Xvfb desktop sí →
  exit 139). Fix con el patrón de minimap_align (InitWindow/CloseWindow).
  Coste: 2 s de ejecución. **Nota coordinación**: el segfault mío en el
  bucle compartido rompió también 2 runs de ALFA (07:06) hasta el fix;
  reportado aquí.
- Batería local completa: **35/35 verde** + car_audit 16/16 GLB + bench.

## 9. Presupuesto de rendimiento (bench fresco en HEAD)

Re-medido en HEAD con el roads.bin de pinches (`55125ce`):

- carga `JaponLoadData`: 30.1 ms (una vez por arranque)
- frame sim+stream: avg 0.028 ms | p95 0.031 | max 0.313 (12000 frames)
  → x4 Celeron 847: avg 0.11 ms | p95 0.13 ms
- **spike de horneado (peor frame): 0.31 ms → x4 = 1.25 ms** << 33.3 ms
  @30fps — presupuesto CUMPLE
- `JaponHeightAt` 0.362 µs/consulta; `JaponProgressAt` 0.111 µs/consulta
- secciones C7 impresas por bench: 6/6 con boundaries correctos

## 10. Commits de la jornada (rama main)

| hora UTC | commit | tema |
|---|---|---|
| (previos) | 73b4642→03cf1da | C4 composición + ghost #18 |
| 06:37 | 2ddaa9a | C2 trancón (dedupe corredor) |
| 06:43 | 8584789 | C7 secciones + API |
| 06:49 | d10c16a | C8 minimapa rotativo |
| 06:56 | 5da9701 | H2 acento UI_ACCENT (patch ALFA) |
| 06:58 | 271873b | QA BRZ/BMW (luces/bajo/E2/quirk) |
| 07:03 | 85117e0 | C8 etiqueta de sección + JaponRouteLength |
| 07:04 | cfa81c2 | ghost_test a CI + build_harnesses |
| 07:10 | a5af4b4 | C8 severidad GPS + fronteras de sección |
| 07:11 | 1c5a136 | CI fix ghost_test (contexto GL) |
| 07:14 | c0489e1 | ENTREGA WIP + evidencia atmósfera |
| 07:22 | 17ae0d5 | QA flota completa (16 GLB) |
| 07:36 | 55125ce | C2 residual pinches + fix ghost_test |
| 07:38 | f752ab8 | QA flota ruedas + interior |
| 07:41 | fa84252 | C5 niebla vista larga (modo vista) |
| 07:43 | 11cd487 | bench fresco HEAD |
| 07:48 | e0de9cf | F2 API trafico + traffic_api_test |
| 07:54 | 533299c | API TrackIsWorldTrack |
| 08:00 | a0a0c40 | C3 Mundo W-beam + E2E 6/6 |
| 08:02 | bff3958 | C3 Mundo rail a linea de colision |
| 08:16 | 9472018 | QA geometrico rail horquilla (world_rail_qa) |
| 08:20 | 6084059 | C3 Mundo lineas viales en geometria |
| 08:26 | a777de1 | C4 Mundo composicion por vista |
| 08:29 | dcbcfa8 | C3/C4 Mundo bordillos rojo-blanco |
| 08:34 | ed09aee | ENTREGA regresión E2E 6/6 |
| 08:49 | 9ac9c99 | C6/Mundo PERALTE real (calzada+rail+líneas+bordillos) |
| 08:58 | 07da88f | C3/Mundo walktest terreno-vs-calzada 2797→0 |
| 09:02 | e4a02a3 | B5/#28/Mundo chevrones en horquillas |
| 09:40 | b066990 | #15 WIP: evidencia A del rival clavado (yaw 1.725) |
| 09:53 | 935f8bc | #15 rework navegacion rival: RIVAL_SEG_MAX + Stanley v + A/B 185m→2.33m |
| 09:57 | a9ab541 | #15 capturas de carrera del rival (QA legibilidad) |
| 10:09 | 9229f8b | #15 ritmo duelo: referencia jugador (duelo_sim) 151.9s |
| 10:13 | 065366a | #15 duelo_sim multi-pista + A/B cruzado |
| 10:36 | 1e77b4f | #23 trafico NPC Mundo (patron M7) + puente select.c + QA 9/9 |
| 10:41 | ff3b504 | #23 colision jugador-trafico del Mundo + QA 11/11 |
| 10:45 | 8ce2624 | ENTREGA WIP secciones 13-17 |
| 11:01 | 652dba4 | M5/M12/C5 Mundo: hora+lluvia+niebla del oyente (rehornedo presupuesto) |
| 11:05 | 2138efa | ENTREGA seccion 18 |
| 11:11 | 1423db2 | M10 Mundo: faros/pilotos NPC (A/B pixeles) |
| 11:15 | cdc0b3d | ENTREGA seccion 19 |
| 11:27 | bab028c | M12 Mundo: particulas de lluvia (A/B 2375 px) |
| cierre | (este commit) | ENTREGA final |

HEAD final: ver último commit en el push de cierre (sesión activa hasta
12:53 UTC; ver tabla de arriba).

## 11. APIs expuestas para ALFA (todas en include/*.h, territorio ALFA sin tocar)

- `include/japon.h` (C7/C4/C8):
  - `JaponSectionCount/Name/Start/At` + `JaponRouteLength()` — indicador
    de sección en HUD (D1), barra de progreso con boundaries, colorear
    trazada por sección.
  - `JaponCrestCount/Pos`, `JaponLandmarkCount/Pos`, `JaponTreeProbe` —
    QA de composición.
  - `JaponRoutePoint/Count/Wall/ProgressAt` (preexistentes) — polilínea
    para minimapa propio de ALFA si hiciera falta.
- `include/japon.h` (F2, commit `e0de9cf`, firmas pedidas por ALFA §17
  de su ENTREGA 2026-12-09):
  - `JaponTrafficSetEnabled(bool)` / `JaponTrafficEnabled()` — OFF = sin
    trafico NPC (ni en marcha ni aparcado; draw/luces/spray/colision
    gated centralizado).
  - `JaponTrafficSetDensity(float)` / `JaponTrafficDensity()` — 0..1
    multiplicador manual; <0 = AUTO por hora (piso de 4 coches solo en
    auto).
  - `JaponTrafficActiveCount()` publicada (flota activa real).
  - Con esto la fila `TRAFICO: <AUTO|OFF|LIGERO|DENSO>` del setup de
    carrera rapida es un cambio de ~20 lineas en select.c/main.c
    (territorio ALFA). Validado por `traffic_api_test` (en CI):
    AUTO hora12=14, OFF=0, 0.5=7, 0=0, 1.5=14, -1 restaura AUTO.
- `include/japon_debug.h`: `JaponDebugMinimapSetSize(px)` — tamaño del
  minimapa desde OPCIONES.
- `include/world.h` (chevrones, commit `e4a02a3`):
  - `WorldChevronVertsNear(x,z,r,...)` — QA de chevrones.
- `include/world.h` (peralte, commit `9ac9c99`):
  - `float WorldBankY(float s, float lat)` — offset de altura del banco
    a arco s y lateral con signo (positivo = izquierda del rumbo). Útil
    si ALFA quiere dibujar el banco en el minimapa o telemetría.
  - `float WorldRouteSAt(int i)` — coordenada de arco s del punto i de
    la trazada (para muestrear WorldBankY en la polilínea).

## 12. Residuos conocidos (documentados, aceptables)

- 1 pinch anti-paralelo marginal (dmin 8.08 m, single-par) sin corregir
  por gate de seguridad (multi-par o dmin<6); sin muro intercalado
  observable.
- 20 puntos de solape plano = cruces a nivel legítimos de la ruta
  consigo misma (dot > -0.55).
- Niebla de distancia: verificada en linea de vision LARGA (nuevo modo
  `vista` de captura_japon: camara en la cresta mas alta, y=1473 m,
  mirando 350 m adelante por la trazada). A/B numerico:
  - despejado dd 2400 vs dd 800 (niebla escala con dd): 3.0 % px
    distintos; valle brillo 85.0->91.7, horizonte 165.7->169.7, sat
    valle +15 %: velo presente y en la direccion correcta (lejos si,
    cerca no: franja cercana identica).
  - lluvia 0.9 vs despejado: 43.2 % px distintos, sat total 51.4->30.3
    (-41 %), cielo azul (128,200,232) -> bruma gris (144,176,192),
    terreno cercano intacto (px oscuros identicos).
  Conclusion: la niebla es un efecto de DISTANCIA y se manifiesta donde
  debe; en vista corta de pueblo no es perceptible por diseño (residuo
  anterior cuantificado y aceptado).
- Quirk magenta sr_xz (~0.05 % del coche, speckle RLSW).
- Pinch anti-paralelo marginal i2082/j2431 (dmin 8.08 m): analizado
  punto a punto; los tramos anti-paralelos (dot -0.96..-0.99) tienen
  dY 1.2-2.0 m (sin intercalado a misma cota) y donde dY < 0.5 el angulo
  es perpendicular (dot -0.15..+0.21, cruce tipo interseccion). Riesgo
  bajo, sin correccion.
- ghost_test |max| 34.5 s en cruces a nivel (métrica robusta en su lugar).

## 13. #15 REABIERTO — IA rival: rework de navegacion (causa raiz + A/B) — COMPLETO

Sintoma original: el rival del duelo `duelo_rin_mundo` se quedaba clavado
con yaw=1.725 (fantasma cerrando la ruta): maxLat 185 m, 98.7 % del
tiempo fuera de via, 0 progreso.

Causas raiz encontradas (3, diagnosticadas con `dbg_telem` instrumentado):
1. **Segmento fantasma de cierre**: spawn 7 m tras P[0] hace t<0 en
   seg(0,1); el fallback de `CenterlineFrame` usaba seg(1071,0), que
   SALTA P[1072] y mide 412.66 m (cuerda de cierre de la etapa abierta,
   no navegable) → yawPath=1.7247 fijo.
2. **Salto de proyeccion global por la misma cuerda**: a i≈108 con
   lat≈5 m, la proyeccion global `u` saltaba a ~0.99x por la cuerda
   fantasma → iNear=0, lat=89.85, correccion clamped 0.6 → yaw=-0.021
   exacto (rival mirando al frente, fuera de la carretera).
3. **Stanley sin escala de velocidad**: `corr = k·lat` satura el clamp
   ±0.6 a 20 m/s → weaving (oscilacion ±0.5 rad, lat hasta 5 m).

Fixes en `src/rival_car.c`:
- `RIVAL_SEG_MAX 40.0f`: segmentos >40 m = salto/fantasma NO navegable;
  deteccion en `CenterlineFrame` (fallback solo a segmento real previo,
  si no clamp t=0 hacia delante), en `CenterlineIndexNear` (nearYaw
  salta segmentos-fantasma) y en el telemetro.
- `CenterlineIndexNear` reescrito con busqueda local continua
  (`s_lastNear` ±60 muestras; fallback global solo si dBest>30 m).
- Stanley con escala de velocidad: `corr = atan(RIVAL_STANLEY·e/v)`
  (sin clamp: el propio atan satura).
- Fin de etapa/reinicio robusto: `u>0.995 && dRuta<15 m` (guardia contra
  el salto fantasma); respawn en salida con `s_lastNear=0`.

A/B numerico (`tools/rival_telem`, geometria pura, 24000 muestras):

| metrica | ANTES | DESPUES |
|---|---|---|
| maxLat | 185 m | 2.33 m |
| offRoad | 98.7 % | 0/24000 |
| detras de muro | n/a | 0 |
| apexes lat<=0.62 m | 0 | 9 |
| anticipacion de frenada | n/a | 8.7 m media |

Ademas la rework arreglo la fiabilidad en circuito cerrado: con las
constantes antiguas el rival NO completaba vueltas en Alpina 2; ahora
completa en todas las pistas del catalogo.

## 14. #15 — Capturas de carrera completa + ritmo del duelo — COMPLETO

- **Capturas**: `tools/rival_snap` ampliado con modo `segSim` (camara
  persecucion detras del rival). 4 PNGs de una etapa completa en
  `docs/verificacion/mundo/rival/duelo_t{0,100,195,208}.png`
  (salida, media etapa, recta final, meta), verificados numericamente
  con PIL (limite de analisis de imagen agotado: 0 llamadas usadas).
- **Cierre de etapa limpio**: el rival completa los 4.8 km de etapa
  abierta cada ~206 s y reinicia sin artefactos (vueltas=2,
  lastLap=206.0 s); traza t=190-235 sin finEtapa espurio.
- **Referencia de ritmo del jugador**: nueva herramienta
  `tools/duelo_sim.c` (fisica real del jugador via hooks C9
  CarTestSetInputs/CarTestStep + conductor de referencia Stanley sobre
  la ruta). Jugador de referencia: **151.9 s** por etapa Mundo
  (repetible 4/4), 132.4 s en Alpina 2.
- **Afinado del rival** (gap al jugador): RIVAL_VMAX 27→32,
  RIVAL_A_LAT 6.5→9.0 (efectivo x0.943), RIVAL_BRAKE_A 7.5→9.0.
  Tiempo/etapa Mundo 209.4→**180.4 s** (gap 18.8 %).
- A/B cruzado por pista con las constantes finales: Alpina 2 gap 0.3 %
  (rival≈jugador). El dial `ritmo` de `rivales.txt` queda documentado
  para el admin como regulador fino del duelo.
- Limitacion conocida: la semilla de decorado introduce ruido de
  recorrido entre runs (documentado, no afecta al orden de magnitud).

## 15. #23 — Trafico NPC en el Mundo (patron M7) — COMPLETO (v1)

La pista Mundo no tenia trafico (la fila TRAFICO del setup era no-op
ahi). Se porto el patron M7 de `japon.c` (producto terminado, REGLA de
referencias) a `src/world.c`:
- Flota de 10 coches low-poly en geometria (6 cajas: carroceria, cabina,
  4 ruedas; 4 colores), dos sentidos (rev=i&1), carril a 1.9 m del eje
  via normal derecha del rumbo, altura por RoadYAtS.
- Velocidad por curvatura local (cuerda ±14 m, ref 0.55 rad, factor
  0.6), hueco con el de delante mismo sentido (5.5/14 m), aceleracion
  4.5 / freno 9, reciclado a ±(350..600) m del oyente (>600 m).
- Densidad por hora (umbral M7: 0.8 h18-20, 0.55 h20-22, 0.6 h5-7,
  0.35 resto; piso 3 activos en AUTO).
- **Puente select.c**: SelectApplyRaceAmbience replica cada llamada
  JaponTraffic* con su equivalente WorldTraffic* → la fila
  TRAFICO: AUTO/OFF/LIGERO/DENSO del setup ya funciona en el Mundo
  (territorio ALFA sin tocar; select.c no esta en la lista prohibida).
- **QA** (`tools/world_traffic_qa`, 9/9 OK): flota=10; OFF→0 activos;
  AUTO→[3,10] densidad<0; DENSO→10; 10/10 en via (max 3.14 m de la
  trazada); 10/10 se mueven tras 120 ticks; posiciones finitas;
  reciclado: 10/10 a <=700 m del oyente tras avanzar la etapa
  (max 519.9 m).
- E2E real: duelo_rin_mundo rc=124 + evento armado; smoke 25 s rc=124;
  build 0 warnings; bateria CI 30/30 + QA nuevo = 31/31.

## 16. #23 — Bloqueador de modelos CC0 y residuos del trafico

- **Modelos CC0 nuevos: BLOQUEADO externamente**. No hay assets de
  coches CC0 en el repo y curl esta bloqueado en el sandbox (la via
  autorizada OpenGameArt es Python urllib para OGA; no hay coches
  Kenney/Quaternius de trafico en el arbol). La logica de marcha M7 se
  conserva intacta; el swap de modelos queda para el admin / proxima
  sesion con red. Sustituto v1: coches low-poly en geometria propia
  (sin PNGs ni billboards).
- **Colision jugador-trafico del Mundo: PENDIENTE** (v1 sin colision;
  japon.c la tiene). Documentado como residuo #23, no reabierto aqui
  por presupuesto de la sesion.

## 17. APIs expuestas en esta sesion (include/world.h, para ALFA/QA)

- WorldTrafficSetEnabled(bool) / WorldTrafficEnabled() — ON/OFF de la
  flota del Mundo (OFF = sin activos ni draw).
- WorldTrafficSetDensity(float) / WorldTrafficDensity() — 0..1 manual;
  <0 = AUTO por hora del dia (patron M7).
- WorldTrafficCount() / WorldTrafficActiveCount() — flota total (10) y
  activos reales.
- WorldTrafficPos(int i) — posicion mundial del coche i (QA/telemetria
  /posible minimapa de trafico de ALFA).
- WorldTrafficTick(float dt) — publico para QA (patron
  JaponTrafficTick); en juego lo llama WorldSetListener.
- Puente en src/select.c SelectApplyRaceAmbience (no-prohibido):
  trafico_sel 1=OFF, 2..N=densidad manual, otro=AUTO, replicado en
  Mundo y Japon.

## 18. M5/M12/C5 en el Mundo — hora+lluvia perceptibles + niebla del oyente — COMPLETO

Hallazgo previo: la fila CLIMA y la hora del setup eran no-op visuales
en el Mundo (niebla horneada con cielo fijo dia), y la niebla del Mundo
ademas era radial desde el ORIGEN del mundo: a >600 m del origen (toda
la mitad lejana de la etapa de 4.8 km) el terreno quedaba a color cielo
plano.

Implementacion (patron japon.c, producto terminado — REGLA de
referencias):
- FogColor reescrita: distancia relativa al OYENTE (no al origen),
  objetivo de bruma sky*0.15+bruma*0.85 (patron bruma clara de japon
  C5), factor de cierre por lluvia t *= 1+0.95·rain (M12) y AMBIENTE
  horneado multiplicando el vertex color (JaponSkyPalette). El ambiente
  se hornea ademas del tinte de material porque RLSW (renderer software
  del sandbox) ignora colDiffuse; en GL real ambos caminos aplican.
- Rehornedo por PRESUPUESTO (mismo camino que japon: s_envVersion +
  franja de 15 min + lluvia + movimiento >256 m del oyente; 3
  unidades/frame: 2 chunks de terreno o modelos de via + coches NPC).
  45 unidades totales; transicion completa ~15 frames (~0.25 s).
- El oyente se fija ANTES de hornear en WorldBuild (antes se fijaba al
  final, con la niebla ya horneada respecto al origen).
- Coches NPC: colores multiplicados por el ambiente en el bake y
  rehornedos con el presupuesto (posiciones/marcha intactas).

A/B numerico (tools/world_atmo_qa, brillo medio de la mitad inferior
del frame — terreno; capturas en docs/verificacion/mundo/atmo_*.png):

| toma | brillo medio | criterio |
|---|---|---|
| dia 12h | 95.5 | referencia |
| noche 22h | 39.7 | -58 % → perceptible |
| dia + lluvia 0.9 | 76.5 | -20 %, entre ambos → perceptible |

Veredicto: HORA y CLIMA del setup de carrera rapida ya se PERCIBEN en
el Mundo (progresion tarde dorada → anochecer → noche como en japon;
la lluvia cierra la niebla y apaga el ambiente).

**Patch sugerido para ALFA (territorio main.c, no tocado)**: en
main.c:1141, ClearBackground(SKYBLUE) → ClearBackground(JaponGetSkyColor())
para que el cielo acompanie a la hora/lluvia en TODAS las pistas (el
terreno ya acompana; el cielo estatico se nota sobre todo de noche).

Regresion: bateria 32/32 (incluidos world_test de geometria y walktest,
traffic QA 11/11, atmo QA), smoke 25 s rc=124, E2E duelo_rin_mundo
rc=124 + evento armado.

Presupuesto: el rehornedo por presupuesto anade <= ~8 ms CPU al peor
frame (3 unidades; medido por diferencia contra el baseline de draw
RLSW 47.95 -> 53.19 ms con unidades pendientes). El draw RLSW headless
no es representativo del in-game GL; el coste CPU del rebake si lo es.

## 19. M10 en el Mundo — faros y pilotos del trafico NPC — COMPLETO

De noche/lluvia los coches NPC eran siluetas apagadas. Patron
LampGlowDraw de japon.c (nightF de JaponSkyPalette + umbral 0.35 +
lluvia >0.55 enciende igual): 2 cubos calidos (faros, local -z) y 2
rojos (pilotos, local +z) por coche ACTIVO, dentro del mismo
rlPushMatrix (0 draws extra de modelo).

A/B numerico (tools/world_lights_qa; cuenta de pixeles con el swap R/B
del screenshot RLSW documentado en el propio harness):

| toma | pixeles pilotos | pixeles faros |
|---|---|---|
| dia 12h | 0 | 0 |
| noche 22h | 90 | 122 |

Capturas: docs/verificacion/mundo/luces_dia.png / luces_noche.png.
Regresion: 12/12 (traffic + mundo + fisica + modos + QA nuevos), smoke
rc=124.

## 20. M12 en el Mundo — particulas de lluvia — COMPLETO

La lluvia en el Mundo afectaba a niebla/ambiente/luces pero no habia
gotas. Patron RainTick/RainDraw de japon.c (560 gotas alrededor del
oyente, reciclado bajo el suelo, cubos 0.045x1.3x0.045 alfa 110·nivel,
cull 34 m) portado a world.c: WRainTick desde WorldSetListener,
WRainDraw al final de WorldDraw.

A/B numerico (tools/world_rain_qa; pixeles del color de gota mezclada
con el cielo, con el swap R/B del screenshot RLSW documentado):

| toma | pixeles de gota |
|---|---|
| seco 12h | 0 |
| lluvia 0.9, 12h | 2375 |

Capturas: docs/verificacion/mundo/lluvia_seco.png / lluvia_activa.png.
Regresion: 19/19 + smoke rc=124 + E2E drift_mundo_pro rc=124.
Regresion del rival post-cambios: Mundo maxLat 2.33 m, 0/14100 fuera
de via, 0 tras muro, anticipacion 8.7 m (identico al hito #15);
Alpina 2 maxLat 3.31 m, 0/9600, 0 tras muro.
E2E completo de eventos del Mundo 6/6 rc=124 (duelo_rin_mundo,
entrega_ogo, sprint_mundo_mitad, velocidad_mundo_recta,
drift_mundo_touge, sprint_mundo_pro).

Nota de integracion: durante la sesion ALFA pusheo WIP del driver F3
(19b9854, b1bd492); rebase limpio y re-verificacion completa en el
nuevo HEAD (build 0 warnings, 10/10, smoke 124).

## 21. B7 en el Mundo — reflectantes de linea central (cat's eyes) — COMPLETO

Patron StudsDraw de japon.c: cubos ambar (0.10/0.20 m) cada 20 m de
arco sobre el eje de la via, solo de noche/lluvia (onF>0.35), cull
250 m. Hacen legible el trazado a faros como en japon.

A/B numerico (tools/world_studs_qa; ambar atenuado ~25 % por el
pipeline de RLSW — hallazgo documentado en el harness — con swap R/B):

| toma | pixeles ambar |
|---|---|
| dia 12h | 0 |
| noche 22h | 23 |

Capturas: docs/verificacion/mundo/studs_dia.png / studs_noche.png.
Regresion: 10/10 + smoke rc=124.

## 22. M10 en el Mundo — farolas con glow nocturno — COMPLETO

Farola cada 70 m de arco alternando lado (poste 0.09x5.2x0.9 @ y+2.6,
brazo, cabeza luminaria 0.34x0.10x0.22 color 230,226,205), horneada en
BuildPostsMesh via MB_Vert (recibe niebla x ambiente como el resto de la
geometria). De noche/lluvia (onF>0.35) WLampGlowDraw superpone, con las
mismas posiciones deterministicas: bulbo calido 0.52x0.22x0.52
(255,240,190) y charco de luz en la via (cubo fino 13x0.02x13,
(255,208,128) alfa 88*onF+24, centro a 1.2*off lateral).
Patron LampGlowDraw de japon.c:3309 (bulbo GRANDE que envuelve la
luminaria horneada; sin coplanaridad -> sin z-fighting).

Hallazgos tecnicos documentados para futuros QA visuales:
- El cubo glow debe SER superior en las 3 dimensiones a la pieza
  horneada que envuelve: con 0.30 de X contra 0.34 de la cabeza, las
  caras laterales quedaban dentro del volumen horneado y el z-test las
  rechazaba (0 px).
- DrawPlane NO renderiza en RLSW (renderer software): el charco se hace
  con DrawCube fino horizontal (patron studs).
- El bulbo calido se renderiza SIN atenuar cerca (190,240,255
  almacenado) y el charco si mezcla con alfa: (74-76,103,122-123)
  medidos sobre via nocturna, nucleo (116,130,147).

A/B numerico (tools/world_studs_qa; camara anclada por longitud de arco
a 15 m antes de la 2a farola, mirando al bulbo; ventanas estrechas
medidas empiricamente con PIL sobre las capturas):

| medida | dia 12h | noche 22h |
|---|---|---|
| reflectantes ambar (px) | 0 | 76 |
| charco de farola (px) | 101 | 4959 (49x) |
| bulbo calido (px) | 0 | 58 |

Capturas: docs/verificacion/mundo/studs_dia.png / studs_noche.png
(reencuadradas al emplazamiento de farola).
Fix menor incluido: reset de s_wrainSeeded en WorldUnload (las gotas
re-siembran al recargar pista).
Regresion: baterias CI 30/30 + build 0 warnings + smoke rc=124.

## 23. M7xM12 en el Mundo — el trafico NPC modera la marcha con lluvia — COMPLETO

WorldTrafficTick tenia curvatura local (hasta -60 %) y hueco con el de
delante (5.5/14 m, patron M7) pero faltaba la prudencia con lluvia de
japon.c:1611. Anadida: target *= 1 - 0.22*JaponRainLevel().

A/B (tools/world_traffic_qa, 12/12; velocidad media de flota por
desplazamiento, descartando ticks con teletransporte de reciclado):

| toma | v flota |
|---|---|
| seco | 1.77 m/tick |
| lluvia 1.0 | 1.38 m/tick (ratio 0.78 = 1-0.22 teorico) |

Regresion: baterias CI 30/30 + smoke 124.

## 24. B8/#30 — luces del JUGADOR activas de noche — COMPLETO

Hallazgo (patron "implementado pero invisible" del FEEDBACK):
CarLightsDraw (car.c, emisivos freno/reversa + halos + cono de faros)
existia pero su unica llamada pasaba nightF=0.0f fijo -> nunca se
activaba en juego. Fix en territorio BRAVO: CarDraw deriva nightF de
JaponSkyPalette(JaponGetTimeOfDay()) y se lo pasa. Nada de main.c
(territorio ALFA) tocado: la llamada de main.c:465 a CarDraw hereda el
arreglo automaticamente.

A/B numerico (tools/car_lights_qa, CarDraw real con swap R/B del
screenshot RLSW; pilotos de noche (190,32,24)->almacenado (24,32,190),
freno de dia (255,64,44)->(44,64,255), cuerpo debug excluido):

| medida | resultado |
|---|---|
| pilotos de noche | 80 px (dia 0) |
| pilotos de freno de dia | 120 px |

Capturas: docs/verificacion/mundo/cl_{dia,noche,freno}.png.
Regresion: baterias CI 30/30 + smoke 124.

## 25. B8/#30 — luces del RIVAL de noche/lluvia — COMPLETO

El coche rival del duelo no dibujaba ninguna luz (negro de noche en la
bajada). En `RivalCarDraw` (src/rival_car.c, territorio BRAVO) se anade
tras rlPopMatrix(): Car local zeroed con position/yaw del rival +
`CarLightsDraw(&lc, nightF)` — exactamente el mismo trato que el jugador
(pilotos + faros + freno). Sin tocar main.c ni duelos de ALFA.

Regresion: duelo_test, rival_telem, world_test, drift_test rc=0; CI 30/30.
Commit `7f49ef0`.

## 26. C4 fase 2 — pueblo del pie en el valle + ventanas iluminadas — COMPLETO

Patron tomado de producto terminado: `FurnitureBuild` (japon.c:3504,
nucleo urbano en el valle con piezas a lo largo de la ruta) + la regla de
glow de `LampGlowDraw` (japon.c:3309: el cubo emisivo ENVUELVE a la pieza
horneada). Implementacion:

- `WTownHouse(k, ...)` (world.c, static): emplazamiento determinista —
  el valle es el segmento de menor altitud de la ruta (townI), casas en
  i=townI+2+k*3 alternando lado, lat 12+r0*4 m, guards d2>=12^2 (no
  invaden la via) y slope<=0.30, dims w=4.5+r1*2.5, dep=3.5+r2*2,
  h=2.6+r0*1.2. 18 casas validas de 19 candidatos.
- Horneado en BuildDecorMesh: box de muros (4 estucos) + piramide de
  tejado (teja 150,72,58 / gris 74,70,76), replay del LCG tseed=4242.
- **BUG DE SEMIDIMENSIONES (causa raiz de las ventanas fantasma)**:
  `MB_AddBox` recibe SEMIdimensiones (hx,hy,hz) y el horneado le pasaba
  dims completos -> casas al DOBLE (x ±w, z ±dep, base enterrada h/2
  bajo el terreno) y las ventanas de glow, colocadas contra la cara
  "teorica", quedaban DENTRO del muro gigante -> z-test las rechazaba
  (0 px). Fix: pasar w*0.5,h*0.5,dep*0.5; tejado rw=0.575*max(w,dep).
  Efecto medido: tejado en pantalla 21600 -> 8493 px (tamano real),
  y las ventanas pasan de 0 a 428 px.
- `WTownGlowDraw()` (world.c, llamada tras WLampGlowDraw en WorldDraw):
  mismo onF que farolas (nightF + piso 0.55 con lluvia fuerte, gate
  onF>0.35), por cada casa a <300 m del oyente dibuja 4 ventanas
  calidas (255,214,130) a hp.y+1.35 en caras ±z y ±x.
- API expuesta (include/world.h): `WorldTownHouseCount()` /
  `WorldTownHousePos(k)` — util para minimapa/QA de ALFA.

QA A/B (tools/world_town_qa, capturas docs/verificacion/mundo/
pueblo{,_control,_noche}.png):

| medida | resultado |
|---|---|
| tejado+pueblo (route 16→30) vs control montana (n/2) | 8493 vs 0 px |
| ventanas calidas noche (22h) vs dia (12h) | 428 vs 0 px |

Hallazgo RLSW adicional (nota para futuros QA): una camara encuadrada
hacia una casa a 13 m NO fuera del cull suprime parte del dibujado
inmediato (cubo sonda magenta en cam.target: 16 px de dia, 0 de noche
desde esa camara; 14-16 px desde camaras POR la via). Los QA visuales
deben encuadrar por la via. Los bulbos/ventanas del juego real (camara
del coche, por la via) no estan afectados.

Regresion: QA Mundo 15/15 rc=0 (town, compo, studs, lights, atmo, rain,
traffic, rail, walktest, mundo, japon, worldprog, drift, duelo,
eventos), CI 30/30, smoke 25 s rc=124, build 0 warnings.
Commits `cac37b0` (pueblo), `aaf1c69` (ventanas + fix semidims).

## 26b. Evidencia para ALFA — cielo por hora vs SKYBLUE fijo

`main.c:1267` hace `ClearBackground(SKYBLUE)` (135,206,235) fijo en
todas las escenas de carrera. Tabla medida con JaponSkyPalette
(/tmp/sky_evidence, replicable con JaponGetSkyColor, japon.h:83):

| hora | cielo real | vs SKYBLUE |
|---|---|---|
| 6 | (157,104,72) amanecer | muy distinto |
| 12 | (135,206,235) | igual (caso unico) |
| 18 | (252,164,84) atardecer | muy distinto |
| 20 | (60,42,69) crepusculo | muy distinto |
| 21-23 | (8,11,24) noche | 12x mas oscuro |

Patch sugerido para ALFA (1 linea, main.c): `ClearBackground(JaponGetSkyColor());`
en la escena de carrera (ya existe el getter; mundo y JaponTrack ya
dibujan su atmósfera, esto solo cubre el clear del fondo).

## 26c. Bench fresco en HEAD (post-pueblo)

- carga: 31.2 ms | frame sim+stream avg 0.028 ms
- spike de horneado del Mundo: 0.91 ms → x4 = 3.64 ms << 33.3 ms @30fps
  (presupuesto Q1 CUMPLE con el pueblo incluido)

## 27. Auto-objetivo: auditoria de "sistemas invisibles" — COMPLETO (limpia)

Barrido automatico (python) de (a) funciones static definidas y nunca
llamadas y (b) APIs publicas de include/*.h sin ninguna referencia fuera
de su modulo, sobre todo src/ + include/:

- funciones static muertas: 0 (AlfaWatchdogHandler es handler de señal
  via sigaction, no una llamada directa — falso positivo descartado)
- APIs publicas sin uso: 0
- nightF a 0 fijo residual: 0 (el de car.c:665 era el unico y se arreglo
  en la seccion 24; rival_car.c y world.c ya derivaban la hora)

Conclusion: tras los arreglos de las secciones 23-26 no quedan sistemas
implementados pero invisibles detectables por referencia.

## 28. M11 en el Mundo — detalle menor urbano del pueblo — COMPLETO

Patron portado de producto terminado: FurnitureBuild de japon.c:3554
(pieza cada ~55 m de arco dentro del nucleo; 45% basura / 35% aviso /
20% marquesina por hash de s; lat 5.9-7.2 m sobre la acera) y geometria
de japon.c:5908-5992 (cubo metalico + tapa + bolsas; poste + panel con
marco; marquesina con postes/techo/banco/panel horario). Colores y dims
identicos; los dims de japon.c se interpretan como dimensiones
COMPLETAS apoyadas en el suelo (su MB_AddBox es de semidims y varias
piezas quedan medio enterradas en el original; aqui se corrige, queda
documentado como desviacion intencional). 8 piezas horneadas en el
decor mesh del valle.

QA A/B (mismo harness world_town_qa, nuevo conteo de piezas
metal/marco/banco): pueblo=2225 px vs control-montana=7 px. TODO OK
(3 checks: tejado, piezas M11, ventanas nocturnas 428 px).

Regresion: QA Mundo 14/14 rc=0, CI 30/30, smoke 124, build 0 warnings.
Commit `a7e6d67`.
