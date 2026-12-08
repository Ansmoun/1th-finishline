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

## 2. Contratos fijos (definidos AHORA; cero coordinación durante la sesión)

Implementa en TU model.h EXACTAMENTE estas firmas en tu primer commit de B6
(para que la integración con ALFA sea mecánica). ALFA compila su UI contra este
contrato con stubs propios; tú NO esperas a ALFA para nada:

```c
enum { MODEL_REGION_BODY = 0, MODEL_REGION_INTERIOR, MODEL_REGION_GLASS, MODEL_REGION_WHEELS, MODEL_REGION_COUNT };
void ModelSetPaintRegion(int carId, int region, Color c);
int  ModelApplyVinyl(int carId, int vinylId, float escala, int region);
int  ModelSetWheelFrom(int carId, int srcCarId, int wheelSet);
```

## 3. RUTA FINAL BRAVO (estrictamente serial, solo archivos tuyos)

| Paso | Tarea (registro) | Archivos tuyos | Criterio de aceptación |
|---|---|---|---|
| B1 | #20 iluminación barata + niebla PERCEPTIBLE: reproducir con `tools/captura_japon.c` (día/noche/lluvia); sospechas: estado día por defecto, shader uNight con GL desktop, fog no aplicada al chunk | japon.c, captura_japon.c | capturas comparativas donde la noche SE VEA; estado inicial correcto |
| B2 | #21 árboles 3D low-poly (Quaternius/Kenney en assets/decor, licencia verificada), posición DATA-DRIVEN (altitud+pendiente+distancia a vía+clusters), no aleatoria; LOD barato | japon.c, decor.c, build_japon.py | capturas touge/ciudad/rural con bosques con sentido; bench Q1 OK |
| B3 | #19 UV en curvas ("gira el png"): proyección del asfalto por mundo (u = coordenada lateral real) en RibbonRow/route3 | japon.c | en radios pequeños el tile NO rota (captura antes/después) |
| B4 | #27 peralte transversal VARIABLE del DEM + imperfecciones (ruido en capa fina, cm-dm, sin romper desvío lecho 0.00): REPLAY OFFLINE primero (regla 2), gates k1≤22%/ribbon≤1.0, UN build de confirmación con cadena completa | tools/mundo_japon/build_japon.py, build_fine.py | `japon_test` 65 OK/1 FAIL o mejor; el canteo se ve y la física lo nota |
| B5 | #28 contención de tierra en cortes, cunetas, señales con chevrones en horquillas — colocación data-driven (corte=dz lateral, horquilla=radio pequeño), decor ya con licencia | build_japon.py, japon.c | capturas en 3 puntos + `valida_cruces` OK |
| B6 | #24/#25/#26 motor de máscaras: `ModelVinylRegion`/pintura por parte (BODY/INTERIOR/GLASS/WHEELS) vía materiales/UV del GLB — sin tintado global — y `ModelSetWheelFrom` (rueda de otro coche); firma EXACTA del §2 en tu PRIMER commit de esta tarea | model.c, model.h, car.c | vinilo y color SOLO en carrocería; interior pintable; rueda montada end-to-end |
| B7 | #29 drift como mecánica (física): derrape controlado (ángulo mantenible, velocidad no ruinosa, recuperación), recompensa ángulo×velocidad; harness C9 como red (umbrales antes/después) | car.c, input.c | curva de montaña de lado ≥ rápido que agarrado; coche recuperable |
| B8 | #30 faros reales (cono de luz de noche, 1-2 luces falsas por coche cercano, presupuesto Celeron) + emisivos freno/reversa | car.c, japon.c | captura nocturna con faros del jugador y un rival |
| B9 | #23 tráfico pulido + #15 rivales legibles (trazada clara, frenada anticipada PERCIBIDA, capturas de carrera completa) | japon.c, rival* | capturas de una carrera completa |
| B10+ | Si queda tiempo (auto-objetivos): #22 paquete de edificios (capturas comparativas antes de invertir), ribbon heightmap (HANDOVER §9c.4, replay offline), M11/M12 pulido | los tuyos | cada uno con su test/captura |

## 4. Si te bloqueas

No paras: siguiente tarea y bloqueo anotado con file:line. Un bloqueo de
"necesito veredicto visual" = dejar capturas + métricas + candidato y seguir.

## 5. Cierre (a las 7 h 30 min, esté donde esté)

Commit + push de lo estable y escribe `ia-read/ENTREGA-BRAVO-2026-12-08.md`:
tareas hechas, medias (file:line), PROPUESTAS pendientes de veredicto,
decisiones sin veredicto, objetivos auto-asignados, y la primera tarea
recomendada de la sesión siguiente. Nada sin commitear.
