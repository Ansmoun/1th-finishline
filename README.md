# 1th-finishline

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
- Nitro de botella unica: solo con gas y en movimiento, se vacia sola, sin
  regeneracion.
- Nueve pistas reales convertidas de TORCS (GLB con texturas embebidas,
  reescaladas a 384 px):
  1. Alpina 1 (montana de 1250 m con 183 m de desnivel).
  2. Alpina 2 (variante nevada).
  3. Ciudad Street 1 (circuito urbano, ideal para carreras clandestinas).
  4. E-Road (carretera rural de rectas rapidas).
  5. Aalborg (circuito tecnico).
  6. Ole Road 1 (carretera con collados).
  7. G-Track 3 (montana con desniveles fuertes).
  8. Corkscrew (descenso de montana en tornillo).
  9. Wheel 1 (circuito con cruces a distinto nivel). Teclas 1-9 o desde
  la pantalla de seleccion de pista (lista con captura y datos de cada
  una: mallas fundidas, triangulos y mallas de valla con colision).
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
./build.sh && ./build/1th-finishline
```

### Visor de packs de coches

`assets/cars_packs/` contiene los coches dictaminados PASA: los 12 de
Cosmo, el coupe PSX de boggle (con tinte de carroceria por codigo, tecla
C en el juego) y el coche oxidado de ggbot. Los packs kenney,
quaternius, rgsdev, designersoup, nepenthe y kokori fueron descartados
(dictamen completo en `assets/cars_packs/VEREDICTOS.md`). Los conos y la
caja de Kenney dictaminados como decoracion viven en `assets/decor/`.
El juego usa `cosmo/coupe.glb` (mustang) y `cosmo/italia.glb` como
coches preferidos; TAB cicla los 16 modelos, C cicla el color de
carroceria; el visor `tools/car_viewer.c` sigue disponible para evaluar
futuros packs:

```sh
tools/build_viewer.sh && ./build/car_viewer assets/cars_packs
```

Barra inferior a todo el ancho con la telemetria del modelo actual
(nombre del archivo, ruta, tris, verts, meshes, materiales, texturas,
peso, bbox) mas botones de dictamen: **PASA [P]**, **NO PASA [N]**,
**BORRA [B]** (clicables o por teclado) y **EDITAR NOTA [ENTER]** para
dejar notas adjuntas al modelo. Los dictamenes y notas se guardan en
`build/cars_verdicts.txt` al instante y sobreviven entre sesiones, con
clave `pack/archivo.glb` (sobreviven a reordenamientos y podas); el
informe `build/cars_report.txt` con telemetria completa, dictamen y
nota se genera al arrancar. Controles:
IZQ/DER o TAB cambia de coche, PG-UP/PG-DN salta de pack, arrastre
orbita, rueda hace zoom, ESPACIO alterna rotacion automatica, C cicla
el color de carroceria, W activa wireframe, F12 guarda captura en
`build/shots/`.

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

### Pistas y packs de la segunda revision (rama touge)

Tras el dictamen de la segunda tanda, `assets/cars_packs/` queda con 15
GLB aprobados (12 cosmo + 2 boggle + 1 ggbot); los 43 NO PASA se
eliminaron. Las montanas alpinas viven en `assets/tracks/`. Ver
licencias, advertencia GPL de TORCS y el dictamen completo en
`assets/cars_packs/`.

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
8. **Persistencia**: guardar opciones, remapeos y mejores vueltas entre
   sesiones.
9. **Decorado**: vegetacion, postes, niebla, cielo (kits CC0 de Kenney/
   Quaternius, o modelos propios low-poly con texturas horneadas).
10. **Pegatinas**: importar PNG del usuario y componerlo sobre la textura del
    coche (slots con posicion/escala/rotacion en UV).
