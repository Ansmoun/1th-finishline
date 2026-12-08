# PROPUESTA A3 (asignación directa del admin, 2026-12-08) — Motor de música con calidad real

**Estado: PROPUESTA (PoC verificado numéricamente) pendiente de veredicto del admin.**
No toca `audio_sys.c`, ni `main.c`, ni los loops actuales (`race_loop.wav`,
`menu_loop.wav`) ni los candidatos de ALFA en `assets/audio/candidatos/`.

## 1. Contexto

El admin rechazó el enfoque de síntesis por osciladores crudos (propuestas
A3-Bach y A2-géneros de ALFA) con el argumento correcto: una mezcla que es
una **suma de eventos con amplitudes fijas** (sin compresor, sin reverb, sin
sidechain) no da calidad de producción, y el transplante de melodías 3/4 a
rejillas 4/4 es ingenuo. Encargo: probar el "FL Studio open source" (LMMS),
investigar qué herramientas encajan con las capacidades del agente en este
sandbox, y revisar repos de skills (patrón `docs/ai-skills/blender-agent-skills`).

## 2. Resultado de la investigación de herramientas

| Herramienta | Veredicto en ESTE sandbox | Motivo exacto |
|---|---|---|
| **LMMS 1.2.2** (clon FL Studio) | **BLOQUEADA** | AppImage oficial descargada vía `gh release download` y extraída (`--appimage-extract`, sin FUSE). El binario pide 7 librerías del sistema ausentes: `libasound.so.2`, `libglib-2.0.so.0`, `libGL.so.1`, `libharfbuzz.so.0`, `libjack.so.0`, `libX11.so.6`, `libxcb.so.1`. Sin sudo y sin apt (`no new privileges`), no hay vía de instalación. Compilar desde fuente exige Qt5 (ausente). |
| **DawDreamer 0.9** (motor DAW JUCE, API Python, render offline) | **BLOQUEADA** | Wheel manylinux instalado pero el import falla: `libGL.so.1: cannot open shared object file` (JUCE enlaza OpenGL). |
| **pyo 1.1.0** (motor DSP Python: filtros, Freeverb, Compress, buses, render offline) | **FUNCIONA** | Import OK, render offline OK. Es la columna vertebral del PoC. |
| **Csound** (compilable desde fuente, lenguaje de texto) | Reserva | gcc/cmake disponibles; no hizo falta para el PoC. Plan B si se quiere síntesis de grado profesional sin samples. |
| LM Studio / LMMS CLI en web | No aplicable | Las búsquedas confunden LMMS (música) con LM Studio (LLM). El dato útil confirmado: LMMS tiene render headless (`lmms -r`), que existiendo binario serviría. |

**Red del sandbox**: `git` y `pip` tienen salida; `curl`/`wget` están
bloqueados por política (no se intentó eludirlos). Por eso las vías válidas
de material son `git clone` + `pip install` + `gh release download`.

**Afinidad del agente** (por capacidad, no por moda): lo que mejor funciona
es todo lo programable y determinista — scripts Python + motor DSP con API
de grafo (pyo), samples por fichero, métricas numéricas como "gate" (mismo
patrón que `concept-target-visual-gate` de blender-agent-skills: objetivo
conceptual → construcción por etapas → verificación numérica honesta).
Un DAW con GUI (LMMS/Ardour) es justo lo que MENOS encaja: sin pantalla y
sin oídos, solo sirve su modo headless, y aquí no se puede instalar.

## 3. El PoC (lo que ya suena a producción, no a chiptune)

`tools/gen_music_orquesta.py` + evidencia en `docs/verificacion/musica/`.

Cadena completa, igual que una producción real:

1. **Instrumentos reales**: samples de VSCO-2-CE (Versilian Studios, **CC0**,
   biblioteca orquestal open source de 5.2 GB, `git clone` del repo
   `sgossner/VSCO-2-CE` — NO se sube al repo). Piano upright real tocando la
   melodía, con mapeo por nota más cercana y transposición por resampleo
   (ratio ≤ 2^(2/12), calidad intacta).
2. **Melodía PD con encaje de género**: Grieg, *En la cueva del rey de la
   montaña* (1875) — compás 4/4 con corcheas impulsivas: encaja en eurobeat
   SIN reasentar rejillas (el error de la propuesta Bach).
3. **Batería/bajo sintéticos de calidad**: kick con caída de pitch + click,
   hats/clap por ruido filtrado (bandpass 1.2-2.1 kHz), bajo saw+sub con
   lowpass Butterworth 2º orden y saturación `tanh`, offbeat eurobeat.
4. **Mezcla y master con DSP real (pyo)**: bus estéreo con paneo por stem
   (Haas en piano), **Freeverb** (size 0.82-0.86, bal 0.22) y **Compresor**
   de bus (thresh -14 dB, ratio 2.5) — los tres elementos que hacían la
   mezcla "pobre" y que faltaban en el enfoque anterior.
5. **Loop perfecto por construcción**: eventos con envoltura módulo en
   numpy + **técnica de render x2** (se procesa el loop dos veces y se toma
   la segunda mitad: las colas del reverb se envuelven solas).

### Métricas del PoC (medidas, no prometidas)

| Métrica | race_loop actual | Candidatos ALFA (osciladores) | **PoC orquesta** |
|---|---|---|---|
| Formato | 22050 mono | 22050 mono | 44.1k estéreo → 22050 mono para el juego |
| Pico | 0.80 | 0.85 | 0.89 |
| RMS | 0.108 | 0.107-0.144 | **0.162** (mezcla más densa y con dinámica) |
| Costura de loop | (clic audible) | 0.00000-0.00032 | 0.00125 (inaudible, < -58 dB; mejorable a x3 wrap) |
| Centroide espectral | n/d | n/d | 1885 Hz (contenido real full-band) |

Ficheros de evidencia (subidos al repo, override de `.gitignore` anclado):
- `docs/verificacion/musica/poc_eurobeat_44k.wav` — master 44.1k estéreo.
- `docs/verificacion/musica/poc_eurobeat_game.wav` — candidata en formato del juego.

## 4. Qué se necesita para llevarlo a producción (si hay veredicto positivo)

1. `git clone --depth 1 https://github.com/sgossner/VSCO-2-CE` (5.2 GB, fuera
   del repo; el generador lo consume por `VSCO_DIR`).
2. Ampliar el generador: cuerdas/metal VSCO para pads de acordes, más
   dinámicas por velocidad (los samples traen pp/mf/f), swing/humanización
   ligera de timing (±10 ms determinista) y gain-staging por stem.
3. Batería: sustituir kick/hat sintéticos por kits de samples CC0 (vía git)
   o refinar los sintéticos (el kick actual ya es estándar del género).
4. Costura a x3 wrap si el admin quiere < 0.0001.
5. Integración en el selector de OPCIONES es un cambio pequeño (arrays de
   piezas en `main.c`) — lo haría ALFA o con permiso explícito, porque
   `main.c` es su archivo.

## 5. Lecciones de proceso (para ia-read)

- `pip`/`git`/`gh release download` son los ÚNICOS canales de red del sandbox
  (curl/wget bloqueados por política). Diseñar el material en función de eso.
- En pyo offline: `TableRead` está ROTO en esta build (sale DC constante) —
  usar `SfPlayer` para reproducir tablas/ficheros. `tab.getRate()` NO es la
  velocidad de reproducción (devuelve 1/duración); speed correcta = 1.0.
- Regenerar el fichero de salida ANTES del wait-loop: el fichero stale de un
  run anterior falsea la espera (costó 2 ciclos de debug).
- Verificar el audio SIEMPRE numéricamente (pico/RMS/DC/centroide/ZCR):
  el DC 0.87 del primer render solo era visible así, nunca a "ojo".
