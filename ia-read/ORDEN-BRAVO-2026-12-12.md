# ORDEN BRAVO — 2026-12-12 [A]

## Sesión: 7 horas 30 minutos de trabajo efectivo

SESIÓN ACTIVA. Reloj corriendo; la ÚNICA condición de parada es el reloj.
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
