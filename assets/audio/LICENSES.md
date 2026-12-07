# assets/audio — Música y SFX

Todo el audio de este directorio es obra propia generada por código del
repositorio, sin material de terceros.

| Archivo       | Origen                                          | Licencia |
|---------------|-------------------------------------------------|----------|
| menu_loop.wav | Generado por `tools/gen_music.py` (96 BPM, 20 s)| CC0 1.0  |
| race_loop.wav | Generado por `tools/gen_music.py` (128 BPM, 15 s)| CC0 1.0 |
| race_minuet.wav | Generado por `tools/gen_music_bach.py`: melodía de J.S. Bach (m. 1750, dominio público) + arreglo/síntesis propios | CC0 1.0 |
| race_toccata.wav | Generado por `tools/gen_music_bach.py`: melodía de J.S. Bach (m. 1750, dominio público) + arreglo/síntesis propios | CC0 1.0 |
| race_badinerie.wav | Generado por `tools/gen_music_bach.py`: melodía de J.S. Bach (m. 1750, dominio público) + arreglo/síntesis propios | CC0 1.0 |
| candidatos/*.wav | Generado por `tools/gen_music_generos.py`: melodías de dominio público (Grieg/Vivaldi/Mozart/Joplin/Satie/Beethoven) + síntesis propia por género | CC0 1.0 |
| sfx/*.wav | Generado por `tools/gen_sfx.py` (derrape/viento/lluvia/choques, loops y golpes) | CC0 1.0 |

Regenerables en cualquier momento (síntesis pura, sin samples externos).
Estado: A1 integrado en el juego (selector de música en OPCIONES);
candidatos A2 pendientes de veredicto del admin.
