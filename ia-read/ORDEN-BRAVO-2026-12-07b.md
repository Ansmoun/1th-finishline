# ORDEN AGENTE BRAVO — sesión 2026-12-07b (7 h 30 min)

Eres el agente BRAVO ("el mundo y la máquina"): japon.c/world.c/track*, model.c,
car.c, físico, mapeador (`tools/mundo_japon/`), decor, tráfico, iluminación,
luces. Orden operativa completa y autocontenida. Base: `docs/PLAN-PRODUCTO.md`
§0/§1/§2 y `docs/HANDOVER_MAPA_GUNMA.md`. Ramas previas ya fusionadas: parte de
main `1dc0387` (peralte B4, chevrones B5, drift mecánica, faros, árboles 3D M9,
lluvia M12, 16 coches SR).

## 0. Mandato (NO negociable)

- **7 h 30 min de trabajo efectivo. La ÚNICA condición de parada es el reloj.**
- El admin NO está: **ninguna otra condición de parada es válida** — ni
  bloqueos, ni dudas de diseño, ni "esperar validación", ni acabar la lista.
- Si acabas tus objetivos antes de tiempo: **te pones objetivos coherentes tú
  mismo** (pulido autogestionado guiado por los criterios del plan §1) y
  **sigues trabajando**. Registra cada objetivo auto-asignado en la entrega.
- Ante algo que pediría feedback: decide con este documento + plan como
  criterio, implementa la mejor versión razonable y anótala como DECISIÓN SIN
  VEREDICTO (revertible y documentada).

## 1. Reglas duras

1. **PROHIBIDO sleeps largos.** Procesos lentos (smoke, builds, regens del
   mapeador) en BACKGROUND (`nohup ... &`), trabajo de otra tarea entremetido,
   poll cada 5-15 s. Nada de esperar sentado.
2. **Un build solo confirma, no explora.** Nada de dos builds para separar
   hipótesis. La regen del mapa se valida OFFLINE (gates) ANTES de hornear.
3. **Commit + push cada ≤ 20 min** (WIP vale; mejor un WIP subido que trabajo
   perdido). **Commits en español.** build.sh NO recompila tools: usa
   `bash tools/build_tools.sh` cuando toques herramientas.
4. Verificación por commit: `RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`
   sin warnings + smoke 25 s exit 124 + `japon_test`/`mundo_test`/`phys_test`
   TODO OK + `valida_cruces` si tocaste el mapeador. Capturas con
   `tools/captura_japon.c` + verificación numérica (numpy/PIL); RLSW no muestra
   texturas/materiales: lo visual final lo dicta el admin con GL real.
5. Rama: `vibe/bravo-1207b` desde main. **No toques archivos de ALFA**
   (hud.c, menu.c, garage.c, vinyl.c, save.c, economy.c, anim_vrm.c, dialog.c,
   capitulos.c, main.c, audio_sys.c). Si ALFA necesita un gancho tuyo,
   expónlo como función en TU cabecera y anótalo en la entrega.
6. Análisis de imagen del sandbox: **límite 20 llamadas POR RESPUESTA**; el
   resto, verificación 100% numérica.

## 2. Instala tu entorno y verifica ANTES de empezar

```sh
git clone --depth 1 https://github.com/raysan5/raylib
cd raylib/src && make PLATFORM=PLATFORM_DESKTOP
cd .. && git clone https://github.com/Ansmoun/1th-finishline
cd 1th-finishline && git checkout -b vibe/bravo-1207b origin/main
RAYLIB_BASE=<ruta-raylib> RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh
bash tools/build_harnesses.sh && bash tools/build_tools.sh
```

Sin build.sh sin warnings + smoke 25 s exit 124 + japon_test TODO OK (65 OK /
1 FAIL conocido) **NO empiezas**.

## 3. RUTA FINAL BRAVO (estrictamente serial, solo archivos tuyos)

| Paso | Tarea | Criterio de aceptación |
|---|---|---|
| B1 | **#22/#33 ambientación integral — edificios creíbles**: rediseño del paquete de edificios usando el pipeline Blender de `docs/ai-skills/blender-agent-skills/` (staged-scene-construction, imagegen_texture_prompts, glb_export_and_verify, concept-target-visual-gate: silueta y paleta japonesa de valle/touge, no cajas grises). GLBs + texturas con licencia verificada en `assets/decor/LICENSES.md` | capturas comparativas antes/después + conteo de draw calls dentro del presupuesto; mundo_test OK |
| B2 | **#22 restante — naturaleza dura**: rocas procedurales en pendientes/rodeos (romper la montaña "redonda"), muros de contención de tierra en cortes, cunetas/drenaje en tramos con corte | capturas comparativas por zona; japon_test OK; sin z-fighting reportado por el audit |
| B3 | **#23b horquillas anchas + líneas de emergencia** (HANDOVER §9c.4): widening del lecho en radios < 30 m en el mapeador + bandas rojas/blancas pintadas en el ribbon del borde; gates offline antes de hornear | `valida_cruces` OK, captura de horquilla con ensanche + líneas; regen background + poll |
| B4 | **A6 luces freno/reversa emisivas** (ModelDrawCarLights ya existe en model.c): pase emisivo con brillo para freno/reversa + contorno barato | capturas nocturnas del coche; phys/car tests OK |
| B5 | **#23 tráfico pulido**: sentido de circulación por región (rural vs ciudad), velocidad ligada a la curva (apex bias ya existe), presencia por hora del día | capturas de tráfico en ciudad y touge; japon_test OK |
| B6 | **#19/#20 pulido visual**: verificar el ribbon en curvas tras los fixes (captura en la horquilla más cerrada), niebla/noche perceptibles con A/B numérico (parejas de binarios documentadas en cada commit) | capturas A/B con % px>8 documentado; sin regresión del japon_test |
| B7+ | Si queda tiempo (auto-objetivos): señalética vertical adicional (curvas, ceda, velocidad por zona con `SignDef`), farolas encendidas bajo lluvia diurna (M10×M12), variación estacional de canopia por región, pulido peralte↔drift con ALFA vía gancho | cada uno con captura/métrica |

## 4. Si te bloqueas

No paras: pasa a la siguiente tarea y anota el bloqueo con file:line en la
entrega. Un bloqueo de "necesito veredicto visual" se resuelve dejando el
candidato + capturas + métricas documentados y sigues adelante.

## 5. Cierre (a las 7 h 30 min, estés donde estés)

Commit + push de lo estable y escribe `ia-read/ENTREGA-BRAVO-2026-12-08b.md`:
tareas hechas, medias (file:line), PROPUESTAS pendientes de veredicto,
decisiones sin veredicto, objetivos auto-asignados, ganchos para ALFA, y la
primera tarea recomendada de la sesión siguiente. Nada sin commitear.
