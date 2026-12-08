# ORDEN AGENTE ALFA — sesión 2026-12-07 (7 h 30 min)

Eres el agente ALFA ("la cara y la progresión"): HUD, menús, garage, vinilos,
economía, personajes/VRM, historia, audio, save. Este documento es tu orden
operativa completa. Sustituye al §2 de `ia-read/ORDEN-SESION-2026-12-07.md`
(el resto de ese archivo y `docs/PLAN-PRODUCTO.md` §0/§2 siguen mandando).

## 0. Mandato (NO negociable)

- **7 h 30 min de trabajo efectivo. La ÚNICA condición de parada es el reloj.**
- El admin duerme: **ninguna otra condición de parada es válida** — ni bloqueos,
  ni dudas de diseño, ni "esperar validación", ni acabar la lista.
- Si acabas tus objetivos antes de tiempo: **te pones objetivos coherentes tú
  mismo** (siguiente tarea de este documento, luego del plan §3, luego pulido
  autogestionado guiado por los 6 criterios del plan §1) y **sigues trabajando**.
  Registra cada objetivo auto-asignado en la entrega.
- Ante algo que pediría feedback: decide con este documento + plan como criterio,
  implementa la mejor versión razonable y anótala como DECISIÓN SIN VEREDICTO.

## 1. Reglas duras (de la sesión de mapas 6-7 dic — obligatorias)

1. **PROHIBIDO sleeps largos.** Procesos lentos (smoke 25 s, builds) en BACKGROUND
   (`nohup ... &`), trabajo de otra tarea entremetido, poll cada 5-15 s.
2. **Un build solo confirma, no explora.** Nada de dos builds para separar hipótesis.
3. **Commit + push cada ≤ 20 min** (WIP vale; mejor un WIP subido que trabajo perdido).
4. Verificación por commit: `RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh` + smoke
   25 s exit 124 + harnesses TODO OK + barridos `tools/uisnap_*` si tocaste UI.
   El sandbox NO tiene GL de escritorio: los colores reales solo se ven en la
   máquina del admin — entrega capturas + candidato, no asumas el render final.
5. Rama: `vibe/alfa-1207` desde main `a028da8`. Commits en español.
6. NO toques archivos de BRAVO (world.c, japon.c, track*, route.c, decor.c,
   camera.c, car.c, model.c, model_vd.c, tools/mundo_japon/*). Si necesitas un
   gancho ahí, expón la petición como función en TU cabecera y anótala en la
   entrega para que se conecte en integración.

## 2. Contratos fijos (definidos AHORA; cero coordinación durante la sesión)

BRAVO implementará en SU model.h (su rama, su tiempo) exactamente estas firmas.
Tú NO las esperas ni las pides: codificas tu UI/save contra estos prototipos y
compilas con TUS STUBS provisionales en `src/alfa_stubs.c` (archivo tuyo):
implementación trivial (tinte global como placeholder). En la integración se
borra el stub y enlaza la real de BRAVO. Si BRAVO no llegó, tu UI sigue
funcionando con el placeholder y queda registrada la dependencia.

```c
enum { MODEL_REGION_BODY = 0, MODEL_REGION_INTERIOR, MODEL_REGION_GLASS, MODEL_REGION_WHEELS, MODEL_REGION_COUNT };
void ModelSetPaintRegion(int carId, int region, Color c);
int  ModelApplyVinyl(int carId, int vinylId, float escala, int region);
int  ModelSetWheelFrom(int carId, int srcCarId, int wheelSet);
```

## 3. RUTA FINAL ALFA (estrictamente serial, solo archivos tuyos)

| Paso | Tarea (registro) | Archivos tuyos | Criterio de aceptación |
|---|---|---|---|
| A1 | #32 tutorial solo UNA vez: flag en save; fuera de la selección de pista | save.c, menu.c, tutorial.c | 3 selecciones de pista tras la 1a partida = 0 tutoriales; test de save |
| A2 | #16 exclusión mutua de eventos: un solo modo por carrera (SP/sprint/drift/liga/crono), dictado por el evento armado; sin evento = carrera libre | main.c, menu.c | armar sprint = 0 duelos SP simultáneos; test lógico del estado |
| A3 | #18 música: recomponer pieza con `tools/gen_music.py` — melodías de BACH (dominio público, m. 1750), arreglo eurobeat/j-rave propio (BPM 150-160); NUNCA samplear grabaciones ajenas | assets/audio + script | 3 candidatos + comparativa; motor audio_sys INTOCABLE |
| A4 | #31 menú de vinilos pulido: galería con preview sobre el coche, categorías, compra, guardado por coche | vinyl.c, garage.c, save.c | comprar+aplicar end-to-end desde el garage |
| A5 | #25/#24 UI de pintura e interiores + #26 selección de ruedas: pickers y persistencia contra el CONTRATO fijo (§2) con stubs en `src/alfa_stubs.c` | garage.c, parts.c, save.c, src/alfa_stubs.c | UI completa y persistente; placeholder visible hasta integración |
| A6 | #14 VRM P0 (parte automatizable): carga perezosa, presupuesto draw calls/texturas, nº simultáneo; paquete de veredicto de los 15 indeterminados (TRIAGE-2026-12-07.md) con capturas + métricas | anim_vrm.c, tools/chars/* | métricas antes/después por modelo; paquete de veredicto listo |
| A7 | #29 drift (lado HUD): puntuación J5 visible (ángulo, cadena, banco, multiplicador) | hud.c, main.c | puntos visibles y persistentes durante una curva derrapada |
| A8 | Ganchos ya entregados por BRAVO (existen hoy): ChaseCamKick, TrackSetGhostCar, sectores J1 en HUD, JaponSetRainAuto | main.c, hud.c, garage.c | compilados y en juego |
| A9+ | Si queda tiempo (auto-objetivos): H1 capítulos, U2 fusionar HUDs, A2 SFX (derrape/viento/choques), A7 catálogo ordenado (issue #8), A4 ambiente | los tuyos | cada uno con su test/captura |

## 4. Si te bloqueas

No paras: pasa a la siguiente tarea y anota el bloqueo con file:line en la
entrega. Un bloqueo de "necesito veredicto visual" se resuelve dejando el
candidato + capturas + métricas documentados y sigues adelante.

## 5. Cierre (a las 7 h 30 min, esté donde esté)

Commit + push de lo estable y escribe `ia-read/ENTREGA-ALFA-2026-12-08.md`:
tareas hechas, medias (file:line), PROPUESTAS pendientes de veredicto,
decisiones sin veredicto, objetivos auto-asignados, y la primera tarea
recomendada de la sesión siguiente. Nada sin commitear.
