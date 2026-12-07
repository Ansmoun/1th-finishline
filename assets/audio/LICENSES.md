# assets/audio — Música

Todo el audio de este directorio es obra propia generada por código del
repositorio, sin material de terceros.

| Archivo       | Origen                                          | Licencia |
|---------------|-------------------------------------------------|----------|
| menu_loop.wav | Generado por `tools/gen_music.py` (96 BPM, 20 s)| CC0 1.0  |
| race_loop.wav | Generado por `tools/gen_music.py` (128 BPM, 15 s)| CC0 1.0 |
| candidatos/*.wav | Generado por `tools/gen_music_bach.py`: melodias de J.S. Bach (m. 1750, dominio publico) + arreglo/sintesis propios | CC0 1.0 |

Regenerables en cualquier momento: `python3 tools/gen_music.py`
(mono 22050 Hz, síntesis pura, sin samples externos).
Estado: PROPUESTA pendiente de aprobación del admin (tarea A1).
