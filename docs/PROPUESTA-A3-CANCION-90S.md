# PROPUESTA A3-B (asignación admin) — Canción eurobeat de 1:30 para bucle

**Estado: PROPUESTA pendiente de veredicto del admin.** Continúa a
`docs/PROPUESTA-A3-MOTOR-AUDIO.md` (el PoC de 12.8 s que sirvió para validar
el motor). No toca `audio_sys.c`, `main.c` ni los loops actuales.

## 1. El encargo

"Estudia un poco de teoría musical y haz una canción de 1:30 minutos
pensada para reproducirse en bucle." — admin, tras escuchar el PoC
(veredicto verbal: "no se escucha mal aunque fue muy corta").

## 2. Decisiones de teoría musical (y por qué)

| Decisión | Justificación |
|---|---|
| **160 BPM** | 60 compases × 1.5 s = **90.000 s exactos**. Es EL requisito del bucle: con 150 BPM, 90 s no son compases enteros (56.25) y el loop quedaría cortado. 160 BPM es además tempo eurobeat legítimo (rango 150-160). |
| **Si menor natural** (Bm: B-D-F#) | Tonalidad del tema semilla (Grieg) transpuesto y registro cómodo para el piano VSCO. |
| **Progresión i-VI-III-VII** (Bm-G-D-A) | La progresión mayor-menor clásica del eurobeat/J-pop; cada acorde 2 compases, periodo de 8. |
| **Periodo de 8 compases: antecedente + consecuente + cadencia** | Frase A = tema (2c) + respuesta secuenciada un tono abajo sobre VI (2c) + repetición (2c) + cadencia ascendente a la tónica (2c). Forma de pregunta-respuesta real, no loop de 2 compases pegado. |
| **Estructura de 7 secciones (60c)** | Intro 4 / A 8 / A' 8 / Puente 8 / Pausa 8 / Build 4 / Estrofa 16 / Cierre 4. Arco dinámico clásico: sube, respira (pausa), explota (drop), se despide. |
| **Puente en VI-III-VII-i y pausa en iv-i-VI-VII** | El puente empieza "lejos" (sol mayor) para generar ida; la pausa usa el iv (Em) que oscurece antes del drop — truco estándar de tensión. |
| **Cierre en V (F#) abierto** | El último compás deja el dominante sin resolver + pickup F#-A-C#-E que envuelve al compás 1: el loop **tira musicalmente** hacia su propio principio en vez de "chocar" contra él. |
| **Estrofa con tema +12 y armonía a cuartas** | Climax por registro (duplicar octava arriba) + voz de acompañamiento; la armonía solo en frases que la mantienen en tonalidad (limitación documentada abajo). |
| **Humanización ±8 ms / ±15%** | Solo en la melodía de piano (interpretación); la rejilla de batería/bajo/arpegio queda mecánica (estética del género). Determinista (semilla fija). |
| **Sidechain simulado** | Dip exponencial (depth 0.5, tau 120 ms) tras cada kick sobre arpegio/pad/bajo: el "pumping" que define el género y que la mezcla estática del enfoque anterior no podía dar. |

## 3. Verificación numérica (medida, no prometida)

Master `loop90_eurobeat_44k.wav` (44.1k estéreo) y `loop90_eurobeat_game.wav`
(22050 Hz mono 16-bit, formato del juego). Ambos: **90.000 s exactos**.

| Sección | RMS | Centroide | Lectura |
|---|---|---|---|
| intro | 0.070 | 3193 Hz | hats+arpegio, agudos arriba, energía baja |
| A | 0.133 | 1613 Hz | entra tema+batería |
| A' | 0.135 | 1588 Hz | +pads, mismo cuerpo |
| puente | 0.141 | 1850 Hz | sube |
| **pausa** | **0.055** | **340 Hz** | breakdown real: filtrada y grave |
| build | 0.124 | 1479 Hz | riser + redoble |
| **drop** | **0.152** | 1538 Hz | clímax |
| cierre | 0.102 | 953 Hz | despedida hacia el loop |

- Costura de bucle: **0.000000** (render ×3 para colas de reverb envueltas +
  micro-fade de 3 ms en la frontera; el ataque del kick del downbeat queda
  intacto a 6 ms).
- Pico 0.89 / RMS global 0.121 — mezcla con dinámica real (crest factor
  sano), no normalización a tope.

## 4. Cómo escucharlo (2 minutos)

Los WAV están en el repo (rama `vibe/bravo-1207b`):
`docs/verificacion/musica/loop90_eurobeat_44k.wav` — escuchar el 44k estéreo;
el `game` es la versión ya degradada al formato del stream del juego.
GitHub no reproduce WAV: botón "Download raw file".

## 5. Limitaciones conocidas (honestas)

1. **Armonía a cuartas fijas**: al transponer la voz de acompañamiento a
   intervalo constante, la frase-respuesta produce un Fa natural puntual
   (suena a G11, pasable pero no diatónico). Refinamiento: armonización
   consciente de la escala (tercera diatónica según el grado).
2. **Batería sintética**: kick/hat/clap por síntesis, correctos pero sin el
   peso de kits muestreados. Refinamiento: kit CC0 vía git.
3. **Un solo timbre melódico** (piano upright VSCO): la variación de
   secciones se logra por registro/dinámica/acompañamiento, no por timbres
   nuevos. Refinamiento: cuerdas/metal de la misma VSCO para pads largos.
4. Los samples VSCO (5.2 GB) no van en el repo; el generador los consume
   por `VSCO_DIR` (clon de `sgossner/VSCO-2-CE`).

## 6. Uso

```sh
pip3 install numpy scipy soundfile pyo
git clone --depth 1 https://github.com/sgossner/VSCO-2-CE /tmp/VSCO-2-CE
VSCO_DIR=/tmp/VSCO-2-CE python3 tools/gen_music_loop90.py
```

Regeneración determinista (semilla fija): mismo WAV bit a bit.

## 7. Veredicto pedido al admin

1. ¿Aprobar esta pieza como base del catálogo (con los refinamientos de §5)?
2. ¿Quieres variantes por género (menu/phonk/house) con esta misma cadena?
3. Integración al selector de OPCIONES: toca `main.c` (de ALFA o con
   permiso explícito).
