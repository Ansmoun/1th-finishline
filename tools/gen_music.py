#!/usr/bin/env python3
"""A1: musica procedural para 1th-finishline (CC0, generada).

Genera dos loops WAV mono 22050 Hz 16-bit:
  assets/audio/menu_loop.wav  - synthwave lenta para menus (~19 s)
  assets/audio/race_loop.wav  - synthwave rapida para carreras (~15 s)

Uso: python3 tools/gen_music.py
"""
import math
import struct
import wave
import os

SR = 22050
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "audio")


def note_hz(semi):
    return 440.0 * (2.0 ** (semi / 12.0))


def saw(f, t):
    return 2.0 * ((f * t) % 1.0) - 1.0


def square(f, t):
    return 1.0 if (f * t) % 1.0 < 0.5 else -1.0


def env_ad(t, dur, a=0.01, d=0.15):
    if t < a:
        return t / a
    x = (t - a) / d
    return max(0.0, 1.0 - x)


def render(events, total, post=None):
    n = int(total * SR)
    buf = [0.0] * n
    for ev in events:
        inst, start, dur, f0, amp = ev
        s0 = int(start * SR)
        s1 = min(n, s0 + int(dur * SR))
        for i in range(s0, s1):
            t = (i - s0) / SR
            if inst == "bass":
                v = saw(f0, t) * 0.6 + saw(f0 * 2, t) * 0.2
                v *= env_ad(t, dur, 0.005, dur * 0.9)
            elif inst == "pad":
                v = (math.sin(2 * math.pi * f0 * t) * 0.5
                     + math.sin(2 * math.pi * f0 * 1.005 * t) * 0.3
                     + math.sin(2 * math.pi * f0 * 2 * t) * 0.15)
                v *= env_ad(t, dur, 0.4, dur) * 0.5
            elif inst == "lead":
                v = square(f0, t) * 0.35 + saw(f0, t) * 0.25
                v *= env_ad(t, dur, 0.01, dur * 0.5)
            elif inst == "kick":
                f = 120.0 * math.exp(-t * 22.0) + 42.0
                ph = 2 * math.pi * f * t
                v = math.sin(ph) * env_ad(t, dur, 0.002, 0.12)
            elif inst == "hat":
                v = ((i * 2654435761 % 1024) / 512.0 - 1.0) * env_ad(t, dur, 0.001, 0.045) * 0.35
            elif inst == "snare":
                v = (((i * 40503 + 911) % 2048) / 1024.0 - 1.0) * env_ad(t, dur, 0.001, 0.09) * 0.7
                v += math.sin(2 * math.pi * 190.0 * t) * env_ad(t, dur, 0.001, 0.05) * 0.3
            else:
                v = 0.0
            buf[i] += v * amp
    if post:
        buf = post(buf)
    peak = max(1e-9, max(abs(v) for v in buf))
    k = min(1.0, 0.82 / peak)
    data = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, v * k)) * 32000)) for v in buf)
    return data


def save_wav(name, data):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data)
    print("generado", os.path.normpath(path), len(data) // 2 // SR, "s")


def make_menu():
    bpm = 96.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 8
    total = bar * bars
    chords = [(-5, -1, 2), (-3, 1, 4), (-7, -3, 0), (-1, 3, 6)]  # Am F C G-ish
    ev = []
    for b in range(bars):
        root = chords[b % 4]
        t0 = b * bar
        for s in root:
            ev.append(("pad", t0, bar, note_hz(s + 12), 0.30))
        ev.append(("bass", t0, beat * 1.6, note_hz(root[0]), 0.5))
        ev.append(("bass", t0 + beat * 2, beat * 1.6, note_hz(root[0]), 0.42))
        ev.append(("kick", t0, 0.3, 0, 0.8))
        ev.append(("kick", t0 + beat * 2, 0.3, 0, 0.8))
        ev.append(("snare", t0 + beat, 0.2, 0, 0.5))
        ev.append(("snare", t0 + beat * 3, 0.2, 0, 0.5))
        for e in range(8):
            ev.append(("hat", t0 + e * beat * 0.5, 0.06, 0, 0.5))
        if b % 2 == 1:
            mel = [7, 10, 12, 10, 7, 5, 3, 2]
            for e, m in enumerate(mel):
                ev.append(("lead", t0 + e * beat * 0.5, beat * 0.55, note_hz(m + 12), 0.30))

    def post(buf):
        return buf

    save_wav("menu_loop.wav", render(ev, total, post))


def make_race():
    bpm = 128.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 8
    total = bar * bars
    roots = [-5, -5, -1, -1, -3, -3, 2, 2]
    ev = []
    for b in range(bars):
        root = roots[b % 8]
        t0 = b * bar
        for e in range(4):
            ev.append(("kick", t0 + e * beat, 0.25, 0, 0.95))
            ev.append(("hat", t0 + e * beat + beat * 0.5, 0.05, 0, 0.7))
        ev.append(("snare", t0 + beat, 0.18, 0, 0.6))
        ev.append(("snare", t0 + beat * 3, 0.18, 0, 0.6))
        for e in range(8):
            ev.append(("bass", t0 + e * beat * 0.5, beat * 0.42,
                       note_hz(root if e % 2 == 0 else root + 12), 0.55))
        arp = [root + 12, root + 16, root + 19, root + 16]
        for e in range(16):
            ev.append(("lead", t0 + e * beat * 0.25, beat * 0.22,
                       note_hz(arp[e % 4] + 12), 0.22))
    save_wav("race_loop.wav", render(ev, total))


if __name__ == "__main__":
    make_menu()
    make_race()
