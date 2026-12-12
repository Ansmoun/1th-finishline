#!/usr/bin/env python3
"""Ingesta de pistas de Dova-Syndrome (BRAVO 2026-12-12).

Reconstruye el flujo de las piezas A2 (docs/verificacion/musica/README.md):
MP3 original descargado de la pagina de la pieza (fuente de la licencia,
guardada en docs/verificacion/musica/) -> extracto de 90 s con crossfade
de loop -> WAV mono 22050 Hz 16-bit en assets/audio/.

Salidas (2026-12-12, barrido eurobeat/J-rock 150-180 BPM):
  race_kabuki_dancing.wav  - dova_3376 歌舞伎ダンシング (160 BPM, 山口 壮)
  race_otokomatsuri.wav    - dova_5599 漢祭り       (170 BPM, 山口 壮)
  race_kazekiri.wav        - dova_6917 風切         (150 BPM, ゆうり)

El catalogo NO se activa aqui: la rotacion vive en main.c (territorio
ALFA); ver ia-read/ENTREGA para el patch sugerido.

  python3 tools/ingesta_dova.py
"""
import os
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly, butter, sosfilt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_DIR = "/tmp/dova"
OUT_DIR = os.path.join(ROOT, "assets", "audio")
VERIF_DIR = os.path.join(ROOT, "docs", "verificacion", "musica")
SR_OUT = 22050
LOOP_S = 90.0
XFADE_S = 3.0


def load_mono(path):
    data, sr = sf.read(path, always_2d=True)
    mono = data.mean(axis=1)
    return mono.astype(np.float64), sr


def bpm_estimate(mono, sr):
    hop = 512
    n = len(mono) // hop
    if n < 64:
        return 0.0
    frames = mono[: n * hop].reshape(n, hop)
    energy = np.sqrt((frames ** 2).mean(axis=1))
    d = np.diff(energy)
    onset = np.maximum(d, 0.0)
    onset -= onset.mean()
    spec = np.abs(np.fft.rfft(onset))
    freqs = np.fft.rfftfreq(len(onset), d=hop / sr)
    band = (freqs >= 1.0) & (freqs <= 4.0)
    if not band.any():
        return 0.0
    k = np.argmax(spec * band)
    return float(freqs[k] * 60.0)


def loudness_ok(mono, sr):
    rms = np.sqrt((mono ** 2).mean())
    peak = np.abs(mono).max()
    return rms, peak


def make_loop(mono, sr):
    """Extracto de LOOP_S s desde el primer cruce de energia alta,
    resample a SR_OUT, crossfade de XFADE_S s para loop seamless."""
    xf = int(XFADE_S * sr)
    target = int(LOOP_S * sr) + xf
    if len(mono) <= target + sr:
        start = 0
    else:
        hop = 4096
        n = len(mono) // hop
        e = np.sqrt((mono[: n * hop].reshape(n, hop) ** 2).mean(axis=1))
        thr = e.max() * 0.35
        idx = np.argmax(e > thr)
        start = int(idx * hop)
        start = min(start, len(mono) - target - sr)
    seg = mono[start:start + target]
    sos = butter(4, 16000 / (sr / 2), btype="low", output="sos")
    seg = sosfilt(sos, seg)
    g = np.gcd(SR_OUT, sr)
    seg = resample_poly(seg, SR_OUT // g, sr // g)
    x = int(XFADE_S * SR_OUT)
    body = seg[:-x]
    tail = seg[-x:]
    fade = np.linspace(0.0, 1.0, x)
    loop = body.copy()
    loop[:x] = tail * (1.0 - fade) + body[:x] * fade
    peak = np.abs(loop).max()
    if peak > 0.98:
        loop *= 0.98 / peak
    return loop


def main():
    jobs = (
        ("dova_3376.mp3", "race_kabuki_dancing.wav",
         "candidato_dova_3376_kabuki_dancing.mp3"),
        ("dova_5599.mp3", "race_otokomatsuri.wav",
         "candidato_dova_5599_otokomatsuri.mp3"),
    )
    for src, out_name, verif in jobs:
        mp3 = os.path.join(SRC_DIR, src)
        if not os.path.exists(mp3):
            print("OMIT %s (sin fuente)" % src)
            continue
        data, sr = load_mono(mp3)
        dur = len(data) / sr
        bpm = bpm_estimate(data, sr)
        rms, peak = loudness_ok(data, sr)
        loop = make_loop(data, sr)
        lrms = np.sqrt((loop ** 2).mean())
        if lrms > 0:
            loop *= min(0.85 / lrms, 2.5)
        peak = np.abs(loop).max()
        if peak > 0.98:
            loop *= 0.98 / peak
        out = os.path.join(OUT_DIR, out_name)
        sf.write(out, loop.astype(np.float32), SR_OUT, subtype="PCM_16")
        lsr = len(loop) / SR_OUT
        print("DOVA %s -> %s  src=%.1fs bpm=%.0f rms=%.2f pk=%.2f | "
              "loop=%.3fs rms=%.2f pk=%.2f" % (
                  verif, out_name, dur, bpm, rms, peak, lsr,
                  np.sqrt((loop ** 2).mean()), np.abs(loop).max()))
        dst = os.path.join(VERIF_DIR, verif)
        if not os.path.exists(dst):
            import shutil
            shutil.copy(mp3, dst)
            print("   original guardado en docs/verificacion/musica/%s" % verif)
    print("INGESTA_DOVA_OK")


if __name__ == "__main__":
    main()
