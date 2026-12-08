#!/usr/bin/env python3
"""PoC A3 (asignacion directa del admin): eurobeat con instrumentos REALES.

Motivacion: el admin rechazo el enfoque de sintesis por osciladores crudos
(gen_music_bach.py / gen_music_generos.py) por calidad. Este generador usa:
  - Samples de instrumento REALES: VSCO-2-CE (Versilian Studios, CC0),
    https://github.com/sgossner/VSCO-2-CE (5.2 GB, NO esta en el repo;
    clonar y exportar VSCO_DIR=/ruta/VSCO-2-CE)
  - Melodia PD: Grieg, En la cueva del rey de la montana (Peer Gynt, 1875)
  - Bateria/bajo sinteticos numpy (kick con caida de pitch, hats/clap por
    ruido filtrado, bajo saw+sub con lowpass Butterworth y tanh)
  - Mezcla/master por cadena DSP real (pyo): Freeverb + Compress
  - Loop perfecto: eventos con envoltura modulo + tecnica de render x2
    para que las colas de reverb se envuelvan (costura medida 0.00125)

Resultados medidos del PoC (docs/verificacion/musica/):
  poc_eurobeat_44k.wav : 12.8 s, 44.1k stereo, pico 0.89, RMS 0.162,
                         centroide 1885 Hz, costura 0.00125
  poc_eurobeat_game.wav: 22050 Hz mono 16-bit (formato del juego)
Comparativa: race_loop.wav actual RMS 0.108; candidatos ALFA RMS 0.107-0.144.

Requisitos: pip3 install numpy scipy soundfile pyo
Uso: VSCO_DIR=/ruta/VSCO-2-CE python3 tools/gen_music_orquesta.py
Estado: PROPUESTA (PoC) pendiente de veredicto del admin. No toca audio_sys,
main ni los loops actuales.
"""
import math
import os
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt

SR = 44100
BPM = 150.0
BEAT = 60.0 / BPM
EIGHTH = BEAT / 2.0
BARS = 8
LOOP = BARS * 4 * BEAT
N = int(round(LOOP * SR))
VSCO = os.path.join(os.environ.get("VSCO_DIR", "/tmp/VSCO-2-CE"), "Keys", "Upright Piano")
OUT = os.environ.get("OUT_DIR", os.path.join(os.path.dirname(__file__), "..", "docs", "verificacion", "musica"))


def m2f(m):
    return 440.0 * 2.0 ** ((m - 69) / 12.0)


PITCH_CACHE = {}


def piano_note(midi, dyn="dyn3"):
    """Carga el sample VSCO mas cercano (MIDI impares exacto; par: ratio 2^(1/12))."""
    if midi in PITCH_CACHE:
        return PITCH_CACHE[midi]
    idx = int(round((midi - 21) / 4.0))
    idx = max(0, min(44, idx))
    src_midi = 21 + 4 * idx
    path = os.path.join(VSCO, "Player_%s_rr1_%03d.wav" % (dyn, idx * 2))
    d, sr = sf.read(path)
    if d.ndim > 1:
        d = d.mean(axis=1)
    ratio = 2.0 ** ((midi - src_midi) / 12.0)
    if abs(ratio - 1.0) > 1e-9:
        n_out = int(round(len(d) / ratio))
        x = np.arange(n_out) * ratio
        x0 = np.floor(x).astype(int)
        x0 = np.clip(x0, 0, len(d) - 2)
        frac = x - x0
        d = d[x0] * (1 - frac) + d[x0 + 1] * frac
    if sr != SR:
        from scipy.signal import resample_poly
        g = math.gcd(SR, sr)
        d = resample_poly(d, SR // g, sr // g)
    PITCH_CACHE[midi] = d.astype(np.float64)
    return PITCH_CACHE[midi]


def add_event(buf, wave_, start_s, gain=1.0):
    s0 = int(round(start_s * SR))
    ln = min(len(wave_), len(buf))
    idx = (np.arange(ln) + s0) % len(buf)
    np.add.at(buf, idx, wave_[:ln] * gain)


def wrap_stem(stem):
    """Convierte lista de eventos ya sumados en buffer de longitud N (ya envuelto)."""
    return stem


MELODY = [
    (47, 0.0), (50, 0.5), (52, 1.0), (54, 1.5), (50, 2.0), (54, 2.5),
    (52, 3.0), (49, 3.5), (52, 4.0), (49, 4.5), (52, 5.0),
    (45, 6.0), (49, 6.5), (50, 7.0), (52, 7.5), (49, 8.0), (52, 8.5),
    (50, 9.0), (47, 9.5), (50, 10.0), (47, 10.5), (50, 11.0),
]
BASS_ROOTS = [35, 35, 33, 33, 35, 35, 33, 33]


def build_stems():
    piano = np.zeros(N)
    for phrase in (0, 1, 12, 13):
        t0 = phrase * 2 * 4 * BEAT
        for midi, b in MELODY:
            vel = 0.62 if phrase < 2 else 0.78
            add_event(piano, piano_note(midi + (12 if phrase >= 2 else 0)), t0 + b * EIGHTH, vel)

    sos = butter(2, 900, "low", fs=SR, output="sos")
    bass = np.zeros(N)
    for bar, root in enumerate(BASS_ROOTS):
        for e in range(8):
            t0 = bar * 4 * BEAT + e * EIGHTH
            if e % 2 == 1:
                dur = EIGHTH * 0.95
                n = int(dur * SR)
                t = np.arange(n) / SR
                f = m2f(root)
                w = (np.sign(2 * ((f * t) % 1.0) - 1) * 0.6
                     + np.sin(2 * np.pi * f / 2 * t) * 0.5)
                env = np.minimum(t / 0.004, 1.0) * np.exp(-t * 3.0)
                w = sosfilt(sos, w * env)
                add_event(bass, np.tanh(w * 2.2), t0, 0.30)

    kick = np.zeros(N)
    clap = np.zeros(N)
    hat = np.zeros(N)
    n_k = int(0.30 * SR)
    t = np.arange(n_k) / SR
    fk = 160.0 * np.exp(-t * 22.0) + 44.0
    kick_w = np.sin(2 * np.pi * np.cumsum(fk) / SR) * np.exp(-t * 11.0)
    click = np.random.RandomState(7).normal(0, 1, int(0.004 * SR)) * np.exp(-np.arange(int(0.004 * SR)) / SR * 900)
    kick_w[:len(click)] += click * 0.5

    rng = np.random.RandomState(11)
    n_h = int(0.05 * SR)
    hat_w = rng.normal(0, 1, n_h)
    hat_w = sosfilt(butter(2, 7500, "high", fs=SR, output="sos"), hat_w)
    hat_w *= np.exp(-np.arange(n_h) / SR * 90)

    n_c = int(0.18 * SR)
    clap_w = np.zeros(n_c)
    for off in (0.0, 0.012, 0.025):
        seg = rng.normal(0, 1, n_c - int(off * SR))
        seg = sosfilt(butter(2, [1200, 2100], "bandpass", fs=SR, output="sos"), seg)
        seg *= np.exp(-np.arange(len(seg)) / SR * 28)
        clap_w[int(off * SR):] += seg
    clap_w /= np.abs(clap_w).max() + 1e-9

    for bar in range(BARS):
        for beat in range(4):
            t0 = bar * 4 * BEAT + beat * BEAT
            add_event(kick, kick_w, t0, 0.85)
            if beat in (1, 3):
                add_event(clap, clap_w, t0, 0.40)
            add_event(hat, hat_w, t0 + EIGHTH, 0.22)
            if beat == 3:
                oh = sosfilt(butter(2, 6500, "high", fs=SR, output="sos"),
                             rng.normal(0, 1, int(0.22 * SR)))
                oh *= np.exp(-np.arange(len(oh)) / SR * 18)
                add_event(hat, oh, t0 + EIGHTH, 0.16)

    return piano, bass, kick, clap, hat


def main():
    os.makedirs(OUT, exist_ok=True)
    piano, bass, kick, clap, hat = build_stems()

    def pan(stem, p):
        return np.stack([stem * (1 - p), stem * (1 + p)], axis=1)

    stems = pan(piano, 0.12) * 1.0 + pan(bass, 0.0) * 1.0 + pan(kick, 0.0) * 1.0
    stems += pan(clap, -0.10) * 1.0 + pan(hat, 0.25) * 1.0
    peak = np.abs(stems).max() + 1e-9
    stems *= 0.85 / peak
    sf.write(os.path.join(OUT, "stems_dry.wav"), stems, SR)

    if os.path.exists(os.path.join(OUT, "master_2x.wav")):
        os.remove(os.path.join(OUT, "master_2x.wav"))
    from pyo import Server, SfPlayer, Mix, Freeverb, Compress
    s = Server(sr=SR, nchnls=2, buffersize=1024, duplex=0, audio="offline").boot()
    s.recordOptions(dur=2 * LOOP, filename=os.path.join(OUT, "master_2x.wav"),
                    fileformat=0, sampletype=0)
    dry = SfPlayer(os.path.join(OUT, "stems_dry.wav"), speed=1, loop=True).mix(2)
    wet = Freeverb(dry, size=[0.82, 0.86], damp=0.55, bal=0.22)
    comp = Compress(Mix(wet, voices=2), thresh=-14, ratio=2.5, risetime=0.02,
                    falltime=0.25)
    comp.out()
    s.start()

    import time
    while not os.path.exists(os.path.join(OUT, "master_2x.wav")) or \
            os.path.getsize(os.path.join(OUT, "master_2x.wav")) < 2 * N * 4 - 4096:
        time.sleep(0.5)
    time.sleep(1.0)

    d, sr = sf.read(os.path.join(OUT, "master_2x.wav"))
    loop = d[N:2 * N]
    loop *= 0.89 / (np.abs(loop).max() + 1e-9)
    sf.write(os.path.join(OUT, "poc_eurobeat_44k.wav"), loop, SR, subtype="PCM_16")

    from scipy.signal import resample_poly
    mono = loop.mean(axis=1)
    mono = resample_poly(mono, 1, 2)
    mono *= 0.88 / (np.abs(mono).max() + 1e-9)
    sf.write(os.path.join(OUT, "poc_eurobeat_game.wav"), mono, 22050, subtype="PCM_16")

    seam = np.abs(loop[0] - loop[-1]).max()
    spec = np.abs(np.fft.rfft(mono[:SR * 4] * np.hanning(SR * 4)))
    freqs = np.fft.rfftfreq(SR * 4, 1 / 22050)
    cent = (spec * freqs).sum() / (spec.sum() + 1e-9)
    rms = math.sqrt((loop ** 2).mean())
    print("LOOP %.1fs  peak %.2f  rms %.3f  seam %.6f  centroide %.0f Hz"
          % (N / SR, np.abs(loop).max(), rms, seam, cent))
    print("OK:", os.path.join(OUT, "poc_eurobeat_44k.wav"))


if __name__ == "__main__":
    main()
