# ORDEN ALFA — 2026-12-09 (audio, UI arcade 2000s, personalización y eventos)

Lee primero: `ia-read/Only-Coordinator.md` (reglas transversales),
`ia-read/REGLA-REFERENCIAS-PRODUCTOS-TERMINADOS.md` y
`ia-read/FEEDBACK-ADMIN-2026-12-08.md` (quejas del admin + veredictos).
Los criterios de aceptación salen de ahí. La rama física/mundo es de
BRAVO: no toques `japon.c`, `car.c`, `decor.c` ni similares.

## Sesión
7 horas 30 minutos de trabajo efectivo. La única condición de parada es
el reloj; si te quedas sin objetivos, auto-impónlos coherentes con el
FEEDBACK y SIGUE. Commit + push cada 20 min máximo, commits en español,
push a `main`.

## Entorno y verificación previa
1. Actualiza tu clon de `Ansmoun/1th-finishline` (`main`).
2. Compila raylib si no la tienes (`git clone --depth 1
   https://github.com/raysan5/raylib && cd raylib/src && make
   PLATFORM=PLATFORM_DESKTOP`).
3. `RAYLIB_BASE=<ruta> RAYLIB_PLATFORM=PLATFORM_MEMORY bash build.sh`
   sin warnings + smoke 25 s (exit 124) + batería de tests verde
   (lista en `.github/workflows/ci.yml`). Sin verde NO empiezas.
4. `bash tools/build_harnesses.sh && bash tools/build_tools.sh`.

## Contexto importante: acceso a OpenGameArt
El admin AUTORIZÓ OpenGameArt (CC0 preferido, CC-BY con atribución).
En el sandbox `curl` está bloqueado; usa Python `urllib` con User-Agent
de navegador (verificado: buscar → página del asset → verificar
licencia → bajar de `sites/default/files/`). Prueba ya hecha: pack
"NES Shooter Music" de SketchyLogic (CC0) bajado y validado.

## Orden operativa (prioridad estricta)

### 1. Catálogo musical nuevo desde OpenGameArt
La música actual fue rechazada dos veces por el admin ("horrible").
- Buscar y bajar 4-6 candidatos OGA (CC0 o CC-BY documentado) con
  estética eurobeat/touge nocturna (referencias: bandas sonoras de
  Initial D, Tokyo Xtreme Racer, Wangan Midnight — el patrón, no los
  assets).
- Adaptar: 90-120 s, LOOP perfecto (cola/inicio sin click, escuchar el
  empalme), conversión WAV de juego (22050 Hz mono 16-bit, como las
  piezas actuales) + OGG de verificación.
- Integración SOLO por las rutas existentes (`kMusicPieceFiles` en
  `main.c` es tuyo; `music_audit` valida 11 piezas + LICENSES.md).
- Criterio de aceptación: `music_audit` 11/11 OK, loops con empalme
  limpio (test numérico de continuidad RMS/waveform en la costura),
  licencias completas en `assets/audio/LICENSES.md` y
  `assets/data/creditos.txt` (CI verde).
- Deja los candidatos con sus fuentes/licencias en
  `docs/verificacion/musica/` (OGG, no WAV grandes).

### 2. Rediseño visual arcade 2000s (menús, logo, fuente)
El admin eligió estética **arcade años 2000** (era Initial-D dorada):
bordes duros, gradientes, itálicas agresivas. Y pidió teoría de diseño
grafico, no complejidad.
- Referencias obligatorias: capturas de UI real de Initial D Arcade
  Stage, Tokyo Xtreme Racer, Wangan Midnight (gameuidb.com /
  videogameinterfaces.com) + una fuente abierta condensada itálica
  (CC0/ OFL, p. ej. de Google Fonts con licencia verificada).
- Logo nuevo (texto + tratamiento, sin arte robado), paleta 2 acentos,
  jerarquía tipográfica definida en un mini style-guide
  (`docs/PROPUESTA-UI-ARCADE2000.md` con muestras).
- Implementa lo que esté en TUS archivos (`menu.c`, fondos, fuentes
  cargadas); si algo requiere tocar territorio BRAVO, expón API en
  `include/` o documenta el patch sugerido en la ENTREGA.
- Criterio: capturas antes/después analizadas + style-guide con reglas
  (tamaños, pesos, colores hex) que las próximas pantallas respeten.

### 3. Cluster estilo LFA + selector (D3)
- Cluster digital tipo Lexus LFA: tacómetro circular central, velocidad
  grande, marchas con shift-light, renderizado a textura (renderizable
  a cualquier resolución).
- Selector de cluster en opciones (mínimo 2: LFA-digital y analógico
  clásico), persistido en save.
- Criterio: legible a 1080p en 1 captura (verificar con análisis de
  imagen dentro del límite), sin superposiciones con el resto del HUD,
  opción persistida (test de save).

### 4. Personalización (B1-B4 del FEEDBACK)
- **Pintura por material** (B1): hoy `ApplyTint` (`model.c:390`) tiñe
  TODO material con textura albedo (incluye cartelería, líneas, luces,
  ruedas). Cambiar a etiquetado por material (convención de nombres en
  el GLB o heurística documentada): SOLO carrocería. Luces/vidrio/
  decals/llantas intocables. Criterio: 2 coches de prueba donde el
  color cambie y las líneas de contorno NO.
- **Vinilos** (B2): el jugador no ve su vinilo. Reproducir la ruta
  garage → carrera, arreglar el bake/restore, y aplicar por defecto el
  vinilo guardado en el lateral visible. Criterio: vinilo del jugador
  visible en garage Y en carrera (capturas A/B).
- **Rines** (B3): la selección no cambia el rin efectivo. Arreglar la
  ruta UI → `tuning` → bake. Criterio: cambiar de rin se ve en el
  coche en garage y en carrera.
- **Alerones** (B4): reemplazar placeholders por 3-4 diseños serios
  (ducktail, GT wing, lip) anclados por carrocería (medir anclaje del
  GLB como ya se hace con ruedas). Criterio: sin flotar ni atravesar
  la carrocería en los 14 coches (chequeo numérico de anclaje).

### 5. Tutorial e indicador de drift (D1-D2)
- **Tutorial reaparece**: el flag se persiste (`tutorial.c:69`) pero se
  ignora en alguna ruta. Reproducir, arreglar. Criterio: 2 sesiones
  seguidas, segunda sin tutorial (test de save).
- **Indicador de drift** (`hud.c:282+`): más pequeño, sin superponer,
  integrado cerca del cluster. Criterio: captura A/B analizada.

### 6. Eventos + carrera rápida (F1-F2)
- **Sistema de eventos** (NO historia): plantilla (modo + trazada +
  hora + clima + tráfico + rivales + requisitos + recompensa)
  instanciable, tablón/lista. Existe esqueleto (`eventos.c`,
  `include/eventos.h:54`): completarlo.
- **Catálogo de modos** (veredicto del admin): Circuito, Sprint,
  Contrarreloj, Checkpoint de velocidad, SP-VS (duelos tipo Canyon),
  Drift.
- **Carrera rápida**: pantalla de setup que componga modo + trazada +
  coche + clima/hora + tráfico + rival (la API de hora/clima la aporta
  BRAVO en `include/`; consúmela sin tocar `japon.c`).
- Referencias: cómo presentan eventos y carrera rápida Ridge Racer /
  Forza Horizon / Initial D. Documentar patrón.
- Criterio: desde menú, crear y jugar una carrera rápida completa de
  cada modo básico (Sprint, Contrarreloj, Drift) sin crash, smoke 25 s
  OK tras cada integración.

## Reglas sagradas
NO tocar: `japon.c`, `track*.c`, `decor.c`, `pois.c`, `route.c`,
`car.c`, `rival*.c`, `camera.c` (territorio BRAVO). `model.c` y
`tuning.c`/`parts.c` son de BRAVO: para la pintura por material y los
alerones coordina vía include/API o deja patch sugerido en la ENTREGA
sin editarlos directo si BRAVO está activo; si no lo está, puedes
tocarlos con commit separado y claro.

## Análisis de imagen
Máximo 20 llamadas por respuesta; resto numérico (numpy/PIL) o harness.

## Cierre
Escribe `ia-read/ENTREGA-ALFA-2026-12-09.md` (hitos, criterios con
evidencia, HEAD final, licencias nuevas añadidas) y TODO pusheado.
