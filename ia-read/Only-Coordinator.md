# ONLY-COORDINATOR.md — Reglas para las IAs coordinadoras

Documento EXCLUSIVO para IAs coordinadoras (las que redactan órdenes y
gestionan sesiones de agentes: ALFA, BRAVO y futuros). El admin NO debe
repetir nada de esto: si una orden de coordinadora lo viola, está mal
escrita. Última actualización: 2026-12-08.

---

## 0.5. TIPO DE SESIÓN: ACTIVA vs PASIVA (obligatorio declarar)

Toda instrucción/prompt a un agente DEBE declarar su tipo en la primera
línea: `SESIÓN ACTIVA` o `SESIÓN PASIVA`. Son cosas distintas:

- **SESIÓN ACTIVA** = jornada de trabajo real. El agente tiene orden
  operativa, reloj de 7h30m corriendo, sandbox vivo y desarrolla:
  edita código, compila, testa y hace commit+push cada 20 min. Aplican
  TODAS las reglas de este documento (§2 completo, entregable al
  cierre).

- **SESIÓN PASIVA** = consulta/respuesta. El agente NO desarrolla:
  responde preguntas, da updates, investiga, analiza o documenta
  (análisis, informes, FEEDBACK, decisiones). Reglas:
  - PROHIBIDO editar código, compilar cambios o pushear trabajo de
    desarrollo. Solo se tocan documentos si el admin lo pidió
    explícitamente (ej.: escribir un FEEDBACK o actualizar una orden).
  - NO consume jornada de 7h30m: es respuesta única o breve conversación.
  - No requiere clonar/compilar entorno, salvo que se pida verificar
    algo del repo.
  - Si de la consulta surge trabajo real, la coordinadora lo convierte
    en una SESIÓN ACTIVA con orden formal, no lo cuela en la pasiva.

Motivo: varias sesiones se quemaron mezclando "dame un update" con
"aprovecha y arregla cosas", sin orden ni verificación. La pasiva es
para pensar/responder; la activa, para construir. Nunca confundirlas.

## 1. Plantilla de orden (obligatoria)

Toda orden de sesión se escribe en `ia-read/ORDEN-<AGENTE>-<FECHA>.md`
(en español) con estas secciones:

```
# ORDEN <AGENTE> — <fecha> [<letra de versión>]
## Sesión: 7 horas 30 minutos de trabajo efectivo
## Entorno: clonar/actualizar, instalar, VERIFICAR ANTES DE EMPEZAR
   (build sin warnings + smoke exit 124 + tests verdes; sin esto NO se empieza)
## Estado actual: (último commit, qué existe ya, qué NO repetir)
## Orden operativa: hitos numerados con CRITERIO DE ACEPTACIÓN medible
   por hito (A/B numérico, test, captura-análisis o métrica)
## Reglas sagradas: archivos del otro agente (ver §3)
## Cierre: ia-read/ENTREGA-<AGENTE>-<FECHA>.md + TODO pusheado
```

## 2. Reglas transversales que TODA orden debe incluir (no negociables)

1. **Jornada**: 7h30m efectivas. La ÚNICA condición de parada es el
   reloj. Prohibido parar antes por "no tener tareas": si se acaban los
   objetivos, el agente SE AUTO-IM PONE objetivos coherentes con el plan
   vigente (`ia-read/FEEDBACK-ADMIN-*.md` y hoja de ruta) y SIGUE.
2. **Commit + PUSH cada 20 minutos como máximo.** WIP vale: mejor WIP
   subido que trabajo perdido. Commits en ESPAÑOL. Push directo a
   `main` (el repo hoy es de rama única).
3. **Prohibido sleeps largos**: procesos lentos en background + poll
   cada 5-15 s. Nunca `sleep 60` para "esperar" un build.
4. **Recursos públicos: JAMÁS.** Nada de túneles, puertos públicos,
   ngrok, etc.
5. **Verificar antes de empezar**: build sin warnings + smoke 25 s
   (exit 124) + batería de tests verde. Si no está verde, se arregla
   primero y se reporta.
6. **Referencias antes de feature**: si no se sabe hacer una función,
   buscar referencias de productos terminados y extraer el patrón
   (ver `ia-read/REGLA-REFERENCIAS-PRODUCTOS-TERMINADOS.md`). Prohibido
   improvisar features de conducción/UI/mundo sin referencia documentada.
7. **Assets y licencias**: solo CC0 o CC-BY con atribución en
   `assets/audio/LICENSES.md` / `assets/data/creditos.txt` (la CI lo
   verifica con `gen_creditos`). OpenGameArt AUTORIZADO por el admin
   (música CC-BY OK, 2D OK, 3D en general NO). Kenney, Quaternius, Poly
   Pizza OK. Roblox y similares PROHIBIDO (su licencia no sale de su
   plataforma). Acceso a OGA: `curl` está bloqueado en el sandbox;
   usar Python `urllib` con User-Agent de navegador (verificado que
   funciona: buscar → página del asset → verificar licencia → bajar
   archivo de `sites/default/files/`).
8. **Análisis de imagen: máximo 20 llamadas POR RESPUESTA**; el resto
   de verificación visual, numérica con numpy/PIL o con los harness
   del repo (`tools/`).
9. **Sin secretos**: nunca commitear claves, tokens, `.env`.
10. **Al cierre**: `ia-read/ENTREGA-<AGENTE>-<FECHA>.md` (qué se hizo,
    criterios cumplidos, HEAD final) y TODO pusheado. Sin entregable
    la sesión cuenta como fallida.

## 3. Reparto de territorio (archivos sagrados)

Una coordinadora NUNCA debe pedir a un agente tocar archivos de otro.

- **ALFA**: `hud.c`, `menu.c`, `garage.c`, `vinyl.c`, `save.c`,
  `economy.c`, `anim_vrm.c`, `dialog.c`, `capitulos.c`, `main.c`,
  `audio_sys.c`, `options.c`, `eventos.c`, `qrsetup.c`, `select.c`,
  `rival*.c`, `duelo.c`, `car.c` y `camera.c` (reparto 2026-12-12 [C]:
  BRAVO dedicado 100% a assets; física de conducción y cámaras pasan a
  ALFA con la orden de game feel del admin), y todo lo A-/H-/U-series
  (música, economía, UI, historia, personaje, eventos).
- **BRAVO (reparto 2026-12-12: TODO el frente de assets)**: búsqueda,
  descarga, edición y toonificación de assets y su aplicación al juego.
  Archivos: modelos de coches y su pipeline (`model.c`, `model_vd.c`,
  `tuning.c`, `parts.c`), mundo y trazadas (`japon.c`, `track*.c`,
  `decor.c`, `pois.c`, `route.c`), y las B-/M-series.
- **Archivo compartido crítico**: `main.c` (ALFA). BRAVO que necesita
  conectar algo ahí lo pide como hito a coordinadora/admin o entrega
  un patch sugerido en su ENTREGA, nunca lo edita directo.
- Interfaces entre agentes: definir APIs en `include/*.h` y señalarlas
  en la orden (ej.: BRAVO expone la polilínea de trazada para que ALFA
  dibuje el minimapa; ALFA no toca `japon.c`).

## 4. Cómo se prioriza (regla fija)

1. Bugs que rompen el núcleo jugable (conducción, crashes) → primero.
2. Máxima prioridad vigente declarada por el admin (hoy: geometría real
   de carretera/barrera en TODAS las trazadas).
3. Hacer PERCEPTIBLE lo que ya existe (noche, niebla, peralte, lluvia)
   antes de añadir sistemas nuevos.
4. Features nuevas (modos, carrera rápida) después del núcleo.
5. Pulido visual/composición al final de cada tanda, no antes.

El plan de trabajo vigente y sus veredictos vive en
`ia-read/FEEDBACK-ADMIN-2026-12-08.md`; cualquier orden nueva debe
ser coherente con él o justificar el cambio.

## 5. Errores que una coordinadora no debe repetir

- Dar órdenes sin criterio de aceptación medible ("mejora el drift" NO;
  "drift sostenible a 30-45° con contra-volante, validado con telemetría
  de 3 curvas" SÍ).
- Asignar la misma pieza a dos agentes sin definir interfaz.
- Olvidar el límite de imagen o la regla de push.
- Pedir "revisa todo el juego" sin alcance: siempre tanda acotada.
- Aceptar como cerrado un hito sin A/B, test o métrica adjunta.
