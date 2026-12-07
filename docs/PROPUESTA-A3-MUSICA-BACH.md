# PROPUESTA A3 (#18) — Pieza de carrera recomuesta con Bach

Estado: **PROPUESTA pendiente de veredicto del admin** (no se ha tocado el
juego: `menu_loop.wav` y `race_loop.wav` siguen igual hasta que decidas).

## Origen y licencia

- Melodías: **J.S. Bach (m. 1750, dominio público)** — transcripción manual
  de partituras PD. NUNCA se samplean grabaciones ajenas.
- Arreglo, síntesis y producción: **obra propia** (CC0, como el resto de
  `assets/audio/`), generada 100% por código: `tools/gen_music_bach.py`.
- Motor de música (`audio_sys.c`) **INTOCADO**, como mandó el veredicto
  dividido de 2026-12-06 (motor APROBADO, pieza rechazada).

## Los 3 candidatos (`assets/audio/candidatos/`)

| Archivo | Obra de Bach | Arreglo | BPM | Loop | Pico | RMS | Costura |
|---|---|---|---|---|---|---|---|
| `race_bach1_minuet.wav` | Minuet en Sol, BWV Anh. 114 | eurobeat (bajo offbeat, kick 4x4, arpegios) | 156 | 30.8 s | 0.85 | 0.143 | 0.00004 |
| `race_bach2_toccata.wav` | Tocata y fuga BWV 565 (apertura) | j-rave (más seco, semicorcheas, 2 frases) | 158 | 24.3 s | 0.85 | 0.147 | 0.00028 |
| `race_bach3_badinerie.wav` | Badinerie, BWV 1067 | eurobeat (melodía + eco de octava) | 152 | 31.6 s | 0.85 | 0.141 | 0.00032 |

Notas técnicas:

- Todos normalizados a pico 0.85, con headroom para los fundidos del bus.
- **Costura de loop perfecta por construcción**: el render envuelve los
  eventos con módulo al inicio del buffer (los 3 candidatos miden costura
  < 0.0004). El clic de vuelta que arregló a medias el crossfade de
  `audio_sys.c` desaparece de raíz.
- Mono 22050 Hz 16-bit, igual que los loops actuales (presupuesto Celeron).

## Cómo oírlos (2 minutos)

```sh
cp assets/audio/candidatos/race_bach1_minuet.wav assets/audio/race_loop.wav
./build/1th-finishline   # cualquier carrera suena con el candidato
```

(repetir con bach2/bach3; `git checkout assets/audio/race_loop.wav` para volver).

## Transcripción

Las melodías están transcritas a mano en `tools/gen_music_bach.py`
(MINUET/TOCCATA/BADINERIE, arrays de semitonos). La silueta melódica se
conserva; el Minuet (compás 3/4) está reasentado en la rejilla de
semicorcheas 4/4 del eurobeat. Si al oírlo la Badinerie o la Tocata tienen
alguna nota desviada respecto a la partitura, se corrige en el array y se
regenera en segundos (`python3 tools/gen_music_bach.py`).

## Opciones de veredicto

1. **Elegir un candidato** → lo copio a `race_loop.wav` y lo dejo como pieza.
2. **Elegir uno con retoques** (timbre, tempo, mezcla) → se parametriza el
   script y se regenera.
3. **Ninguno convence** → los candidatos quedan en la carpeta sin tocar el
   juego y la pieza actual sigue en main.

## Recomendación del agente

Sin oído en sandbox (solo métricas), el candidato con mejor perfil técnico
es **bach2_toccata** (loop más corto = menos RAM de stream, arreglo más
seco que pega con touge nocturno) y el más "eurobeat clásico" es
**bach1_minuet**. Decisión final: del admin.
