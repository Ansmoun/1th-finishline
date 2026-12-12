# ORDEN ALFA — 2026-12-12 [A]

## Sesión: 7 horas 30 minutos de trabajo efectivo

SESIÓN ACTIVA. Reloj corriendo; la ÚNICA condición de parada es el reloj.
Commit + push cada 20 minutos como máximo (WIP vale, commits en español,
directo a `main`). Prohibido sleeps largos (proceso en background + poll
cada 5-15 s). Máximo 20 llamadas de análisis de imagen POR RESPUESTA; el
resto de verificación visual, numérica (numpy/PIL) o con los harness del
repo (`tools/uisnap_hud.c` es tu referencia de solapes). Sin secretos ni
recursos públicos jamás.

## Entorno: verificar ANTES DE EMPEZAR (sin esto NO se empieza)

`git pull --rebase`; raylib compilada; `build.sh PLATFORM_MEMORY` con
**0 warnings**; smoke 25 s (**exit 124**); batería de tests de CI
**verde**. Si no está verde, arreglar primero y reportarlo en la ENTREGA.

## Estado actual (HEAD `8e59213`)

- Motor de audio A2 y menús/garage/economía/historia ya existen; el
  problema declarado por el admin es que los SISTEMAS no se componen
  en juego real: no hay carrera rápida que junte modo + trazada +
  coche + clima/hora + tráfico + rival, y el esqueleto de eventos
  (`src/eventos.c`, exclusión mutua A2/#16) no es jugable.
- Ciclo día/noche (M5), lluvia (M12), tráfico (M7) EXISTEN como
  sistemas: tu trabajo es COMponerlos, no re-implementarlos. Usar las
  APIs existentes (`JaponSetRainAuto`, selección de hora si existe;
  si falta alguna perilla, pedirla como interface `include/*.h` a la
  coordinadora — `japon.c` es de BRAVO, NO lo edits).
- Suspensión con roll físico (`833a937`) reciente: no tocar `car.c`
  (BRAVO).
- BRAVO trabaja HOY en assets/coches/entorno (`model.c`, `decor.c`,
  `japon.c`, `tuning.c`). Cero solape si respetas el territorio.

## Orden operativa (hitos con criterio de aceptación medible)

### Hito 1 — Carrera rápida (F2): pantalla de setup que compone lo existente

Pantalla (menu.c) con: modo (sprint / contrarreloj / duelo / drift /
tráfico), trazada + sentido, coche propio, clima (seco/lluvia) y hora
del día, tráfico (off/ligero/denso), rival (coche + nivel). Que lance
la carrera componiendo los sistemas ya existentes y al terminar vuelva
al menú con resultados.

- **Aceptación**: (a) la pantalla completa es navegable con teclado y
  lanza los 5 modos (captura de la pantalla con la selección
  visible); (b) una partida completa configurada por ti termina en
  resultados y regresa al menú sin crash (smoke extendido de la ruta);
  (c) la selección de clima/hora se percibe: A/B de la misma trazada
  de día vs tarde/lluvia (delta numérico de luminancia de cielo >
  15%); (d) test UI verde (`ui_test`) y `uisnap` sin solapes nuevos.

### Hito 2 — Eventos jugables (F1): plantilla + tablón

Plantilla de evento (modo + trazada + hora + clima + tráfico +
requisitos + recompensa) instanciable desde datos (`include/eventos.h`
ya tiene el esqueleto), 3 eventos de ejemplo instanciados y un tablón/
lista en el menú para aceptarlos. Sin narrativa (capitulos.c sigue
siendo su propio modo).

- **Aceptación**: (a) los 3 eventos aparecen en el tablón, se aceptan
  y lanzan la configuración correcta (sonda de estado al arrancar la
  carrera: modo/trazada/clima legibles de la plantilla); (b) al
  completar uno, la recompensa se abona vía `economy.c` y el evento
  queda marcado (persistencia con `save.c`); (c) exclusión mutua con
  historia preservada (regresión del test de modos).

### Hito 3 — Fixes HUD baratos (D1 + D2)

- D1: el tutorial reaparece — reproducir, encontrar la causa (flag
  guardado en slot no activo, o mostrado por capítulo ignorando el
  flag) y arreglarlo.
  **Aceptación**: con save nuevo aparece UNA vez; tras completarlo y
  reiniciar no reaparece (test de save con doble arranque en el
  harness headless).
- D2: indicador de drift gigante y superpuesto — reducir, reposicionar
  cerca del cluster, escalar con `UIHudS()`.
  **Aceptación**: `uisnap` sin solapes con velocidad/nitro/minimapa a
  640x360 y 1280x720; área del indicador reducida (A/B de píxeles del
  bloque, objetivo <= 40% del área actual).

### Hito 4 — Economía del drift (A5) — SOLO si el reloj lo permite

Pagar drift SOLO en modo/evento drift; en carreras normales, cero pago
(parte del dinero por drift desaparece, la recomendación vigente es
retirarlo del todo — si el admin dice lo contrario, escalar).

- **Aceptación**: en carrera normal el pending de drift no abona (test
  de economía con A/B numérico de saldo); en modo drift sí abona
  igual que hoy; `economy_test`/regresiones verdes.

## Reglas sagradas (territorio)

- TUYOS: `hud.c`, `menu.c`, `garage.c`, `vinyl.c`, `save.c`,
  `economy.c`, `anim_vrm.c`, `dialog.c`, `capitulos.c`, `main.c`,
  `audio_sys.c`, A-/H-/U-series.
- DE BRAVO (PROHIBIDO editar): `japon.c`, `track*.c`, `decor.c`,
  `pois.c`, `route.c`, `car.c`, `model.c`, `model_vd.c`, `tuning.c`,
  `parts.c`, `rival*.c`, `camera.c`. Perillas que falten (p. ej. fijar
  hora inicial) se piden como interface en `include/*.h` + nota en la
  ENTREGA, o patch sugerido que la coordinadora pasa a BRAVO.
- No commitear assets binarios nuevos (REPO_PESO): lo visual lo trae
  BRAVO.

## Cierre

`ia-read/ENTREGA-ALFA-2026-12-12.md` con: qué se hizo, criterios de
aceptación cumplidos (con números/AB), HEAD final, y cualquier petición
de interface a BRAVO. TODO pusheado. Sin entregable, la sesión cuenta
como fallida.
