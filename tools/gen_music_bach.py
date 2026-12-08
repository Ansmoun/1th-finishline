#!/usr/bin/env python3
"""A3 (#18): recomposicion de la pieza de carrera con melodias de BACH.

Bach murio en 1750: dominio publico. Las melodias son transcripciones
manuales de partituras de dominio publico; el ARREGLO (eurobeat / j-rave,
sintesis por codigo) es obra propia del repositorio. NUNCA se samplea
ninguna grabacion: todo se sintetiza aqui.

Genera 3 candidatos de race_loop en assets/audio/candidatos/:
  race_bach1_minuet.wav    - Minuet en Sol BWV Anh. 114 (eurobeat, 156 BPM)
  race_bach2_toccata.wav   - Tocata y fuga BWV 565, apertura (j-rave, 158 BPM)
  race_bach3_badinerie.wav - Badinerie BWV 1067 (eurobeat, 152 BPM)

Los loops son PERFECTOS: los eventos que sobresalen del total se envuelven
al principio con modulo (sin costuras ni clics). Mono 22050 Hz 16-bit.

Uso: python3 tools/gen_music_bach.py
Estado: PROPUESTA (3 candidatos) pendiente de veredicto del admin.
"""
import math
import os
import struct
import wave

SR = 22050
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "audio", "candidatos")


def hz(semi):
    """Semitonos desde A4 = 440 Hz."""
    return 440.0 * (2.0 ** (semi / 12.0))


def saw(f, t):
    return 2.0 * ((f * t) % 1.0) - 1.0


def sq(f, t):
    return 1.0 if (f * t) % 1.0 < 0.5 else -1.0


def env(t, dur, a, d):
    if t < a:
        return t / a
    x = (t - a) / d
    return max(0.0, 1.0 - x)


def voice(kind, f, t, dur):
    if kind == "lead":
        v = (sq(f, t) * 0.30 + saw(f, t) * 0.30
             + saw(f * 1.006, t) * 0.18 + sq(f / 2.0, t) * 0.10)
        return v * env(t, dur, 0.008, dur * 0.65)
    if kind == "obass":
        v = saw(f, t) * 0.55 + math.sin(2 * math.pi * f * 0.5 * t) * 0.30
        return v * env(t, dur, 0.004, dur * 0.85)
    if kind == "arp":
        return sq(f, t) * 0.22 * env(t, dur, 0.005, dur * 0.8)
    if kind == "kick":
        f2 = 130.0 * math.exp(-t * 24.0) + 44.0
        return math.sin(2 * math.pi * f2 * t) * env(t, dur, 0.002, 0.11)
    if kind == "hat":
        v = 0.0
        return v
    if kind == "clap":
        return math.sin(2 * math.pi * 195.0 * t) * env(t, dur, 0.001, 0.075)
    return 0.0


def render(events, total):
    """Render con envoltura de loop: lo que sobresale del final vuelve al
    principio (modulo n) => costura perfecta sin crossfade."""
    n = int(round(total * SR))
    buf = [0.0] * n
    for kind, start, dur, f, amp in events:
        s0 = int(start * SR)
        for k in range(int(dur * SR)):
            i = (s0 + k) % n
            t = k / SR
            v = 0.0
            if kind == "lead":
                v = (sq(f, t) * 0.30 + saw(f, t) * 0.30
                     + saw(f * 1.006, t) * 0.18 + sq(f / 2.0, t) * 0.10)
                v *= env(t, dur, 0.008, dur * 0.65)
            elif kind == "obass":
                v = (saw(f, t) * 0.55
                     + math.sin(2 * math.pi * f * 0.5 * t) * 0.30)
                v *= env(t, dur, 0.004, dur * 0.85)
            elif kind == "arp":
                v = sq(f, t) * 0.22 * env(t, dur, 0.005, dur * 0.8)
            elif kind == "kick":
                f2 = 130.0 * math.exp(-t * 24.0) + 44.0
                v = math.sin(2 * math.pi * f2 * t) * env(t, dur, 0.002, 0.11)
            elif kind == "hat":
                r = ((s0 + k) * 2654435761 % 1024) / 512.0 - 1.0
                v = r * env(t, dur, 0.001, 0.032) * 0.5
            elif kind == "clap":
                r = (((s0 + k) * 40503 + 911) % 2048) / 1024.0 - 1.0
                v = (r * 0.6 + math.sin(2 * math.pi * 195.0 * t) * 0.25) \
                    * env(t, dur, 0.001, 0.075)
            buf[i] += v * amp
    peak = max(1e-9, max(abs(v) for v in buf))
    k = min(1.0, 0.85 / peak)
    rms = math.sqrt(sum(v * v for v in buf) / n) * k
    data = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, v * k)) * 32000)) for v in buf)
    seam = abs(buf[0] - buf[n - 1]) * k
    return data, peak * k, rms, seam


def save_wav(name, data):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data)
    print("generado", os.path.normpath(path), len(data) // 2 // SR, "s")


def drums(ev, bpm, bars):
    beat = 60.0 / bpm
    bar = beat * 4
    for b in range(bars):
        t0 = b * bar
        for e in range(4):
            ev.append(("kick", t0 + e * beat, 0.20, 0, 0.95))
            ev.append(("hat", t0 + e * beat + beat * 0.5, 0.05, 0, 0.75))
        ev.append(("clap", t0 + beat, 0.14, 0, 0.65))
        ev.append(("clap", t0 + 3 * beat, 0.14, 0, 0.65))
        for e in range(16):
            if e % 2:
                ev.append(("hat", t0 + e * beat * 0.25, 0.03, 0, 0.28))


def offbass(ev, bpm, bars, roots):
    """Bajo eurobeat en contratiempos (patron offbeat)."""
    beat = 60.0 / bpm
    bar = beat * 4
    for b in range(bars):
        r = roots[b % len(roots)]
        t0 = b * bar
        for e in range(8):
            ev.append(("obass", t0 + e * beat * 0.5 + beat * 0.25, beat * 0.30,
                       hz(r - 12 + (12 if e % 4 == 3 else 0)), 0.62))


def arp_chords(ev, bpm, bars, prog, reps=3):
    beat = 60.0 / bpm
    bar = beat * 4
    for b in range(bars):
        ch = prog[b % len(prog)]
        t0 = b * bar
        for e in range(8):
            ev.append(("arp", t0 + e * beat * 0.5, beat * 0.45,
                       hz(ch[(e * 3) % len(ch)] + 12), 0.20))


def add_melody(ev, bpm, mel, beat0, amp=0.34, oct_shift=0):
    beat = 60.0 / bpm
    for start_b, dur_b, semi in mel:
        ev.append(("lead", beat0 + start_b * beat, dur_b * beat * 0.92,
                   hz(semi + 12 + oct_shift), amp))


# --- melodias Bach (transcripcion manual, PD m. 1750) --------------------
# Semitonos desde A4: G4=-2, A4=0, B4=2, C5=3, D5=5, E5=7, F#5=9, G5=10,
# A5=12, B5=14, D6=17, F#6=21.

# 1) Minuet en Sol mayor, BWV Anh. 114 (Christian Petzold, attr. Bach).
#    Compases de 6 corcheas reasentados en la rejilla de semicorcheas 4/4
#    (la silueta de la melodia se conserva; adapted al compas eurobeat).
MINUET = [
    (0.0, 0.25, 5), (0.25, 0.25, -2), (0.5, 0.25, 0), (0.75, 0.25, 2),
    (1.0, 0.25, 3), (1.25, 0.25, 5), (1.5, 1.0, -2), (2.5, 0.5, -2),
    (3.0, 0.25, 7), (3.25, 0.25, 3), (3.5, 0.25, 5), (3.75, 0.25, 7),
    (4.0, 0.25, 9), (4.25, 0.25, 10), (4.5, 1.0, -2), (5.5, 0.5, -2),
    (6.0, 0.25, 3), (6.25, 0.25, 5), (6.5, 0.25, 3), (6.75, 0.25, 2),
    (7.0, 0.25, 0), (7.25, 0.25, 2), (7.5, 0.25, 3), (7.75, 0.25, 2),
    (8.0, 0.25, 0), (8.25, 0.25, -2), (8.5, 0.25, -3), (8.75, 0.25, -2),
    (9.0, 0.5, 0), (9.5, 1.5, -7),
    (11.0, 0.25, 5), (11.25, 0.25, -2), (11.5, 0.25, 0), (11.75, 0.25, 2),
    (12.0, 0.25, 3), (12.25, 0.25, 5), (12.5, 1.0, -2), (13.5, 0.5, -2),
    (14.0, 0.25, 9), (14.25, 0.25, -3), (14.5, 0.25, -2), (14.75, 0.25, -3),
    (15.0, 0.25, -5), (15.25, 0.25, -3), (15.5, 0.25, -2), (15.75, 0.25, -3),
    (16.0, 0.5, -7), (17.0, 1.0, -7), (18.0, 2.0, -2),
]

# 2) Tocata y fuga en Re menor BWV 565, compases 1-2 (la vuelta famous),
#    transportada a La menor: A5=12, G5=10, F5=8, E5=7, D5=5, C#5=4.
TOCCATA = [
    (0.0, 0.30, 12), (0.33, 0.22, 10), (0.66, 0.30, 12),
    (1.1, 0.22, 10), (1.33, 0.22, 8), (1.66, 0.34, 7),
    (2.1, 0.22, 8), (2.33, 0.22, 7), (2.66, 0.22, 5), (2.88, 0.22, 4),
    (3.2, 0.9, 5),
    (4.3, 0.25, 12), (4.55, 0.25, 10), (4.8, 0.25, 12),
    (5.15, 0.25, 10), (5.4, 0.25, 8), (5.65, 0.35, 7),
    (6.1, 0.25, 8), (6.35, 0.25, 7), (6.6, 0.25, 5), (6.85, 0.25, 4),
    (7.2, 0.8, 5),
]

# 3) Badinerie, Suite orquestal No. 2 en Si menor BWV 1067 (compases 1-4).
BADINERIE = [
    (0.0, 0.5, 14), (0.5, 0.5, 17), (1.0, 0.5, 14), (1.5, 0.5, 9),
    (2.0, 0.5, 5), (2.5, 0.5, 9), (3.0, 0.5, 14), (3.5, 0.5, 17),
    (4.0, 1.0, 14), (5.0, 0.5, 12), (5.5, 0.5, 9),
    (6.0, 0.5, 5), (6.5, 0.5, 4), (7.0, 1.0, 2),
    (8.0, 0.5, 14), (8.5, 0.5, 12), (9.0, 0.5, 14), (9.5, 0.5, 16),
    (10.0, 0.5, 17), (10.5, 0.5, 16), (11.0, 0.5, 17), (11.5, 0.5, 19),
    (12.0, 0.5, 21), (12.5, 0.5, 19), (13.0, 0.5, 17), (13.5, 0.5, 16),
    (14.0, 0.5, 14), (14.5, 0.5, 12), (15.0, 1.0, 14),
]


def candidate_minuet():
    bpm = 156.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 20
    total = bars * bar
    prog = [[-2, 2, 5], [-2, 2, 5], [3, 7, 10], [3, 7, 10],
            [-2, 2, 5], [-2, 2, 5], [-5, 2, 7], [-5, 2, 7]]
    roots = [-14, -14, -9, -9, -14, -14, -16, -16] * 2 + [-14] * 4
    ev = []
    drums(ev, bpm, bars)
    offbass(ev, bpm, bars, roots)
    arp_chords(ev, bpm, bars, prog)
    add_melody(ev, bpm, MINUET, beat0=4 * bar)
    return ev, total


def candidate_toccata():
    bpm = 158.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 16
    total = bars * bar
    roots = [-12, -12, -5, -5, -12, -12, -17, -17] * 2
    prog = [[-12, -5, 7], [-12, -5, 7], [-17, -5, 2], [-17, -5, 2],
            [-12, -5, 7], [-12, -5, 7], [-12, -5, 7], [-17, -5, 2]]
    ev = []
    drums(ev, bpm, bars)
    offbass(ev, bpm, bars, roots)
    arp_chords(ev, bpm, bars, prog, reps=2)
    add_melody(ev, bpm, TOCCATA, beat0=0.0, amp=0.38)
    add_melody(ev, bpm, TOCCATA, beat0=8 * bar, amp=0.38)
    return ev, total


def candidate_badinerie():
    bpm = 152.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 20
    total = bars * bar
    roots = [-15, -15, -10, -10, -3, -3, -8, -8] * 2 + [-15] * 4
    prog = [[-15, -3, 9], [-15, -3, 9], [-10, -3, 5], [-10, -3, 5],
            [-3, 4, 9], [-3, 4, 9], [-8, -1, 7], [-8, -1, 7]]
    ev = []
    drums(ev, bpm, bars)
    offbass(ev, bpm, bars, roots)
    arp_chords(ev, bpm, bars, prog)
    add_melody(ev, bpm, BADINERIE, beat0=4 * bar)
    add_melody(ev, bpm, BADINERIE, beat0=12 * bar, amp=0.30, oct_shift=12)
    return ev, total


if __name__ == "__main__":
    for name, fn in (("race_bach1_minuet.wav", candidate_minuet),
                     ("race_bach2_toccata.wav", candidate_toccata),
                     ("race_bach3_badinerie.wav", candidate_badinerie)):
        ev, total = fn()
        data, peak, rms, seam = render(ev, total)
        save_wav(name, data)
        print("  %-24s BPM aprox loop: %.1f s  pico %.3f  RMS %.3f  costura %.5f"
              % (name, total, peak, rms, seam))
