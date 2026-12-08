# ORDEN AGENTE ALFA — sesión 2026-12-07b (7 h 30 min)

Eres el agente ALFA ("la cara y la progresión"): HUD, menús, garage, vinilos,
economía, personajes/VRM, historia, MÚSICA, save. Orden operativa completa y
autocontenida. Base: `docs/PLAN-PRODUCTO.md` §0/§1/§2. Ramas previas ya
fusionadas: parte de main `1dc0387` (coches SR 16, VRM aligerados 165→37 MB,
HUD delta ghost, drift con puntuación, menús pulidos).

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

1. **PROHIBIDO sleeps largos.** Procesos lentos (smoke, builds, renders) en
   BACKGROUND (`nohup ... &`), trabajo de otra tarea entremetido, poll cada
   5-15 s. Nada de esperar sentado.
2. **Un build solo confirma, no explora.** Nada de dos builds para separar
   hipótesis.
3. **Commit + push cada ≤ 20 min** (WIP vale; mejor un WIP subido que trabajo
   perdido). **Commits en español.**
4. Verificación por commit: `RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`
   sin warnings + smoke 25 s exit 124 + tests lógicos TODO OK + barridos
   `tools/uisnap_*` si tocaste UI. El sandbox NO tiene GL de escritorio: los
   colores/efectos reales solo se ven en la máquina del admin — entrega
   capturas + candidato + métricas, no asumas el render final.
5. Rama: `vibe/alfa-1207b` desde main. **No toques archivos de BRAVO**
   (world.c, japon.c, track*, route.c, decor.c, camera.c, car.c, model.c,
   model_vd.c, tools/mundo_japon/*). Si necesitas un gancho ahí, expón la
   petición como función en TU cabecera y anótala en la entrega.
6. El motor de audio `audio_sys.c` **INTOCABLE** (veredicto del admin
   2026-12-06: motor APROBADO). Todo el trabajo musical es contenido +
   selección UI, nunca el bus.

## 2. Instala tu entorno y verifica ANTES de empezar

```sh
git clone --depth 1 https://github.com/raysan5/raylib
cd raylib/src && make PLATFORM=PLATFORM_DESKTOP
cd .. && git clone https://github.com/Ansmoun/1th-finishline
cd 1th-finishline && git checkout -b vibe/alfa-1207b origin/main
RAYLIB_BASE=<ruta-raylib> RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh
bash tools/build_harnesses.sh
```

Sin build.sh sin warnings + smoke 25 s exit 124 + tests TODO OK **NO empiezas**.

## 3. RUTA FINAL ALFA (estrictamente serial, solo archivos tuyos)

| Paso | Tarea | Criterio de aceptación |
|---|---|---|
| A1 | **Las 3 piezas de Bach DENTRO del juego** (orden del admin: "pon las 3 mientras tanto"): selector de música en OPCIONES con Original / Minuet / Tocata / Badinerie / Rotación por carrera; persistente en save; menú y carrera pueden llevar piezas distintas. Copiar los wav de `assets/audio/candidatos/` a `assets/audio/` con nombres definitivos | elegir pieza en OPCIONES suena en la siguiente carrera y sobrevive reinicio; test lógico del save; motor audio_sys intacto |
| A2 | **Catálogo musical nuevo por géneros** (orden del admin): 6+ arreglos — **eurobeat, j-rave, phonk, funk, house, rally house** — sobre melodías de LIBRE USO (dominio público: Bach, Vivaldi, Satie, Joplin, Grieg, Mozart, Beethoven; transcripción manual a arrays en el script). Ampliar `tools/gen_music.py` con timbres por género (phonk: cowbell + bajo grave distorsionado; house/rally house: kick 4x4 + hats + bajo offbeat; funk: síncopa de bajo; eurobeat: arpegios + solo). Entregar en `assets/audio/candidatos/` + `docs/PROPUESTA-A4-CATALOGO-MUSICAL.md` con BPM/pico/RMS/costura por pieza | ≥6 candidatos generados, costura <0.001, doc comparativa; **NO sustituir race_loop sin veredicto** (A1 ya puso las 3 de Bach) |
| A3 | A7 catálogo de coches ordenado (issue #8): reorden en sitio coherente (por clase/potencia), names/paths consistentes, sin tocar física | selector muestra el orden nuevo; tests OK |
| A4 | **Rines procedurales propios 2-3 estilos** con `ModelRimMake` (existe) + pestaña RINES del garage consumiéndolos | 2-3 sets visibles y montables desde el garage, persistencia OK |
| A5 | **SFX de juego**: derrape, viento, choques, lluvia (procedural con tu propio generador, NO audio_sys); hooks `JaponRainLevel`/`JaponRegionAt`/`JaponRegionName` de BRAVO ya existen para mezclar | SFX audibles en carrera con eventos discretos; volumen en OPCIONES; sin tocar audio_sys |
| A6 | #14 VRM en carrera (restante): presupuesto de draw calls/texturas de personajes 3D en carrera (rivales/narrador), nº simultáneo configurable, métricas antes/después | `vrm_metrics` + capturas; sin traba medible con 2-3 personajes simultáneos |
| A7 | Solape resultados↔drift (hud.c:350): ocultar el panel de resultados mientras dura el derrape activo (decisión reversible; documentar en la entrega) | capturas de las 3 resoluciones sin solape |
| A8 | B7 historia (lado sistemas, sin guion creativo): escenas del motor de diálogos para tutoriales de sistemas (garage, tuning, liga) | capitulos_test OK; escenas reproduciéndose |
| A9+ | Si queda tiempo (auto-objetivos): U2 fusionar HUDs restantes, pulido menús con barridos uisnap, A2 ambientación sonora de menú, mejoras del garage | cada uno con test/captura |

## 4. Si te bloqueas

No paras: pasa a la siguiente tarea y anota el bloqueo con file:line en la
entrega. Un bloqueo de "necesito veredicto" se resuelve dejando candidato +
capturas + métricas documentados y sigues adelante.

## 5. Cierre (a las 7 h 30 min, estés donde estés)

Commit + push de lo estable y escribe `ia-read/ENTREGA-ALFA-2026-12-08b.md`:
tareas hechas, medias (file:line), PROPUESTAS pendientes de veredicto,
decisiones sin veredicto, objetivos auto-asignados, y la primera tarea
recomendada de la sesión siguiente. Nada sin commitear.
