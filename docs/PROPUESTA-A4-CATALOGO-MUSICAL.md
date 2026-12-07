# PROPUESTA A2 (orden 2026-12-07b) — Catálogo musical nuevo por géneros

**Estado: PROPUESTA pendiente de veredicto del admin.** NO sustituyen
`race_loop.wav` ni `menu_loop.wav` sin veredicto (A1 ya integró las 3 piezas
de Bach como piezas seleccionables en OPCIONES).

Generador: `tools/gen_music_generos.py` (síntesis por código, mono 22050 Hz
16-bit, loops perfectos con envoltura módulo: sin costuras ni clics).
Candidatos en `assets/audio/candidatos/`.

## Principio legal

Melodías de **libre uso** (compositores muertos hace más de 70 años,
partituras de dominio público), transcritas manualmente a arrays de
semitonos en el script. El **arreglo** (timbres, ritmo, armonía aplicada)
es obra propia del repositorio, sintetizado por código. **Nunca** se samplea
ni se reutiliza ninguna grabación o arreglo de terceros.

## Tabla comparativa (medida por el generador)

| Fichero | Género | Melodía (compositor, año, PD) | Dur. loop | Pico | RMS | Costura |
|---|---|---|---|---|---|---|
| `gen_eurobeat_grieg.wav` | eurobeat 156 BPM | Grieg, *En la cueva del rey de la montaña* (Peer Gynt, 1875) | 36.9 s | 0.850 | 0.136 | 0.00003 |
| `gen_jrave_vivaldi.wav` | j-rave 160 BPM | Vivaldi, *La Primavera* 1er mov. (1725) | 30.0 s | 0.850 | 0.129 | 0.00000 |
| `gen_phonk_mozart.wav` | phonk 130 BPM | Mozart, *Sinfonía No.40* K.550 apertura (1788) | 29.5 s | 0.850 | 0.144 | 0.00000 |
| `gen_funk_joplin.wav` | funk 104 BPM | Joplin, *The Entertainer* (1902) | 46.2 s | 0.850 | 0.115 | 0.00000 |
| `gen_house_satie.wav` | house 122 BPM | Satie, *Gymnopédie No.1* (1888) | 47.2 s | 0.850 | 0.110 | 0.00000 |
| `gen_rallyhouse_beethoven.wav` | rally house 128 BPM | Beethoven, *Oda a la alegría* (9ª Sinf., 1824) | 37.5 s | 0.850 | 0.107 | 0.00000 |

Criterio de aceptación A2: ≥6 candidatos ✓ (6), costura <0.001 ✓ (máx.
0.00003), doc comparativa ✓ (esta).

## Timbres por género (como pide la orden)

- **eurobeat** (156 BPM): batería eurobeat (kick + hat + clap), bajo
  offbeat en contratiempos, arpegios rápidos de corchea (saw+square con
  detune en el solo), lead principal + eco del tema una octava arriba con
  pluck.
- **j-rave** (160 BPM): **supersaw** agresivo (5 saws desafinados) en el
  tema, bajo distorsionado (tanh×3.2), **sirena** cada 2 compases, kick
  duro, hats en semicorcheas.
- **phonk** (130 BPM): **cowbell** (par de squares 540/800 Hz) en el
  contratiempo, **bajo grave distorsionado** (saw+tanh), **sub 808**
  (sinus + suboctava) al final de compás, hi-hats escasos, clap en el 2 y
  4. La apertura de la Sinfonía 40 va en pluck, dos pasadas (octava 0 y +12).
- **funk** (104 BPM): **bajo slap sincopado** (patrón de 6 notas por
  compás con síncopas en 0.75/2.5/3.25/3.75), clav (pluck) en acordes,
  batería funk; la sincopa original del ragtime de Joplin hace el resto.
- **house** (122 BPM): **kick 4x4 + hats offbeat + semicorcheas suaves**,
  bajo offbeat, plucks en corcheas, **pads** (triada completa por compás);
  la Gymnopédie en lead lento encaja sobre la rejilla.
- **rally house** (128 BPM): igual base house pero con arpegios de
  eurobeat y coral de Beethoven en lead + pluck una octava arriba; el
  carácter "rally" viene del bajo offbeat más denso y el tempo alto.

## Uso previsto (requiere veredicto)

Si el admin aprueba piezas, se copian de `candidatos/` a `assets/audio/`
con nombres definitivos y se añaden al catálogo del selector de OPCIONES
(`OPTIONS_MUSIC_N` + `kMusicPieceFiles` en `src/main.c`; la pieza 0 sigue
siendo la ORIGINAL). El selector ya admite N piezas si se amplían ambos
arrays y `MUSIC_PIECES`.

## Notas de diseño (DECISIÓN SIN VEREDICTO)

- El phonk pierde la melodía en el RMS más alto (0.144): el bajo
  distorsionado domina; si el admin lo quiere más "melódico", bajar el amp
  de `distbass` de 0.85 a 0.6 en `gen_phonk_mozart()`.
- El house/rally house dejan el tema muy adelante en la mezcla (RMS bajo,
  0.107-0.110): pensado para menús/ambientación más que para carrera.
- Los 6 ficheros suman ~10 MB en `candidatos/`; si se aprueban, sustituir
  por versiones finales y borrar los candidatos antiguos que no pasen.
