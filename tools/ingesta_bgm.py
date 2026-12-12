#!/usr/bin/env python3
"""Ingesta de piezas web (OpenTracks ex DOVA-SYNDROME, Amacha) al catalogo A2.

Patron de adaptacion identico al de las piezas OGA (docs/verificacion/
musica/README.md): mezcla a mono, remuestreo a 22050 Hz, recorte
alineado a compas dentro de 90-120 s, costura cola->pre-roll con
ventana coseno elevado (f = 1.2 s), normalizacion RMS a -15 dBFS con
limitador de pico a -0.7 dBFS, salida WAV 16-bit.

Dos modos de costura:
  --loop-a/--loop-t  puntos de loop declarados por el autor: corte
                     directo en esos puntos (sin crossfade), la
                     continuidad es inherente al bucle natural.
  por defecto        busqueda de A en multiplos de compas (4 beats)
                     con score min(energia region, 2.5*energia pre-roll)
                     y costura pre-roll de 1.2 s.

Verificacion: tools/verifica_loops.py (RMS de costura vs interior y
salto de muestra). El veredicto estetico es del admin.

Uso:
  python3 tools/ingesta_bgm.py ENTRADA.mp3 SALIDA.wav [--loop-a S --loop-t S]
  python3 tools/ingesta_bgm.py --probe SALIDA.wav   (sonda de costura)
"""
import argparse
import sys
import wave

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

SR = 22050
SEG = 2205  # 100 ms
F = 1.2     # pre-roll de costura (s)


def load_mono(path):
    y, sr = sf.read(path, dtype="float32")
    if y.ndim > 1:
        y = y.mean(1)
    return y, sr


def resample(y, sr):
    if sr == SR:
        return y
    g = np.gcd(sr, SR)
    return resample_poly(y, SR // g, sr // g).astype(np.float32)


def bpm_est(y, sr):
    win = int(sr * 0.05)
    n = len(y) // win
    e = np.abs(y[:n * win].reshape(n, win)).mean(1)
    d = np.maximum(np.diff(e), 0.0)
    d -= d.mean()
    ac = np.correlate(d, d, "full")[len(d) - 1:]
    fps = sr / win
    lo, hi = int(fps * 60 / 200), int(fps * 60 / 70)
    lag = ac[lo:hi].argmax() + lo
    return 60.0 * fps / lag


def pick_start(y, bpm, t_min, t_max):
    """A en multiplo de compas; score = min(energia region, 2.5*pre-roll)."""
    bar = 4.0 * 60.0 / bpm
    a0 = max(bar, t_min)
    best, best_s = None, -1.0
    a = a0
    while a < t_max:
        i = int(a * SR)
        j = int((a + 5.0) * SR)
        p = int((a - F) * SR)
        if j >= len(y) or p < 0:
            break
        er = float(np.sqrt(np.mean(y[i:j] ** 2)))
        ep = float(np.sqrt(np.mean(y[p:i] ** 2)))
        s = min(er, 2.5 * ep)
        if s > best_s:
            best_s, best = s, a
        a += bar
    return best


def stitch(y, a, t, f=F):
    """Cola mezclada con el pre-roll (ventana coseno elevado).

    S[0:f] = x[A-f:A]; S[f:L-f] = x[A:A+T-f]; S[L-f:L] mezcla de
    x[A+T-f:A+T] (peso 1->0) y x[A-f:A] (peso 0->1). Al dar la vuelta,
    S[L-1] ~ x[A-1] sigue en S[0] ~ x[A-f]: forma de onda continua.
    """
    i = int(round(a * SR))
    n = int(round(t * SR))
    nf = int(round(f * SR))
    body = y[i:i + n]
    pre = y[i - nf:i]
    tail = y[i + n - nf:i + n]
    w = 0.5 * (1.0 + np.cos(np.linspace(0.0, np.pi, nf))).astype(np.float32)
    out = np.empty(n, dtype=np.float32)
    out[:nf] = pre
    out[nf:] = body[nf:]
    out[n - nf:] = tail * w + pre * (1.0 - w)
    return out


def master(y):
    rms = float(np.sqrt(np.mean(y ** 2))) + 1e-12
    y = y * (10 ** (-15.0 / 20.0) / rms)
    peak = float(np.abs(y).max()) + 1e-12
    lim = 10 ** (-0.7 / 20.0)
    if peak > lim:
        y = y * (lim / peak)
    return y


def write16(path, y):
    sf.write(path, y, SR, subtype="PCM_16")
    w = wave.open(path, "rb")
    assert w.getframerate() == SR and w.getnchannels() == 1 and w.getsampwidth() == 2
    w.close()


def probe(y):
    rms_seam = 0.5 * (np.sqrt(np.mean(y[-SEG:] ** 2)) + np.sqrt(np.mean(y[:SEG] ** 2)))
    nw = len(y) // SEG
    rms_all = np.array([np.sqrt(np.mean(y[i * SEG:(i + 1) * SEG] ** 2)) for i in range(nw)])
    interior = float(np.median(rms_all)) + 1e-12
    ratio = rms_seam / interior
    jump = abs(float(y[-1]) - float(y[0])) / (np.sqrt(np.mean(y ** 2)) + 1e-12)
    ok = 0.5 <= ratio <= 2.0 and jump < 3.0
    return ok, ratio, jump


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("entrada")
    ap.add_argument("salida")
    ap.add_argument("--loop-a", type=float, default=None)
    ap.add_argument("--loop-t", type=float, default=None)
    ap.add_argument("--t-min", type=float, default=15.0)
    ap.add_argument("--t-max", type=float, default=25.0)
    args = ap.parse_args()

    y, sr = load_mono(args.entrada)
    y = resample(y, sr)
    dur = len(y) / SR
    bpm = bpm_est(y, sr)
    print(f"fuente {dur:.1f}s sr={sr} bpm~{bpm:.1f}")

    if args.loop_a is not None:
        a, t = args.loop_a, args.loop_t
        out = y[int(round(a * SR)):int(round((a + t) * SR))]
        modo = f"loop autor A={a} T={t}"
    else:
        t = min(90.0, dur - args.t_max)
        a = pick_start(y, bpm, args.t_min, args.t_max)
        out = stitch(y, a, t)
        modo = f"pre-roll A={a:.2f} T={t:.1f}"
    out = master(out)
    ok, ratio, jump = probe(out)
    write16(args.salida, out)
    print(f"{args.salida}: {modo} | {len(out)/SR:.1f}s | "
          f"ratio_costura={ratio:.2f} salto={jump:.2f} -> {'OK' if ok else 'FAIL'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
