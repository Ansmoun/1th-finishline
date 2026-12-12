# ORDEN BRAVO — 2026-12-12 [A]

## Sesión: 7 horas 30 minutos de trabajo efectivo

SESIÓN ACTIVA. Reloj corriendo; la ÚNICA condición de parada es el reloj.
**PROHIBIDO PARAR ANTES DE HORA BAJO NINGUNA CIRCUNSTANCIA**: la jornada
termina SOLO cuando se cumplan las 7 h 30 m. Cualquier intento de parar,
pausar o "esperar instrucciones" antes de esa hora es UN ERROR. Si
cumples todos los objetivos y sobra tiempo, NO pidas permiso ni te
detengas: propón y ejecuta tus PROPIOS objetivos adicionales (más assets
del inventario, pulido de pipeline, tests) hasta que el reloj llegue al
final de la jornada.
Commit + push cada 20 minutos como máximo (WIP vale, commits en español,
directo a `main`). Prohibido sleeps largos (proceso en background + poll
cada 5-15 s). Máximo 20 llamadas de análisis de imagen POR RESPUESTA; el
resto de verificación visual, numérica (numpy/PIL) o con los harness del
repo. Sin secretos ni recursos públicos jamás.

## Entorno: verificar ANTES DE EMPEZAR (sin esto NO se empieza)

1. `git pull --rebase` en el clon; raylib compilada; `build.sh
   PLATFORM_MEMORY` con **0 warnings**; smoke 25 s (**exit 124**);
   batería de tests de CI **verde**. Si no está verde, arreglar primero
   y reportarlo en la ENTREGA.
2. Blender 4.2.x headless reinstalable si /tmp se limpió (receta
   completa en `docs/TOON-PIPELINE.md` §1, incluida la trampa de
   `LD_LIBRARY_PATH` y el bootstrap sin sudo).

## Estado actual (HEAD `8e59213`)

- Suspensión con DOF de roll físico + vía visual de ruedas + fix del
  doble conteo de pendiente: `833a937` (NO repetir ni revertir).
- Pipeline toon de Blender documentado y demostrado con el evo9:
  `docs/TOON-PIPELINE.md` + `tools/blender_toon/`. El evo9 ya existe
  como `evo9_modular/` (body blanco + wing + wheels en coordenadas de
  coche). NO re-hacer el evo9: es la referencia del patrón.
- Escaneo de assets con capturas y créditos en
  `ia-read/scan-assets-cc0/` (laminas por categoría). Los GLB fuente
  NO están en el repo (REPO_PESO): re-descargarlos en esta sesión con
  los créditos de `capturas_sketchfab_creditos.json` / `README.md`
  (Sketchfab requiere token del admin — está en la conversación de la
  coordinadora; NO commitearlo nunca).
- Veredictos del admin ya dados: garaje Lexyc16 APROBADO como estándar;
  descartado AZ-1 lowpoly, neon_city, ruedas todoterreno del pack,
  TODO Kenney para coches. Vinilos tipo Miku: limpiables por recolor,
  no descartar el coche sin probar el pipeline.

## Orden operativa (hitos con criterio de aceptación medible)

### Hito 1 — Dos coches del garaje, del GLB crudo al juego (PRIORIDAD)

Coger **R34 GT-R** (Lexyc16) y **AE86 Trueno** (Lexyc16):
buscar → descargar → toonificar + **decimado si aprovechable** (criterio:
reducir hasta que el triaje visual por sondas deje de perder silueta;
objetivo orientativo <= 40k tris por coche para el presupuesto Celeron
847, LO MEDIDO manda) → recolor blanco selectivo (patrón evo9, sombras/AO
intactas) → luces por textura → GLB final.

- **Aceptación**: (a) ambos coches cargan como coche seleccionable y
  conducible en carrera (catalog en `model.c`/`model_vd.c`, tu
  territorio); (b) captura del juego (harness existente de capturas)
  con luminancia de la zona del coche coherente con el evo9 blanco
  aprobado (mediana > 160) y contornos/luces visibles por A/B; (c)
  sonda de tris por coche impresa en la entrega; (d) créditos CC-BY de
  Lexyc16 añadidos a `assets/data/creditos.txt` (CI `gen_creditos`
  verde).
- Iterar GLBs FUERA de git (REPO_PESO §2): solo el GLB final entra a
  `assets/cars/`. Un activo vigente = una copia en historial.

### Hito 2 — Piezas de tuning aplicables vía anchor points

- **Aceptación**: al menos 4 rines del pack DevPoly3D y 2 alerones
  (DevPoly3D + BCL) convertidos a GLBs en coordenadas de PIEZA
  (origen = punto de montaje), montables sobre el R34 y el AE86 desde
  `tuning.c`/`parts.c` con anclaje medido del GLB de cada coche (no
  offsets fijos globales — el feedback B4 lo vetó). A/B: captura con
  pieza vs sin pieza, diff > 2000 px en la zona del alerón; rines
  visibles en las 4 esquinas por sonda. Vinilo de prueba del sistema
  existente sigue funcionando (regression `vinyl_test` verde).

### Hito 3 — Entorno: barandas, rocas y calle japonesa (lo que falta)

Buscar/descargar (CC0/CC-BY, créditos) lo verificado como faltante en
`docs/INVENTARIO-ASSETS-NECESARIOS.md` §3: **barandas/guardrails,
rocas low-poly instanciables, y malla de calle japonesa** (si no hay
malla utilizable, atlas de asfalto PolyHaven ya en repo + geometría
propia de líneas — sin quads con textura tileada, que fue vetado).
Toonificar con decimado y aplicar como decor instanciable en las
trazadas (`decor.c`/`pois.c`).

- **Aceptación**: guardarraya o barra instanciada a lo largo de >= 1
  trazada completa con sonda de densidad (>= 1 instancia cada <= 12 m
  en tramos de curva); rocas >= 30 instancias con composición (no
  uniforme, criterio C4 ya implementado); test `japon_test` verde;
  captura A/B de la trazada con y sin los nuevos props.

### Hito 4 — Interiores y clutter (solo si el reloj lo permite)

Taller (interior con lift/compresor/llantas), clutter de relleno
(cajas, neumáticos, estanterías), casas reckzilla ya aprobadas
instanciadas en al menos una zona urbana de una trazada.
- **Aceptación**: captura del interior/taller desde el juego o harness
  con >= 6 objetos distintos por sonda de color y POCOS tris (presupuesto
  documentado); casas visibles en la zona urbana (A/B).

### Hitos 5-9 — Nuevas demandas del admin (en este orden de prioridad, según reloj)

### Hito 5 — Coche extra: Toyota GT86 o Subaru BRZ

Mismo pipeline del Hito 1 (buscar CC-BY/CC0 limpio → toon + decimado →
blanco selectivo → luces por textura → jugable). Criterio de picking:
que combine con el garaje Lexyc16 (estilo/polys), sin vinilos raros.

- **Aceptación**: mismo criterio del Hito 1 (jugable, captura con
  luminancia coherente, sonda de tris, créditos).

### Hito 6 — Pistas de Torcs (movido desde ALFA por orden del admin)

Investigar el pipeline export→juego de pistas de TORCS (formato, tools,
licencia GPL de los datos) y exportar AL MENOS 2 pistas nuevas al juego
con el pipeline existente de track*.c. INCLUI dos fixes de torcs que
estaban en investigación de ALFA (son archivos TUYOS): (a) lógica del
minimapa en pistas torcs (mapeo minimapa↔mundo), (b) aura transparente
de árboles torcs (se ve el "inframundo" a través — causa probable
sorting/alpha; diagnosticar con sondas y arreglar).

- **Aceptación**: (a) 2 pistas nuevas jugables de principio a fin con
  créditos/licencia documentados; (b) minimapa alineado en pistas torcs
  (mismo criterio del test minimap_align existente); (c) A/B del fix de
  árboles (pixeles de fondo visibles a través del billboard = 0 detrás
  de la copa).

### Hito 7 — Música (búsqueda e ingesta)

Según `docs/PROPUESTA-MUSICA-JAPONESA-LIBRE.md` (Dova-Syndrome, H/Mix,
Amacha vivos; Maou 502 hoy, reintentar): eurobeat 150-180 BPM sin vocal
(carreras) + city-pop/funk nocturno (menús). Auditar licencia/duración/
BPM/autor de cada pieza ANTES de integrar; sin licencia legible →
descartada. Ingerir 4-6 piezas y entregarlas listas para que ALFA las
conecte al selector existente (defaults sin tocar). Créditos de CADA
pieza en el archivo de créditos.

- **Aceptación**: piezas en `assets/` dentro de los límites de peso del
  doc, lista de candidatas con datos (autor/licencia/BPM/uso) en
  `ia-read/`, créditos actualizados (gen_creditos verde).

### Hito 8 — Assets 2D: dibujos y UI

Buscar/descargar CC0/CC-BY (o dibujar): iconos HUD, marcos/paneles de
menú, fondos, decorativos de UI coherentes con el estilo toon. Entregar
a `assets/` con nombres claros (la coordinadora los pasa a ALFA, dueño
de la estética de menús/HUD).

- **Aceptación**: lamina con los 2D + licencias por pieza + nombres de
  archivo propuestos; nada se aplica a hud.c/menu.c (no es tu archivo).

### Hito 9 — Animaciones para personajes

Buscar animaciones CC compatibles con la línea VRM (idle, caminar,
correr, conducir; formatos que el pipeline `anim_vrm.c` pueda ingestar;
OJO licencias: evitar rips de Mixamo re-empaquetados sin permiso,
preferir fuentes CC0/CC-BY verificables o datos de animación limpios).

- **Aceptación**: inventario de fuentes con licencia + 2-4 clips
  descargados y verificados por sonda (esqueleto/huesos compatibles
  con el rig VRM de `anim_vrm.c`) + nota de integración para ALFA
  (dueño de anim_vrm.c). NO integrar en el juego.

## Reglas sagradas (territorio) — ACTUALIZADO [C]

- TUYOS: `japon.c`, `track*.c`, `decor.c`, `pois.c`, `route.c`,
  `model.c`, `model_vd.c`, `tuning.c`, `parts.c`, B-/M-series.
  CAMBIO [C]: `car.c`, `camera.c` y `rival*.c` pasaron a ALFA (orden de
  game feel del admin). Si tu trabajo de assets necesita un gancho ahí,
  propón la interface en `include/*.h` o entrega patch sugerido en la
  ENTREGA; no los edites directo.
- DE ALFA (PROHIBIDO editar): `hud.c`, `menu.c`, `garage.c`, `vinyl.c`,
  `save.c`, `economy.c`, `anim_vrm.c`, `dialog.c`, `capitulos.c`,
  `audio_sys.c`, `options.c`, `eventos.c`, `qrsetup.c`, `select.c`,
  `car.c`, `camera.c`, `rival*.c`, `duelo.c`. `main.c` es de ALFA: si
  necesitas conectar algo ahí, entrega patch sugerido en la ENTREGA,
  nunca lo editas directo.
- Interfaces por `include/*.h`. La estética de menús/HUD es de ALFA:
  tus assets 2D/branding van a `assets/` con nombres claros y la
  coordinadora los pasa a ALFA.
- NOTA de coordinación [C]: ALFA trabaja HOY en su orden [C] (pausa,
  físicas/cámaras, ghost, modos, IA rival, investigación de atmósfera
  — para `japon.c`/`track*.c` ALFA solo entrega investigación y parches
  sugeridos, no edits). Cero solape si respetas el territorio de arriba.

## Cierre

`ia-read/ENTREGA-BRAVO-2026-12-12.md` con: qué se hizo, criterios de
aceptación cumplidos (con números), HEAD final, créditos añadidos, y
lista de assets nuevos con su licencia. TODO pusheado. Sin entregable,
la sesión cuenta como fallida.
