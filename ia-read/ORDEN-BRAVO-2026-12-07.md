# ORDEN AGENTE BRAVO — sesión 2026-12-07 (7 h 30 min)

Eres el agente BRAVO ("el mundo y las máquinas"): mundo/ambiente, tráficos,
rivales, física, coches, luces, efectos, streaming, rendimiento y TODO el
pipeline del mapa (`tools/mundo_japon/*`). Este documento es tu orden operativa
completa. Sustituye al §2 de `ia-read/ORDEN-SESION-2026-12-07.md` (el resto de
ese archivo y `docs/PLAN-PRODUCTO.md` §0/§2 siguen mandando).

## 0. Mandato (NO negociable)

- **7 h 30 min de trabajo efectivo. La ÚNICA condición de parada es el reloj.**
- El admin duerme: **ninguna otra condición de parada es válida** — ni bloqueos,
  ni dudas de diseño, ni "esperar validación", ni acabar la lista.
- Si acabas tus objetivos antes de tiempo: **te pones objetivos coherentes tú
  mismo** (siguiente tarea de este documento, luego del plan §3, luego pulido
  autogestionado) y **sigues trabajando**. Registra cada objetivo auto-asignado.
- Ante algo que pediría feedback: decide con este documento + plan como criterio,
  implementa la mejor versión razonable y anótala como DECISIÓN SIN VEREDICTO.

## 1. Reglas duras (de la sesión de mapas 6-7 dic — obligatorias)

1. **PROHIBIDO sleeps largos.** El build de assets (~50 s) y el smoke (25 s) van
   en BACKGROUND (`nohup ... &`) con trabajo de otra tarea entremetido; poll 5-15 s.
2. **Un build solo confirma, no explora.** Antes de cualquier cambio del mapeador:
   replay OFFLINE (numpy sobre dumps de `JPN_DUMP_PROFILES`) que replique el
   defecto a ±0.05 m. El sim ya demostró replicar al build exacto. Nunca dos
   builds para separar hipótesis.
3. **Cadena de regeneración obligatoria** si `roads.bin` cambia: `build_japon.py`
   → `build_fine.py` (con `JPN_PROFILES=<dump>`) → reconstruir `japon_test` (el
   meta se compila dentro) → `valida_cruces.py`. `japon_test` debe terminar
   65 OK / 1 FAIL o mejor; un asset desfasado invalida el test.
4. **Cache**: `JPN_DATA_DIR=/workspace/akagi-cache` (persistente); NUNCA
   `/tmp/akagi`. Cadena existente: añadir `JPN_CHAIN=/workspace/akagi-cache/chain_from_roads.json`.
5. Verificación por commit: `RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh` +
   smoke 25 s exit 124 + `japon_test` + `ghost_test` + `tools/bench` (Q1) si
   tocaste streaming/carga. Los colores reales solo se ven en la máquina del
   admin: entrega capturas + candidato.
6. Rama: `vibe/bravo-1207` desde main `a028da8`. Commits en español.
7. NO toques archivos de ALFA (hud.c, menu.c, select.c, ui_core.c, options.c,
   dialog*, portrait.c, credits.c, economy.c, save.c, parts.c, tuning.c, vinyl.c,
   audio_sys.c, anim_vrm.c, common.h, main.c). Pacta firmas vía cabeceras tuyas
   (japon.h, track.h, model.h, camera.h) y anota los ganchos en la entrega.

## 2. Tareas (en orden; criterio de aceptación en cada una)

**B1 — #20 iluminación barata y niebla perceptible (primero):**
re-verificación del admin FALLIDA ("no hay niebla, mundo muerto"). Reproduce con
`tools/captura_japon.c` (día/noche/lluvia), sospechas: estado día por defecto en
el juego real, shader uNight con GL de escritorio, o fog horneada sin aplicarse
al chunk. Criterio: capturas comparativas día/noche donde la noche SE VEA
(farolas, ventanas, fog) y el estado inicial del juego correcto.

**B2 — #21 árboles 3D, no billboards al revés:**
mallas low-poly reales (catálogo Quaternius/Kenney ya en `assets/decor`, con
licencia verificada) para sugi/matsu, con LOD barato. Posición **data-driven**:
bandas de altitud + pendiente + distancia a la vía + clusters de bosque del
heightmap (no aleatorio). Criterio: capturas touge/ciudad/rural con bosques con
sentido y presupuesto Q1 respetado (medir con `tools/bench`).

**B3 — #27 peralte/canteo transversal variable + imperfecciones (mapeador):**
la carretera hoy es plana en su sección: añadir cross-slope real del DEM por
muestra (el lado de ladera más alto) + micro-relieve (ruido en la capa fina,
amplitud cm-dm, sin romper el desvío lecho 0.00). REPLAY OFFLINE primero (regla
2), gates offline (pendiente k1≤22% k5, ribbon ≤1.0 worst) y UN build de
confirmación con la cadena completa. Criterio: en capturas/el test se ve el
canteo en ladera y la física lo nota; `japon_test` no empeora.

**B4 — #28 infraestructura vial real:**
muros de contención de tierra (muretes) donde el corte de ladera es fuerte,
cunetas/drenaje en tramos con pendiente, señales de curva con chevrones en las
horquillas (usar decor con licencia ya portado `611f4ff`). Colocación
data-driven (corte = dz lateral grande; horquilla = radio pequeño). Criterio:
capturas en 3 puntos concretos + `valida_cruces` OK.

**B5 — #24/#25 máscaras por parte del coche (motor):**
en model.c: exponer `ModelVinylRegion()` y pintura por parte (carrocería /
vidrios / interior / ruedas) usando materiales/UV del GLB — vinilos y color SOLO
en la carrocería, vidrios e interior intactos, interiores pintables. Nada de
tintado global. Documenta las firmas en tu cabecera para ALFA (A3/A4).

**B6 — #26 montaje de ruedas de otros modelos:**
API para montar la geometría de rueda de un coche del catálogo en otro
(`ModelSetWheelFrom(carId, setId)`), anclas existentes, sin duplicar mallas.
3 sets de datos los aporta ALFA (A4); tú pruebas el montaje con 1 set end-to-end.

**B7 — #29 drift como mecánica (física):**
hoy driftar = perder tracción y ir más lento (desventaja). Objetivo: derrape
controlado y sostenible (ángulo mantenible con contra-volante, velocidad mínima
no ruinosa, recuperación sin trompo), recompensado por ángulo×velocidad. Usa el
harness de física (C9) como red: 0-100, lat-g, deslizamiento con umbrales antes
y después. Criterio: una curva de montaña recorrida de lado es MÁS rápido o
igual que agarrado, y el coche es recuperable.

**B8 — #30 faros reales + luces emisivas:**
cono de luz proyectado al suelo de noche (barato, presupuesto Celeron: 1-2
luces falsas por coche cercano) + pase emisivo freno/marcha atrás. Criterio:
captura nocturna con el coche del jugador y un rival con faros visibles.

**B9 — #22 edificios creíbles (paquete de ambientación):**
con capturas comparativas antes de invertir: fachadas OSM con paleta japonesa,
techos variados, letreros; town2 sigue inalcanzable (decisión del admin
pendiente — NO regenerar el corredor sin orden).

**B10 — Si queda tiempo:** ribbon del heightmap (HANDOVER §9c.4, hipótesis (a)
escalón de rampa dentro del quad / (b) radio del stamp IDW — replay offline),
luego M11/M12 pulido y Q1 con `tools/bench`.

## 3. Si te bloqueas

No paras: siguiente tarea y bloqueo anotado con file:line. Un bloqueo de
"necesito veredicto visual" = dejar capturas + métricas + candidato y seguir.

## 4. Cierre (a las 7 h 30 min, esté donde esté)

Commit + push de lo estable y escribe `ia-read/ENTREGA-BRAVO-2026-12-08.md`:
tareas hechas, medias (file:line), PROPUESTAS pendientes de veredicto,
decisiones sin veredicto, objetivos auto-asignados, y la primera tarea
recomendada de la sesión siguiente. Nada sin commitear.
