#!/usr/bin/env python3
"""Auditoria tecnica de la musica (A1/#18): para cada WAV estereo
   - pico y clipping (muestras a >= 0.999 del rango)
   - RMS global y por tercios (para ver las secciones de la pieza)
   - discontinuidad en la costura del loop (max |delta| entre la ultima
     y la primera muestra, comparada con el percentil 99.9 de deltas)
   Uso: python3 tools/audit_music.py [archivos...]
"""
import sys
import wave
import struct


def load(path):
    with wave.open(path, "rb") as w:
        n = w.getnframes()
        ch = w.getnchannels()
        sr = w.getframerate()
        raw = w.readframes(n)
    data = struct.unpack("<%dh" % (n * ch), raw)
    L = data[0::ch]
    R = data[1::ch] if ch > 1 else L
    return L, R, sr


def stats(x):
    peak = max(abs(v) for v in x) / 32768.0
    clip = sum(1 for v in x if abs(v) >= 32440)  # ~0.99
    sq = sum((v / 32768.0) ** 2 for v in x) / len(x)
    return peak, clip, sq ** 0.5


def seam(x):
    deltas = [abs(x[(i + 1) % len(x)] - x[i]) for i in range(0, len(x), 7)]
    deltas.sort()
    p999 = deltas[int(len(deltas) * 0.999)]
    wrap = abs(x[0] - x[-1])
    return wrap, p999


def rms_window(x, a, b):
    seg = x[a:b]
    sq = sum((v / 32768.0) ** 2 for v in seg) / max(1, len(seg))
    return sq ** 0.5


def main():
    files = sys.argv[1:] or ["assets/audio/menu_loop.wav", "assets/audio/race_loop.wav"]
    ok = True
    for f in files:
        L, R, sr = load(f)
        n = len(L)
        peak, clip, rms = stats(L + R)
        wrap, p999 = seam(L)
        thirds = [rms_window(L, i * n // 3, (i + 1) * n // 3) for i in range(3)]
        dur = n / sr
        print("%s: %.1f s %d Hz" % (f, dur, sr))
        print("  pico=%.3f  clip=%d  RMS=%.3f" % (peak, clip, RMS if False else rms))
        print("  RMS tercios: %.3f / %.3f / %.3f" % tuple(thirds))
        print("  costura: wrap=%.1f vs p99.9=%.1f (ratio %.2f)" % (wrap, p999, wrap / max(1.0, p999)))
        if peak > 0.995 or clip > 0:
            print("  FALLO: clipping")
            ok = False
        if wrap > max(300.0, 3.0 * p999):
            print("  FALLO: costura audible (wrap >> p99.9)")
            ok = False
    print("ok=%d" % ok)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
