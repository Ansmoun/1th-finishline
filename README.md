# ShakoTan

Juego de carreras arcade en C con raylib, para Void Linux (y cualquier Linux con raylib).
Fisica "simcade" estilo NFS Carbon (canon): neumaticos Pacejka por eje y tren
motriz real, sin modos ni asistencias; el derrape emerge del modelo. Formulas de
la literatura publica (Pacejka, Marco Monster "Car Physics for Games",
[spacejack/carphysics2d](https://github.com/spacejack/carphysics2d) (MIT)).

## Objetivos de hardware y estetica

- **Piso de desarrollo**: Intel Celeron 847, 2 GB de RAM, Intel HD Graphics 2000
  (OpenGL 3.3). El objetivo es correr en computadoras muy modestas.
- C puro + raylib, sin motor: nada de capas de abstraccion pesadas.
- Geometria generada por codigo (pistas por splines) siempre que sea posible.
- Assets: modelos low-poly estilizados y detallados, texturas horneadas
  (una difusa por modelo), cero material PBR, cero postproceso.
- Fuentes de assets libres: [Kenney](https://kenney.nl) (CC0),
  [Quaternius](https://quaternius.com) (CC0), [Poly Pizza](https://poly.pizza)
  (CC0/CC-BY), [Sketchfab](https://sketchfab.com) con filtro CC.
- Personalizacion extrema: importar PNG propios como pegatinas para el coche
  (composicion de textura en CPU con ImageDraw + UpdateTexture, coste cero en
  runtime).

## Estado actual

- Fisica v2 (simcade "entre medio", un solo regimen): neumaticos Pacejka por
  eje con sensibilidad de carga, circulo de friccion por eje, transferencia de
  peso + downforce, tren motriz real (curva de torque, caja automatica de 6
  marchas, sesgo de traccion `driveBias`: 0 = RWD, 1 = FWD, ~0.45 = AWD),
  frenado con reparto predictivo, freno de mano como lockup trasero con corte
  de agarre, un solo damping de guinada. El drift es una medicion para FX, no
  un modo: con freno de mano a velocidad emerge solo.
- Direccion amigable para teclado (estilo ToCA/GRID): tope de angulo de
  entrada por velocidad (Ackermann), asistencia que acota el slip frontal
  alrededor del vector velocidad (actua como contra-volante automatico en
  derrape) y medicion de drift basada en el eje trasero; los toques de
  teclado no generan derrapes fantasma.
- Coche definido por un `CarSpec` (~35 parametros: masa, inercia, neumaticos,
  motor, caja, frenos, nitro...), listo para specs JSON por coche (Integra FWD
  vs Corvette RWD).
- Catalogo de 14 coches GLB: 7 de VDrift (GPL) y 7 de Stunt Rally
  (CC-BY/CC-BY-SA), con audio de motor WAV real por coche VDrift (pitch por
  RPM; los SR usan el motor procedural). Licencias en `assets/cars/LICENSES.md`;
  el porteo de coches está CANCELADO (veredicto en `docs/DECISIONES.md`):
  los coches nuevos se modelan en Wings 3D y el catálogo está congelado.
- Decoracion low-poly de Stunt Rally + primitivas Kenney en `assets/decor/`
  (catalogada con licencias; integracion en runtime en curso).
- Fuente Rajdhani (OFL) en HUD/menus via wrapper `UIText` (`src/ui_core.c`).
- Save INI versionado, economia (dinero en HUD) y records por pista+coche
  (ver `docs/SISTEMAS.md`).
- Mundo abierto: prototipo de 1 tile (`docs/MUNDO_ABIERTO.md` §5-§8) y
  **Japon (Akagi) real**: heightmap 1:1 de 6912 m con la trazada real de la
  前橋赤城線 (15.0 km, 598->1428 m, datos OSM + DEM Terrarium), pueblo de Ogo
  con calles y edificios OSM, streaming de chunks, guardarrail y decor en
  `src/japon.c` (`docs/MUNDO_ABIERTO.md` §9).
- Direccion de personajes definida: anime 3D mid-poly via VRoid Studio/VRM
  (pipeline verificado, ver `docs/DECISIONES.md` y `docs/TECNICAS.md` §6).
- Nitro de botella unica: solo con gas y en movimiento, se vacia sola, sin
  regeneracion.
- Dos pistas reales de TORCS conservadas tras el recorte del 2026-12-04 (las
  unicas validadas visualmente; GLB con texturas embebidas reescaladas a
  384 px) mas el prototipo de mundo abierto generado por codigo:
  1. Alpina 1 (montana de 1250 m con 183 m de desnivel).
  2. Alpina 2 (variante nevada).
  3. Mundo (prototipo 1 tile, touge ~400 m — `src/world.c`).
  4. Japon (Akagi) — heightmap real de 15 km, subida 598->1428 m
     (`src/japon.c`, datos OSM+DEM).
  Teclas 1-4 o desde la pantalla de seleccion de pista. Las pistas TORCS son
  SOLO banco de pruebas: el producto final tendra pistas propias.
- Todas las pistas cargan un GLB completo (`src/track_model.c`): altura
  por raycast contra la malla, pendiente por diferencias finitas, salida
  calculada sobre el asfalto orientada segun el sentido de la via, y
  colision con vallas/muros (mascaras .road/.rail por indice de malla).
- Modelo 3D del coche (GLB) con auto-escala, centrado por bounding box y
  pitch/roll medidos muestreando la altura de la pista en las 4 ruedas.
- Camara de persecucion con heading suavizado (sin latigazos al driftear).
- UI portada del proyecto V.E.I.N: sistema de widgets (ui_core) con fondos
  animados, bandas marquesina, paneles, titulo pulsante; menu principal con
  frases aleatorias, submenu deslizante de pistas, confirmacion de salida,
  extras y pausa.
- HUD de conduccion (marcha, km/h, tacometro, alerta de drift, nitro) y
  telemetria de debug en F1.
- Sistema de input con acciones mapeables y remapeo en caliente desde opciones.
- Audio 100% procedural (sin assets, sin licencias): motor sintetizado con
  armónicos cuyo pitch sigue el RPM (misma lógica de marchas que el HUD),
  chirrido de derrape proporcional al ángulo de deriva, rumor fuera de
  pista y whoosh de nitro, todo mezclado en streams continuos de raylib.

## Compilar

Ubicación canónica del repo en la máquina del administrador:
`/home/ansmoun/proyectos/1th-finishline`.

Requiere raylib 5.x (o 6.x-dev). Por defecto busca raylib en
`/home/ansmoun/Descargas/raylib`; se puede sobreescribir con la variable
`RAYLIB_BASE`.

```sh
cd /home/ansmoun/proyectos/1th-finishline
git fetch origin && git checkout main && git pull origin main
./build.sh && ./build/ShakoTan
```

### Instalar el juego (release)

`install.sh` actualiza el repo, compila y lanza. Los releases se etiquetan
con tags `vX.Y.Z` (actual: `v0.5.0`); para jugar un release concreto:

```sh
git fetch --tags origin && git checkout v0.5.0
REPO_DIR=$PWD RAYLIB_BASE=/ruta/a/raylib sh install.sh
```

En Void Linux necesita `sudo xbps-install -S glu libglvnd-devel libX11-devel
mesa-devel` para el enlace de escritorio; `install.sh` avisa con ese comando
si faltan las cabeceras, y `RAYLIB_PLATFORM=PLATFORM_MEMORY sh install.sh`
funciona sin display.

### Instalar raylib desde cero

```sh
git clone --depth 1 https://github.com/raysan5/raylib
cd raylib/src && make PLATFORM=PLATFORM_DESKTOP
```

`build.sh` busca la libreria en `$RAYLIB_BASE` (por defecto
`/home/ansmoun/Descargas/raylib`); apuntalo al clon:

```sh
cd ../.. && RAYLIB_BASE=$PWD/raylib ./build.sh
```

Sin display (servidor/contenedor): compila raylib con
`make PLATFORM=PLATFORM_MEMORY` y usa
`RAYLIB_PLATFORM=PLATFORM_MEMORY ./build.sh`; en ese modo el enlace no pide
`-lGL` ni `-lX11` y la verificacion es numerica (build 0 warnings + tests +
smoke 25 s con timeout, exit 124 = sin crash).

### Visor de modelos

El visor `tools/car_viewer.c` sigue disponible para evaluar carpetas de
GLB (coches nuevos, decor, personajes) con telemetria y dictamen
(PASA/NO PASA/BORRA + notas en `build/cars_verdicts.txt`):

```sh
tools/build_viewer.sh && ./build/car_viewer assets/cars
```

`build.sh` compila todos los `src/*.c` con `gcc -Wall -Wextra -std=c99 -O2`
y enlaza contra `libraylib.a` (la compila si no existe).

## Controles

| Tecla | Accion |
|---|---|
| W / Flecha arriba | Acelerar |
| S / Flecha abajo | Frenar / Reversa |
| A / D (o flechas) | Direccion |
| ESPACIO | Freno de mano (inicia drift) |
| SHIFT | Nitro (un toque abre la valvula) |
| R | Reiniciar en la meta |
| ESC | Pausa (en menu: confirmacion de salida) |
| F1 | Telemetria de debug |
| F3 | Contador de FPS |
| TAB | Cambiar modelo 3D |
| 1-9 | Cambiar de pista en carrera |
| PG-UP / PG-DN, HOME / END, INS / DEL | Ajuste manual de escala/altura/giro del modelo |
| Ctrl+Shift+0 / 1 | Liberar / restaurar limite de FPS |
| Ctrl+Shift+R | Parada de emergencia del coche |

Todos los controles de conduccion son remapeables en OPCIONES.

### Seleccion de pista

| Tecla | Accion |
|---|---|
| T | Modo de carrera: DUELO (con rival) / CONTRARRELOJ (solo record) |

### Extras (menu principal)

| Tecla | Accion |
|---|---|
| E | Eventos sandbox (cronos, entregas, sprints) |
| S | Estadisticas y records por pista |
| L | Liga nocturna (4 rivales, bolsa de campeon) |
| G | Ingresar codigo secreto |
| C | Creditos de assets |

### Garaje (seleccion de coche)

| Tecla | Accion |
|---|---|
| Izq / Der | Cambiar de coche |
| ENTER / ESPACIO | Elegir coche y correr |
| C | Ciclar tinte del coche |
| T / Y | Aleron: variante / color |
| U | Llantas (0 = originales, 1-8 = sets Kenney) |
| V | Modo vinilo (editar decal; flechas mueven, S/A escala, R rota 90, F refleja, ESC sale) |

### Vinilos propios (PNG del jugador)

Los PNG no van al repo: el juego busca decals en la primera carpeta que
contenga imagenes, en este orden:

1. `VINYL_DIR` (variable de entorno)
2. `vinilos/` junto al ejecutable
3. `vinilos/` en el directorio actual
4. `~/.local/share/ShakoTan/vinilos/` (migrado automaticamente desde `~/.local/share/1th-finishline/vinilos/`)

El decal se persiste por coche en `save.ini` y reaparece al recargar.

## Tus primeros 20 minutos (el bucle de juego)

El juego es un corredor nocturno estilo touge: la campana avanza por
capítulos y el dinero se gana corriendo y se gasta en el taller.

1. **Primera vuelta**: empieza en la pista del prólogo. El tutorial en
   pantalla te enseña a acelerar, frenar, derrapar, usar el nitro y llegar al
   taller. Al completar 1 vuelta se dispara el prólogo con su escena de
   historia (retratos y diálogo).
2. **Tu objetivo**: pulsa ESC en carrera — la pausa muestra siempre el
   objetivo del capítulo actual (récord que batir, dinero que juntar, rivales
   de liga que vencer...).
3. **Eventos**: en el menú principal entra en EXTRAS → [E]: retos de tiempo,
   entregas (vuelta limpia) y sprints punto-a-punto, cada uno con su pago.
4. **Duelos**: en la selección de pista, [T] alterna DUELO / CONTRARRELOJ.
   En duelo hay barras de SP (el que va detrás sangra; SP a 0 se rinde) y el
   panel de resultados muestra tu tiempo, la vuelta del rival y el cobro.
5. **Gasta**: con dinero, entra al TALLER (baliza 3D junto a la salida, o
   desde el menú): motor, neumáticos y frenos en 3 etapas, rines, tinte,
   alerón y vinilos. Cada etapa cambia la física de verdad.
6. **Sube la liga**: EXTRAS → [L]: 4 rivales por orden; al vencerlos a todos
   hay bolsa de campeonato y el capítulo final.
7. **Códigos**: EXTRAS → [G] acepta códigos secretos (hay uno en este
   README... casi: TOUGE2026).

Todo el progreso (dinero, capítulos, records, liga, códigos, vinilos) se
guarda solo. Si tu guardado viene de una versión antigua con capítulos
marcados en falso, el juego los repara al arrancar.

## Arquitectura

| Modulo | Responsabilidad |
|---|---|
| `src/car.c` | Fisica del coche (Pacejka por eje, circulo de friccion, drivetrain, nitro, inclinacion de carroceria) |
| `src/track.c` | Pistas: splines Catmull-Rom, malla de asfalto, altura/pendiente/proyeccion |
| `src/track_model.c` | Pistas-GLB (alpinas de TORCS): carga, altura por raycast, pendiente, salida |
| `src/decor.c` | Decorado procedural (conos/caja en splines; las alpinas traen el suyo horneado) |
| `src/camera.c` | Camara de persecucion con heading suavizado |
| `src/model.c` | Carga y render del modelo GLB del coche (slots, escala, offsets) |
| `src/hud.c` | HUD de conduccion (velocimetro, tacometro, nitro) |
| `src/menu.c` | Logo, menu principal, pausa, extras |
| `src/options.c` | Opciones de video y remapeo de teclas |
| `src/input.c` | Sistema de acciones mapeadas y navegacion de menus |
| `src/ui_core.c` | Widgets de UI reutilizables (paneles, fondos, titulos, listas) |
| `src/audio_sys.c` | Audio procedural: motor por RPM, derrape, rumor, nitro |
| `src/main.c` | Maquina de estados y bucle principal |
| `assets/data/frases.txt` | Frases aleatorias del menu |

Convenciones: C99 sin comentarios, 0 warnings con `-Wall -Wextra`, mensajes de
HUD y menus en espanol.

### Catalogo actual

El catalogo del juego son los 14 GLB de `assets/cars/` (TAB cicla).
El visor de coches de la primera revision (`assets/cars_packs/`) fue
reemplazado por este catalogo; su dictamen historico vive en
`ia-read/reportes/` y el veredicto de porteo en `docs/DECISIONES.md`.

## Roadmap

1. **Vuelta cronometrada**: checkpoints + meta sobre `ProjectToTrack`, tiempo
   de vuelta actual/ultima/mejor, HUD de carrera (en lugar de aparecernos ya
   corriendo), reset al ultimo checkpoint.
2. ~~**Audio**: motor (pitch por RPM), chirrido de drift, whoosh de nitro~~
   (hecho en `src/audio_sys.c`, pendiente de ajuste fino de mezcla).
3. **Particulas y feedback**: humo de rueda al derrapar, polvo fuera de pista,
   marcas de frenada, FOV dinamico con la velocidad y el nitro.
4. **Colisiones**: barreras laterales sobre la spline (distancia lateral +
   clamp), guardarrailes visuales en la touge.
5. **Ghost de la mejor vuelta**: grabar posiciones y reproducirlas.
6. **Garaje y tuning**: rediseniar el garage/tuning/parts de V.E.I.N contra la
   fisica nueva (los originales estaban acoplados a la fisica vieja).
7. **Rivales IA** que siguen la spline con velocidad segun curvatura.
8. ~~**Persistencia**: guardar opciones, remapeos y mejores vueltas entre
   sesiones~~ (hecho: save INI versionado, economia y records —
   `docs/SISTEMAS.md`).
9. **Decorado**: integrar en runtime el catalogo de `assets/decor/`;
   vegetacion, postes, niebla, cielo.
10. **Pegatinas**: importar PNG del usuario y componerlo sobre la textura del
    coche (slots con posicion/escala/rotacion en UV).
11. **Personajes 3D**: pipeline VRM aprobado (`docs/DECISIONES.md`); toon
    shading propio en raylib, retarget de animaciones y export del primer
    personaje disenado en VRoid Studio.
12. **Mundo abierto**: del prototipo 1 tile (`docs/MUNDO_ABIERTO.md`) al
    mundo con pistas propias (touge, ciudad, rural).
