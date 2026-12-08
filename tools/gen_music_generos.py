#!/usr/bin/env python3
"""A2 (orden 2026-12-07b): catalogo musical NUEVO por generos.

6 arreglos sobre melodias de LIBRE USO (dominio publico, compositores
muertos hace mas de 70 anos), transcripcion manual a arrays. Todo se
sintetiza aqui: nunca se samplea ninguna grabacion de terceros.

Genera en assets/audio/candidatos/:
  gen_eurobeat_grieg.wav     - Grieg, En la cueva del rey de la montana (eurobeat, 156 BPM)
  gen_jrave_vivaldi.wav      - Vivaldi, Primavera 1er tema (j-rave, 160 BPM)
  gen_phonk_mozart.wav       - Mozart, Sinfonia 40 apertura (phonk, 130 BPM)
  gen_funk_joplin.wav        - Joplin, The Entertainer (funk, 104 BPM)
  gen_house_satie.wav        - Satie, Gymnopedie No.1 (house, 122 BPM)
  gen_rallyhouse_beethoven.wav - Beethoven, Oda a la alegria (rally house, 128 BPM)

Timbres por genero:
  phonk      : cowbell + bajo grave distorsionado (tanh) + 808 largo
  house/rally: kick 4x4 + hats offbeat + bajo en contratiempo
  funk       : bajo sincopado (slap: saw con envolvente corta y octava)
  eurobeat   : arpegios rapidos + solo de lead con detune
  j-rave     : supersaw agresivo + sirena + kick duro a 160

Los loops son PERFECTOS: los eventos que sobresalen del total se envuelven
al principio con modulo (sin costuras ni clics). Mono 22050 Hz 16-bit.

Uso: python3 tools/gen_music_generos.py
Estado: PROPUESTA (candidatos) pendiente de veredicto del admin. NO
sustituyen race_loop/menu_loop sin veredicto (A1 ya integro las 3 de Bach).
"""
import math
import os
import struct
import wave

SR = 22050
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "audio", "candidatos")


def hz(semi):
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
    if kind == "plk":
        v = saw(f, t) * 0.5 + sq(f * 2, t) * 0.2
        return v * env(t, dur, 0.002, dur * 0.35)
    if kind == "kick":
        f2 = 130.0 * math.exp(-t * 24.0) + 44.0
        return math.sin(2 * math.pi * f2 * t) * env(t, dur, 0.002, 0.11)
    if kind == "kick4":
        f2 = 150.0 * math.exp(-t * 30.0) + 48.0
        return math.sin(2 * math.pi * f2 * t) * env(t, dur, 0.001, 0.09)
    if kind == "hat":
        r = ((int(t * SR) * 2654435761) % 1024) / 512.0 - 1.0
        return r * env(t, dur, 0.001, 0.032) * 0.5
    if kind == "clap":
        r = ((int(t * SR) * 40503 + 911) % 2048) / 1024.0 - 1.0
        return (r * 0.6 + math.sin(2 * math.pi * 195.0 * t) * 0.25) \
            * env(t, dur, 0.001, 0.075)
    if kind == "cowbell":
        v = (sq(540.0, t) + sq(800.0, t) * 0.6) * 0.45
        return v * env(t, dur, 0.001, dur * 0.9)
    if kind == "distbass":
        v = saw(f, t) * 0.9 + saw(f * 0.5, t) * 0.5 + sq(f, t) * 0.3
        d = math.tanh(v * 3.2)
        return d * env(t, dur, 0.004, dur * 0.7) * 0.75
    if kind == "sub808":
        v = math.sin(2 * math.pi * f * t)
        v += 0.25 * math.sin(2 * math.pi * f * 0.5 * t)
        return v * env(t, dur, 0.006, dur * 0.95) * 0.9
    if kind == "slapbass":
        v = saw(f, t) * 0.7 + saw(f * 2.01, t) * 0.25
        return v * env(t, dur, 0.0015, dur * 0.5)
    if kind == "offbass":
        v = saw(f, t) * 0.5 + math.sin(2 * math.pi * f * t) * 0.4
        return v * env(t, dur, 0.004, dur * 0.8)
    if kind == "supersaw":
        v = 0.0
        for det in (0.994, 0.997, 1.0, 1.004, 1.008):
            v += saw(f * det, t)
        v *= 0.22
        return v * env(t, dur, 0.006, dur * 0.75)
    if kind == "siren":
        fm = 1.0 + 0.06 * math.sin(2 * math.pi * 1.5 * t)
        return saw(f * fm, t) * 0.30 * env(t, dur, 0.05, dur * 0.9)
    if kind == "pad":
        v = (math.sin(2 * math.pi * f * t) * 0.5
             + math.sin(2 * math.pi * f * 1.005 * t) * 0.3
             + math.sin(2 * math.pi * f * 2 * t) * 0.15)
        return v * env(t, dur, 0.4, dur) * 0.5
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
            buf[i] += voice(kind, f, t, dur) * amp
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


def drums(ev, bpm, bars, four=False):
    beat = 60.0 / bpm
    bar = beat * 4
    for b in range(bars):
        t0 = b * bar
        if four:
            for e in range(4):
                ev.append(("kick4", t0 + e * beat, 0.18, 0, 1.0))
                ev.append(("hat", t0 + e * beat + beat * 0.5, 0.05, 0, 0.7))
                ev.append(("hat", t0 + e * beat + beat * 0.25, 0.03, 0, 0.22))
                ev.append(("hat", t0 + e * beat + beat * 0.75, 0.03, 0, 0.22))
            ev.append(("clap", t0 + beat, 0.14, 0, 0.6))
            ev.append(("clap", t0 + 3 * beat, 0.14, 0, 0.6))
        else:
            for e in range(4):
                ev.append(("kick", t0 + e * beat, 0.20, 0, 0.95))
                ev.append(("hat", t0 + e * beat + beat * 0.5, 0.05, 0, 0.75))
            ev.append(("clap", t0 + beat, 0.14, 0, 0.65))
            ev.append(("clap", t0 + 3 * beat, 0.14, 0, 0.65))
            for e in range(16):
                if e % 2:
                    ev.append(("hat", t0 + e * beat * 0.25, 0.03, 0, 0.28))


def offbass(ev, bpm, bars, roots, kind="obass", amp=0.62):
    beat = 60.0 / bpm
    bar = beat * 4
    for b in range(bars):
        r = roots[b % len(roots)]
        t0 = b * bar
        for e in range(8):
            ev.append((kind, t0 + e * beat * 0.5 + beat * 0.25, beat * 0.30,
                       hz(r - 12 + (12 if e % 4 == 3 else 0)), amp))


def arp_chords(ev, bpm, bars, prog, reps=3):
    beat = 60.0 / bpm
    bar = beat * 4
    for b in range(bars):
        ch = prog[b % len(prog)]
        t0 = b * bar
        for e in range(8):
            ev.append(("arp", t0 + e * beat * 0.5, beat * 0.45,
                       hz(ch[(e * 3) % len(ch)] + 12), 0.20))


def add_melody(ev, bpm, mel, beat0, amp=0.34, oct_shift=0, kind="lead"):
    beat = 60.0 / bpm
    for start_b, dur_b, semi in mel:
        ev.append((kind, beat0 + start_b * beat, dur_b * beat * 0.92,
                   hz(semi + 12 + oct_shift), amp))


# --- melodias de libre uso (transcripcion manual) -------------------------
# Semitonos desde A4: B3=-10, C4=-9, C#4=-8, D4=-7, E4=-5, F#4=-3, G#4=-1,
# A4=0, B4=2, C#5=4, D5=5, D#5=6, E5=7, F#5=9, G5=10, G#5=11, A5=12, B5=14,
# C#6=16, D6=17, E6=19, F#6=21.

# 1) Grieg, "En la cueva del rey de la montana" (Peer Gynt, 1875, PD).
#    Ascension cromatica por escala de Si menor (transportada: se queda
#    en Am relativo para convivir con la rejilla del eurobeat).
GRIEG_REY = [
    (0.0, 0.5, -10), (0.5, 0.5, -8), (1.0, 0.5, -7), (1.5, 0.5, -5),
    (2.0, 0.5, -3), (2.5, 0.5, -7), (3.0, 0.5, -3), (3.5, 0.5, -1),
    (4.0, 0.5, -5), (4.5, 0.5, -1), (5.0, 0.5, 0), (5.5, 0.5, -3),
    (6.0, 0.5, 0), (6.5, 0.5, 2), (7.0, 1.0, -5),
    (8.0, 0.5, -10), (8.5, 0.5, -8), (9.0, 0.5, -7), (9.5, 0.5, -5),
    (10.0, 0.5, -3), (10.5, 0.5, -7), (11.0, 0.5, -3), (11.5, 0.5, -1),
    (12.0, 0.5, -5), (12.5, 0.5, -1), (13.0, 0.5, 0), (13.5, 0.5, -3),
    (14.0, 0.5, 0), (14.5, 0.5, 4), (15.0, 1.0, -5),
    (16.0, 0.5, -10), (16.5, 0.5, -8), (17.0, 0.5, -7), (17.5, 0.5, -5),
    (18.0, 0.5, -3), (18.5, 0.5, -7), (19.0, 0.5, -3), (19.5, 0.5, -1),
    (20.0, 0.5, -5), (20.5, 0.5, -1), (21.0, 0.5, 0), (21.5, 0.5, 4),
    (22.0, 0.5, 7), (22.5, 0.5, 4), (23.0, 1.0, -5),
]

# 2) Vivaldi, "La Primavera" 1er movimiento (1725, PD). Apertura en Mi
#    mayor reasentada en la rejilla de la j-rave (La mayor).
VIVALDI_PRIMAVERA = [
    (0.0, 0.25, 7), (0.25, 0.25, 11), (0.5, 0.25, 11), (0.75, 0.25, 11),
    (1.0, 0.25, 9), (1.25, 0.25, 7), (1.5, 0.5, 14), (2.0, 0.5, 11),
    (2.5, 1.0, 7),
    (3.5, 0.25, 9), (3.75, 0.25, 11), (4.0, 0.25, 9), (4.25, 0.25, 7),
    (4.5, 0.25, 4), (4.75, 0.25, 2), (5.0, 0.5, 0), (5.5, 0.5, 2),
    (6.0, 1.0, 4),
    (7.0, 0.25, 7), (7.25, 0.25, 11), (7.5, 0.25, 11), (7.75, 0.25, 11),
    (8.0, 0.25, 9), (8.25, 0.25, 7), (8.5, 0.5, 14), (9.0, 0.5, 11),
    (9.5, 1.0, 7),
    (10.5, 0.25, 9), (10.75, 0.25, 11), (11.0, 0.25, 12), (11.25, 0.25, 11),
    (11.5, 0.25, 9), (11.75, 0.25, 7), (12.0, 1.0, 4), (13.0, 1.5, 0),
]

# 3) Mozart, Sinfonia No.40 en Sol menor K.550 (1788, PD). Apertura
#    (transportada a La menor para el phonk).
MOZART_40 = [
    (0.0, 0.25, 7), (0.25, 0.25, 5), (0.5, 0.75, 5),
    (1.5, 0.25, 7), (1.75, 0.25, 5), (2.0, 0.75, 5),
    (3.0, 0.25, 7), (3.25, 0.25, 5), (3.5, 0.75, 5),
    (4.5, 0.5, 9), (5.0, 0.25, 8), (5.25, 0.25, 7), (5.5, 1.5, 5),
    (7.5, 0.25, 7), (7.75, 0.25, 5), (8.0, 0.75, 5),
    (9.0, 0.25, 7), (9.25, 0.25, 5), (9.5, 0.75, 5),
    (10.5, 0.25, 7), (10.75, 0.25, 5), (11.0, 0.75, 5),
    (12.0, 0.5, 9), (12.5, 0.25, 8), (12.75, 0.25, 7), (13.0, 1.5, 5),
]

# 4) Joplin, "The Entertainer" (1902, PD). Sincopa del ragtime: base
#    perfecta para el bajo slap del funk.
JOPLIN_ENTERTAINER = [
    (0.0, 0.25, 5), (0.25, 0.25, 6), (0.5, 0.5, 7), (1.0, 0.25, 15),
    (1.25, 0.25, 7), (1.5, 0.25, 15), (1.75, 0.25, 7), (2.0, 0.25, 15),
    (2.25, 0.25, 7), (2.5, 0.5, 15), (3.0, 0.25, 12), (3.25, 0.25, 10),
    (3.5, 0.5, 8),
    (4.0, 0.25, 5), (4.25, 0.25, 6), (4.5, 0.5, 7), (5.0, 0.25, 15),
    (5.25, 0.25, 7), (5.5, 0.25, 15), (5.75, 0.25, 7), (6.0, 0.25, 15),
    (6.25, 0.25, 7), (6.5, 0.5, 15), (7.0, 0.25, 12), (7.25, 0.25, 10),
    (7.5, 0.25, 8), (7.75, 0.25, 5), (8.0, 1.0, -4),
    (9.0, 0.25, -2), (9.25, 0.25, 0), (9.5, 0.5, 2),
]

# 5) Satie, "Gymnopedie No.1" (1888, PD). Melodia lenta sobre casa 4x4.
SATIE_GYMNOPEDIE = [
    (0.0, 1.0, 5), (1.0, 1.0, 9), (2.0, 1.0, 12), (3.0, 1.0, 10),
    (4.0, 1.0, 9), (5.0, 1.0, 4), (6.0, 1.0, 2), (7.0, 1.0, 4),
    (8.0, 1.0, 5), (9.0, 1.0, 0),
    (10.0, 1.0, 5), (11.0, 1.0, 9), (12.0, 1.0, 12), (13.0, 1.0, 10),
    (14.0, 1.0, 9), (15.0, 1.0, 14), (16.0, 1.0, 12), (17.0, 1.0, 10),
    (18.0, 1.5, 9), (19.5, 1.5, 2),
]

# 6) Beethoven, "Oda a la alegria" (9a Sinfonia, 1824, PD). Coral sobre
#    rally house (kick 4x4 + bajo en contratiempo).
BEETHOVEN_ODA = [
    (0.0, 0.5, 7), (0.5, 0.5, 7), (1.0, 0.5, 9), (1.5, 0.5, 12),
    (2.0, 0.5, 12), (2.5, 0.5, 9), (3.0, 0.5, 7), (3.5, 0.5, 5),
    (4.0, 1.0, 7), (5.0, 1.0, 7), (6.0, 1.0, 5), (7.0, 1.0, 5),
    (8.0, 1.0, 5),
    (9.0, 0.5, 7), (9.5, 0.5, 7), (10.0, 0.5, 9), (10.5, 0.5, 12),
    (11.0, 0.5, 12), (11.5, 0.5, 9), (12.0, 0.5, 7), (12.5, 0.5, 5),
    (13.0, 1.0, 7), (14.0, 1.0, 5), (15.0, 1.0, 5), (16.0, 1.0, 0),
]


def gen_eurobeat_grieg():
    bpm = 156.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 24
    total = bars * bar
    roots = [-14, -14, -9, -9, -14, -14, -16, -16] * 2 + [-14] * 8
    prog = [[-10, -3, -1], [-10, -3, -1], [-5, 2, 4], [-5, 2, 4],
            [-10, -3, -1], [-10, -3, -1], [-7, 0, 2], [-7, 0, 2]] * 2 + \
           [[-10, -3, -1], [-10, -3, -1], [-5, 2, 4], [-5, 2, 4]] * 2
    ev = []
    drums(ev, bpm, bars)
    offbass(ev, bpm, bars, roots)
    arp_chords(ev, bpm, bars, prog)
    add_melody(ev, bpm, GRIEG_REY, beat0=4 * bar, amp=0.38)
    add_melody(ev, bpm, GRIEG_REY, beat0=14 * bar, amp=0.32, oct_shift=12, kind="plk")
    return ev, total


def gen_jrave_vivaldi():
    bpm = 160.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 20
    total = bars * bar
    roots = [-12, -12, -5, -5, -12, -12, -17, -17] * 2 + [-12] * 4
    prog = [[-12, -5, 7], [-12, -5, 7], [-17, -5, 2], [-17, -5, 2],
            [-12, -5, 7], [-12, -5, 7], [-12, -5, 7], [-17, -5, 2]] * 2 + \
           [[-12, -5, 7], [-17, -5, 2]] * 2
    ev = []
    drums(ev, bpm, bars)
    offbass(ev, bpm, bars, roots, kind="distbass", amp=0.5)
    arp_chords(ev, bpm, bars, prog, reps=2)
    add_melody(ev, bpm, VIVALDI_PRIMAVERA, beat0=4 * bar, amp=0.40, kind="supersaw")
    for b in range(4, bars, 8):
        ev.append(("siren", b * bar, bar * 2, hz(24), 0.35))
    return ev, total


def gen_phonk_mozart():
    bpm = 130.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 16
    total = bars * bar
    roots = [-14, -14, -14, -14, -9, -9, -7, -7] * 2
    ev = []
    for b in range(bars):
        t0 = b * bar
        ev.append(("kick", t0, 0.22, 0, 1.0))
        ev.append(("kick", t0 + beat * 2.5, 0.20, 0, 0.85))
        ev.append(("clap", t0 + beat * 2, 0.14, 0, 0.7))
        for e in range(8):
            if e % 2:
                ev.append(("hat", t0 + e * beat * 0.5, 0.04, 0, 0.35))
        ev.append(("cowbell", t0 + beat * 0.5, 0.18, 0, 0.55))
        ev.append(("cowbell", t0 + beat * 1.5, 0.18, 0, 0.40))
        ev.append(("cowbell", t0 + beat * 3.5, 0.18, 0, 0.40))
    for b in range(bars):
        r = roots[b % len(roots)]
        t0 = b * bar
        ev.append(("distbass", t0, beat * 1.4, hz(r - 12), 0.85))
        ev.append(("distbass", t0 + beat * 2, beat * 1.2, hz(r - 12), 0.75))
        ev.append(("sub808", t0 + beat * 3, beat * 1.0, hz(r - 24), 0.7))
    add_melody(ev, bpm, MOZART_40, beat0=bar, amp=0.34, kind="plk")
    add_melody(ev, bpm, MOZART_40, beat0=9 * bar, amp=0.30, oct_shift=12, kind="plk")
    return ev, total


def gen_funk_joplin():
    bpm = 104.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 20
    total = bars * bar
    roots = [-14, -14, -9, -9, -7, -7, -14, -12] * 2 + [-14] * 4
    ev = []
    drums(ev, bpm, bars)
    for b in range(bars):
        r = roots[b % len(roots)]
        t0 = b * bar
        ev.append(("slapbass", t0, beat * 0.4, hz(r - 12), 0.75))
        ev.append(("slapbass", t0 + beat * 0.75, beat * 0.3, hz(r - 12 + 7), 0.6))
        ev.append(("slapbass", t0 + beat * 1.5, beat * 0.35, hz(r - 12), 0.7))
        ev.append(("slapbass", t0 + beat * 2.5, beat * 0.3, hz(r - 12 + 10), 0.6))
        ev.append(("slapbass", t0 + beat * 3.25, beat * 0.4, hz(r - 12 + 7), 0.65))
        ev.append(("slapbass", t0 + beat * 3.75, beat * 0.25, hz(r - 12 + 12), 0.5))
    for b in range(bars):
        ch = [[-14, -2, 5], [-9, -1, 7], [-7, 0, 9], [-14, -2, 5]][b % 4]
        for e in range(2):
            ev.append(("plk", b * bar + e * beat * 2, beat * 0.5, hz(ch[0] + 12), 0.28))
            ev.append(("plk", b * bar + e * beat * 2 + beat * 0.5, beat * 0.4,
                       hz(ch[1] + 12), 0.22))
            ev.append(("plk", b * bar + e * beat * 2 + beat, beat * 0.4,
                       hz(ch[2] + 12), 0.22))
    add_melody(ev, bpm, JOPLIN_ENTERTAINER, beat0=4 * bar, amp=0.36)
    add_melody(ev, bpm, JOPLIN_ENTERTAINER, beat0=12 * bar, amp=0.30, oct_shift=12)
    return ev, total


def gen_house_satie():
    bpm = 122.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 24
    total = bars * bar
    roots = [-14, -14, -9, -9, -11, -11, -7, -7] * 2 + [-14] * 8
    prog = [[-14, -7, -2], [-14, -7, -2], [-9, -2, 5], [-9, -2, 5],
            [-11, -4, 0], [-11, -4, 0], [-7, 0, 4], [-7, 0, 4]] * 2 + \
           [[-14, -7, -2], [-9, -2, 5], [-11, -4, 0], [-7, 0, 4]] * 2
    ev = []
    drums(ev, bpm, bars, four=True)
    offbass(ev, bpm, bars, roots, kind="offbass", amp=0.55)
    for b in range(bars):
        ch = prog[b % len(prog)]
        for e in range(4):
            ev.append(("plk", b * bar + e * beat, beat * 0.6, hz(ch[e % 3] + 12), 0.24))
    for b in range(bars):
        ch = prog[b % len(prog)]
        for semi in ch:
            ev.append(("pad", b * bar, bar * 0.98, hz(semi), 0.30))
    add_melody(ev, bpm, SATIE_GYMNOPEDIE, beat0=4 * bar, amp=0.36)
    add_melody(ev, bpm, SATIE_GYMNOPEDIE, beat0=14 * bar, amp=0.30, oct_shift=12, kind="plk")
    return ev, total


def gen_rallyhouse_beethoven():
    bpm = 128.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 20
    total = bars * bar
    roots = [-14, -14, -9, -9, -7, -7, -12, -12] * 2 + [-14] * 4
    prog = [[-14, -7, -2], [-14, -7, -2], [-9, -2, 2], [-9, -2, 2],
            [-7, 0, 4], [-7, 0, 4], [-12, -5, 0], [-12, -5, 0]] * 2 + \
           [[-14, -7, -2], [-9, -2, 2], [-7, 0, 4], [-12, -5, 0]] * 2
    ev = []
    drums(ev, bpm, bars, four=True)
    offbass(ev, bpm, bars, roots, kind="offbass", amp=0.6)
    arp_chords(ev, bpm, bars, prog, reps=2)
    add_melody(ev, bpm, BEETHOVEN_ODA, beat0=4 * bar, amp=0.38)
    add_melody(ev, bpm, BEETHOVEN_ODA, beat0=12 * bar, amp=0.30, oct_shift=12, kind="plk")
    return ev, total


if __name__ == "__main__":
    piezas = (
        ("gen_eurobeat_grieg.wav", gen_eurobeat_grieg, "eurobeat"),
        ("gen_jrave_vivaldi.wav", gen_jrave_vivaldi, "j-rave"),
        ("gen_phonk_mozart.wav", gen_phonk_mozart, "phonk"),
        ("gen_funk_joplin.wav", gen_funk_joplin, "funk"),
        ("gen_house_satie.wav", gen_house_satie, "house"),
        ("gen_rallyhouse_beethoven.wav", gen_rallyhouse_beethoven, "rally house"),
    )
    print("%-28s %-11s %6s %6s %6s %8s" % ("fichero", "genero", "dur", "pico", "RMS", "costura"))
    for name, fn, gen in piezas:
        ev, total = fn()
        data, peak, rms, seam = render(ev, total)
        save_wav(name, data)
        print("%-28s %-11s %5.1fs %6.3f %6.3f %8.5f" % (name, gen, total, peak, rms, seam))
