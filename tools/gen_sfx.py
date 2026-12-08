#!/usr/bin/env python3
"""A5 (orden 2026-12-07b): SFX de juego procedurales.

Genera en assets/audio/sfx/ (mono 22050 Hz 16-bit):
  skid_loop.wav   - derrape (ruido filtrado + chirrido tonal), loop perfecto
  wind_loop.wav   - viento (ruido paso-banda lento), loop perfecto
  rain_loop.wav   - lluvia (gotas + cauda), loop perfecto
  crash_1/2/3.wav - choques (golpe metalico + cauda), one-shot

Los loops son PERFECTOS por construccion periodica: el ruido usa una
semilla por muestra con indice modulo n y el filtrado es circular
(pases con envoltura), asi la costura es continua por diseño.

Uso: python3 tools/gen_sfx.py
"""
import math
import os
import struct
import wave

SR = 22050
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "audio", "sfx")


def hash01(i):
    h = (i * 2654435761) & 0xFFFFFFFF
    h ^= h >> 13
    h = (h * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFFFF) / float(0xFFFFFF)


def noise(n, seed=1):
    return [hash01(i * 7 + seed * 131) * 2.0 - 1.0 for i in range(n)]


def circular_smooth(x, passes, radius):
    n = len(x)
    for _ in range(passes):
        y = [0.0] * n
        for i in range(n):
            acc = 0.0
            for k in range(-radius, radius + 1):
                acc += x[(i + k) % n]
            y[i] = acc / (2 * radius + 1)
        x = y
    return x


def save_wav(name, data, loop_stats=False):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data)
    n = len(data) // 2
    print("generado", os.path.normpath(path), "%.2f s" % (n / SR))


def pack(buf):
    peak = max(1e-9, max(abs(v) for v in buf))
    k = min(1.0, 0.89 / peak)
    return b"".join(struct.pack("<h", int(max(-1.0, min(1.0, v * k)) * 32000))
                    for v in buf)


def gen_skid():
    dur = 1.2
    n = int(dur * SR)
    src = noise(n, seed=3)
    x = circular_smooth(src, 2, 2)
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        chirp = 900.0 + 250.0 * math.sin(2 * math.pi * 7.3 * t)
        v = math.sin(2 * math.pi * chirp * t) * 0.35
        v += x[i] * 0.55
        trem = 0.75 + 0.25 * math.sin(2 * math.pi * 23.0 * t)
        out[i] = v * trem
    save_wav("skid_loop.wav", pack(out))


def gen_wind():
    dur = 2.5
    n = int(dur * SR)
    src = noise(n, seed=7)
    x = circular_smooth(src, 3, 14)
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        lfo = 0.7 + 0.3 * math.sin(2 * math.pi * 0.4 * t + 1.1)
        out[i] = x[i] * 0.8 * lfo
    save_wav("wind_loop.wav", pack(out))


def gen_rain():
    dur = 3.0
    n = int(dur * SR)
    src = noise(n, seed=11)
    hiss = circular_smooth(src, 1, 1)
    drops = [0.0] * n
    for g in range(n // 900):
        p = int(hash01(g * 91 + 5) * n)
        amp = 0.25 + 0.55 * hash01(g * 37 + 9)
        for k in range(220):
            t = k / SR
            envd = math.exp(-t * 60.0)
            drops[(p + k) % n] += math.sin(2 * math.pi * (1400 + 800 * hash01(g)) * t) * amp * envd
    out = [hiss[i] * 0.30 + drops[i] for i in range(n)]
    save_wav("rain_loop.wav", pack(out))


def gen_crash(tag, seed, body_hz):
    dur = 0.55
    n = int(dur * SR)
    src = noise(n, seed=seed)
    x = circular_smooth(src, 1, 1)
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        impact = math.exp(-t * 34.0)
        ring = math.sin(2 * math.pi * body_hz * t) * math.exp(-t * 16.0)
        rumble = x[i] * math.exp(-t * 11.0)
        clank = 0.0
        if t < 0.09:
            fm = body_hz * 2.7
            clank = math.sin(2 * math.pi * fm * t) * math.exp(-t * 42.0) * 0.7
        out[i] = impact * 0.9 + ring * 0.35 + rumble * 0.6 + clank
    save_wav("crash_%s.wav" % tag, pack(out))


if __name__ == "__main__":
    gen_skid()
    gen_wind()
    gen_rain()
    gen_crash("1", 21, 320.0)
    gen_crash("2", 33, 260.0)
    gen_crash("3", 47, 410.0)
