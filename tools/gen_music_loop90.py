#!/usr/bin/env python3
"""A3 (asignacion admin): cancion eurobeat de 1:30 pensada para LOOP.

Teoria aplicada:
  - Tonalidad: Si menor natural (Bm: B D F#). Progresion i-VI-III-VII
    (Bm-G-D-A); puente VI-III-VII-i; pausa iv-i-VI-VII; cierre acaba en V.
  - 160 BPM => compas = 1.5 s => 60 compases = 90.000 s exactos (loop).
  - Frases de 8 compases: antecedente (tema) + consecuente (secuencia un
    tono abajo) + cadencia a la tonica. Tema semilla: Grieg, En la cueva
    del rey de la montana (PD, 1875), encaja en 4/4 sin reasentar.
  - Estructura (60 compases):
    Intro 4 | A 8 | A' 8 | Puente 8 | Pausa 8 | Build 4 | Estrofa 16 | Cierre 4
    El Cierre deja el dominante (F#-A-C#-E) abierto para que el loop tire
    de vuelta al compas 1 (continuidad musical).
  - Humanizacion determinista (±8 ms, ±15% velocidad) solo en la melodia;
    la rejilla ritmica queda mecanica.
  - Sidechain simulado: dip exponencial tras cada kick en arpegio/pad/bajo.

Instrumentos: piano upright REAL (VSCO-2-CE, CC0); bateria/bajo/arpegio/
pad/riser sinteticos (numpy); mezcla y master con DSP pyo (Freeverb +
Compress) y render x2 para que las colas envuelvan (loop perfecto).

Salida (docs/verificacion/musica/):
  loop90_eurobeat_44k.wav  - master 44.1k stereo, 90.000 s
  loop90_eurobeat_game.wav - 22050 Hz mono 16-bit (formato del juego)

Requisitos: pip3 install numpy scipy soundfile pyo
Uso: VSCO_DIR=/ruta/VSCO-2-CE python3 tools/gen_music_loop90.py
Estado: PROPUESTA pendiente de veredicto del admin. No toca audio_sys,
main ni los loops actuales.
"""
import math
import os
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt

SR = 44100
BPM = 160.0
BEAT = 60.0 / BPM
EIGHTH = BEAT / 2.0
SIXTEENTH = BEAT / 4.0
BAR = 4 * BEAT
BARS = 60
LOOP = BARS * BAR
N = int(round(LOOP * SR))
VSCO = os.path.join(os.environ.get("VSCO_DIR", "/tmp/VSCO-2-CE"), "Keys", "Upright Piano")
OUT = os.environ.get("OUT_DIR", os.path.join(os.path.dirname(__file__), "..", "docs", "verificacion", "musica"))
RNG = np.random.RandomState(20261208)


def m2f(m):
    return 440.0 * 2.0 ** ((m - 69) / 12.0)


_CACHE = {}


def piano_note(midi, dyn="dyn3"):
    """Sample VSCO mas cercano (ficheros cada 4 semitonos, midi=21+4i)."""
    idx = max(0, min(44, int(round((midi - 21) / 4.0))))
    key = (idx, dyn)
    if key not in _CACHE:
        base, sr = sf.read(os.path.join(VSCO, "Player_%s_rr1_%03d.wav" % (dyn, idx * 2)))
        if base.ndim > 1:
            base = base.mean(axis=1)
        if sr != SR:
            from scipy.signal import resample_poly
            g = math.gcd(SR, sr)
            base = resample_poly(base, SR // g, sr // g)
        _CACHE[key] = (base.astype(np.float64), 21 + 4 * idx)
    base, src = _CACHE[key]
    ratio = 2.0 ** ((midi - src) / 12.0)
    if abs(ratio - 1.0) > 1e-9:
        n_out = int(round(len(base) / ratio))
        x = np.arange(n_out) * ratio
        x0 = np.clip(np.floor(x).astype(int), 0, len(base) - 2)
        frac = x - x0
        return base[x0] * (1 - frac) + base[x0 + 1] * frac
    return base


def add_event(buf, wave_, start_s, gain=1.0, humanize=0.0):
    if humanize > 0:
        start_s += RNG.normal(0.0, humanize)
        gain *= 2.0 ** RNG.normal(0.0, 0.13)
    s0 = int(round(start_s * SR)) % len(buf)
    ln = min(len(wave_), len(buf))
    idx = (np.arange(ln) + s0) % len(buf)
    np.add.at(buf, idx, wave_[:ln] * gain)


# -------------------------------------------------- material melodico
THEME = [(59, 0.0), (62, 0.5), (64, 1.0), (66, 1.5), (62, 2.0), (66, 2.5),
         (64, 3.0), (61, 3.5), (64, 4.0), (61, 4.5), (64, 5.0)]
ANSWER = [(57, 0.0), (60, 0.5), (62, 1.0), (64, 1.5), (60, 2.0), (64, 2.5),
          (62, 3.0), (59, 3.5), (62, 4.0), (59, 4.5), (62, 5.0)]
CADENCE = [(59, 0.0), (62, 0.5), (64, 1.0), (66, 1.5), (69, 2.0), (71, 2.5),
           (73, 3.0), (74, 3.5), (71, 4.0), (66, 4.5), (71, 5.0), (69, 5.5),
           (66, 6.0), (62, 6.5), (59, 7.0)]
LIFT = [(62, 0.0), (66, 0.5), (67, 1.0), (69, 1.5), (66, 2.0), (69, 2.5),
        (67, 3.0), (64, 3.5), (67, 4.0), (64, 4.5), (67, 5.0),
        (71, 6.0), (73, 6.5), (74, 7.0), (73, 7.5), (71, 8.0), (73, 8.5),
        (74, 9.0), (73, 9.5), (71, 10.0), (69, 10.5), (71, 11.0), (73, 11.5),
        (74, 12.0), (76, 12.5), (78, 13.0), (81, 13.5), (78, 14.0),
        (81, 14.5), (81, 15.0), (81, 15.5)]
OUTRO = [(71, 0.0), (66, 1.0), (62, 2.0), (66, 3.0),
         (66, 4.0), (69, 4.5), (73, 5.0), (76, 5.5),
         (78, 6.0), (76, 6.25), (73, 6.5), (69, 6.75)]
PERIOD = [THEME, ANSWER, THEME, CADENCE]


# ------------------------------------------------------------- secciones
SEC = [("intro", 0, 4), ("A", 4, 8), ("A2", 12, 8), ("puente", 20, 8),
       ("pausa", 28, 8), ("build", 36, 4), ("drop", 40, 16), ("cierre", 56, 4)]
SEC_BAR = {}
for _name, _s, _ln in SEC:
    for _b in range(_s, _s + _ln):
        SEC_BAR[_b] = (_name, _b - _s)


def section(bar):
    return SEC_BAR[bar]


PROG_A = [47, 43, 50, 45]
PROG_B = [43, 50, 45, 47]
PROG_BRK = [52, 47, 43, 45]
PROG_OUT = [47, 43, 50, 54]
TRIADS = {47: [59, 63, 66], 43: [55, 59, 62], 50: [54, 57, 62],
          45: [57, 61, 64], 52: [55, 59, 64], 54: [59, 63, 66]}


def chord_at_bar(bar):
    name, k = section(bar)
    if name in ("A", "A2"):
        return PROG_A[k // 2 % 4]
    if name == "puente":
        return PROG_B[k // 2 % 4]
    if name == "pausa":
        return PROG_BRK[k // 2 % 4]
    if name == "build":
        return [47, 43, 50, 45][k % 4]
    if name == "drop":
        return PROG_A[k // 2 % 4]
    if name == "cierre":
        return PROG_OUT[k]
    return 47


# ------------------------------------------------------------------ stems
def build_stems():
    mel = np.zeros(N)
    harm = np.zeros(N)
    pad = np.zeros(N)
    arp = np.zeros(N)
    bass = np.zeros(N)
    kick = np.zeros(N)
    snr = np.zeros(N)
    hat = np.zeros(N)
    ride = np.zeros(N)
    riser = np.zeros(N)
    kick_times = []

    n_k = int(0.30 * SR)
    t = np.arange(n_k) / SR
    fk = 160.0 * np.exp(-t * 22.0) + 44.0
    kick_w = np.sin(2 * np.pi * np.cumsum(fk) / SR) * np.exp(-t * 11.0)
    click = RNG.normal(0, 1, int(0.004 * SR)) * np.exp(-np.arange(int(0.004 * SR)) / SR * 900)
    kick_w[:len(click)] += click * 0.5

    n_s = int(0.20 * SR)
    snare_w = sosfilt(butter(2, [900, 3200], "bandpass", fs=SR, output="sos"),
                      RNG.normal(0, 1, n_s))
    snare_w *= np.exp(-np.arange(n_s) / SR * 26)
    snap = np.sin(2 * np.pi * 190 * np.arange(int(0.03 * SR)) / SR)
    snap *= np.exp(-np.arange(int(0.03 * SR)) / SR * 90)
    snare_w[:len(snap)] += snap * 0.4
    snare_w /= np.abs(snare_w).max() + 1e-9

    n_h = int(0.05 * SR)
    hat_w = sosfilt(butter(2, 7500, "high", fs=SR, output="sos"), RNG.normal(0, 1, n_h))
    hat_w *= np.exp(-np.arange(n_h) / SR * 90)
    n_oh = int(0.25 * SR)
    ohat_w = sosfilt(butter(2, 6500, "high", fs=SR, output="sos"), RNG.normal(0, 1, n_oh))
    ohat_w *= np.exp(-np.arange(n_oh) / SR * 16)

    n_c = int(1.6 * SR)
    crash_w = sosfilt(butter(2, 5000, "high", fs=SR, output="sos"), RNG.normal(0, 1, n_c))
    crash_w *= np.exp(-np.arange(n_c) / SR * 4.2)
    crash_w /= np.abs(crash_w).max() + 1e-9

    for bar in range(BARS):
        name, k = section(bar)
        b0 = bar * 4.0
        root = chord_at_bar(bar)
        triad = TRIADS[root]

        # ---- melodia y armonia
        if name in ("A", "A2", "drop", "pausa"):
            pos = k % 8
            if pos % 2 == 0:
                motif = PERIOD[pos // 2]
                if name == "pausa":
                    for m, b in motif:
                        add_event(mel, piano_note(m, "dyn1"), (b0 + b) * BEAT, 0.42, 0.010)
                elif name == "drop":
                    for m, b in motif:
                        add_event(mel, piano_note(m + 12), (b0 + b) * BEAT, 0.72, 0.008)
                        if motif is not ANSWER:
                            add_event(harm, piano_note(m + 5), (b0 + b) * BEAT, 0.28, 0.010)
                else:
                    for m, b in motif:
                        add_event(mel, piano_note(m), (b0 + b) * BEAT,
                                  0.60 if name == "A" else 0.68, 0.008)
        elif name == "puente":
            for m, b in LIFT:
                if k * 4.0 <= b / 2.0 < (k + 1) * 4.0:
                    add_event(mel, piano_note(m), (b0 + b / 2.0) * BEAT, 0.62, 0.008)
        elif name == "cierre":
            for m, b in OUTRO:
                add_event(mel, piano_note(m), (b0 + b) * BEAT, 0.55, 0.008)

        # ---- pad (stab de triada, piano suave)
        if name != "pausa":
            g = {"intro": 0.20, "A": 0.26, "A2": 0.30, "puente": 0.30,
                 "build": 0.34, "drop": 0.36, "cierre": 0.26}[name]
            for m in triad:
                add_event(pad, piano_note(m, "dyn1"), b0 * BEAT, g, 0.006)
            if name in ("drop", "puente"):
                for m in triad:
                    add_event(pad, piano_note(m, "dyn1"), (b0 + 2) * BEAT, g * 0.7, 0.006)
        else:
            for m in triad:
                add_event(pad, piano_note(m, "dyn1"), b0 * BEAT, 0.20, 0.006)

        # ---- arpegio de 16avos (pluck saw filtrado)
        if name != "pausa":
            g = {"intro": 0.16, "A": 0.20, "A2": 0.24, "puente": 0.24,
                 "build": 0.26 + 0.04 * k, "drop": 0.30, "cierre": 0.18}[name]
            pat = [12, 19, 24, 19, 12, 19, 24, 28]
            for e in range(16):
                f = m2f(root + pat[e % 8])
                n = int(SIXTEENTH * 0.9 * SR)
                tt = np.arange(n) / SR
                w = (np.sign(2 * ((f * tt) % 1.0) - 1) * 0.5
                     + np.sign(2 * ((f * 2.004 * tt) % 1.0) - 1) * 0.25)
                w = sosfilt(butter(2, 2600, "low", fs=SR, output="sos"), w)
                w *= np.exp(-tt * 22.0)
                add_event(arp, w, (b0 + e * 0.25) * BEAT, g)

        # ---- bajo
        if name in ("A", "A2", "puente", "drop", "build", "cierre"):
            g = 0.40 if name == "drop" else 0.34
            for e in range(8):
                if e % 2 == 1:
                    oct_up = 12 if e % 4 == 3 else 0
                    f = m2f(root + oct_up)
                    n = int(EIGHTH * 0.95 * SR)
                    tt = np.arange(n) / SR
                    w = (np.sign(2 * ((f * tt) % 1.0) - 1) * 0.6
                         + np.sin(2 * np.pi * f / 2 * tt) * 0.5)
                    w = sosfilt(butter(2, 900, "low", fs=SR, output="sos"), w)
                    w *= np.minimum(tt / 0.004, 1.0) * np.exp(-tt * 3.0)
                    add_event(bass, np.tanh(w * 2.2), (b0 + e * 0.5) * BEAT, g)
        elif name == "pausa":
            f = m2f(root)
            n = int(BAR * 0.98 * SR)
            tt = np.arange(n) / SR
            w = np.sin(2 * np.pi * f / 2 * tt) * np.minimum(tt / 0.05, 1.0) * np.exp(-tt * 0.8)
            add_event(bass, w, b0 * BEAT, 0.22)

        # ---- bateria
        def kick_at(beat, gain=0.85):
            add_event(kick, kick_w, (b0 + beat) * BEAT, gain)
            kick_times.append((b0 + beat) * BEAT)

        if name == "intro":
            kick_at(0, 0.55)
            kick_at(2, 0.55)
            for e in range(8):
                add_event(hat, hat_w, (b0 + e * 0.5) * BEAT, 0.16)
        elif name in ("A", "A2", "puente", "drop"):
            for beat in range(4):
                kick_at(beat)
                if beat in (1, 3):
                    add_event(snr, snare_w, (b0 + beat) * BEAT, 0.42)
                add_event(hat, hat_w, (b0 + beat) * BEAT, 0.14)
                add_event(hat, hat_w, (b0 + beat + 0.5) * BEAT, 0.22)
            if name in ("puente", "drop"):
                add_event(hat, ohat_w, (b0 + 3.5) * BEAT, 0.16)
        elif name == "build":
            if k >= 2:
                for beat in range(4):
                    kick_at(beat)
                for beat in (1, 3):
                    add_event(snr, snare_w, (b0 + beat) * BEAT, 0.44)
            if k in (2, 3):
                for e in range(16):
                    add_event(snr, snare_w, (b0 + e * 0.25) * BEAT, 0.18 + 0.02 * e)
        elif name == "cierre":
            if k == 0:
                kick_at(0, 0.6)
                kick_at(2, 0.6)
                for e in range(8):
                    add_event(hat, hat_w, (b0 + e * 0.5) * BEAT, 0.14)
            if k == 3:
                for e in range(8):
                    add_event(snr, snare_w, (b0 + 2 + e * 0.25) * BEAT, 0.16 + 0.04 * e)
                kick_at(2, 0.7)

        if name in ("A", "A2", "puente", "drop") and k in (3, 7, 11, 15):
            for e in range(4):
                add_event(snr, snare_w, (b0 + 3 + e * 0.25) * BEAT, 0.16 + 0.03 * e)
        if k == 0 and name in ("A", "A2", "puente", "drop", "cierre"):
            add_event(ride, crash_w, b0 * BEAT, 0.30)

    # ---- riser (build): ruido con barrido de bandpass ascendente
    n_r = int(4 * BAR * SR)
    w = RNG.normal(0, 1, n_r)
    chunks = 24
    for c in range(chunks):
        s0 = int(c * n_r / chunks)
        s1 = min(int((c + 1) * n_r / chunks) + 64, n_r)
        f_lo = 300.0 * (2.0 ** (4.0 * c / chunks))
        seg = w[s0:s1]
        riser[s0:s1] += sosfilt(
            butter(2, [f_lo, f_lo * 2.2], "bandpass", fs=SR, output="sos"), seg)
    riser[:n_r] *= (np.linspace(0.0, 1.0, n_r) ** 2) * 0.5

    return mel, harm, pad, arp, bass, kick, snr, hat, ride, riser, kick_times


def duck(env_buf, kick_times, depth=0.5, tau=0.12):
    win = int(0.45 * SR)
    tt = np.arange(win) / SR
    dip = depth * np.exp(-tt / tau)
    for tk in kick_times:
        k0 = int(tk * SR)
        s1 = min(k0 + win, N)
        env_buf[k0:s1] *= 1.0 - dip[:s1 - k0]
    return env_buf


def pan(stem, p):
    return np.stack([stem * (1.0 - p), stem * (1.0 + p)], axis=1)


def main():
    os.makedirs(OUT, exist_ok=True)
    mel, harm, pad, arp, bass, kick, snr, hat, ride, riser, kick_times = build_stems()

    env_duck = np.ones(N)
    env_duck = duck(env_duck, kick_times)
    arp *= env_duck
    pad *= env_duck
    bass *= 0.55 + 0.45 * env_duck

    stems = (pan(mel, 0.10) + pan(harm, -0.12) + pan(pad, -0.15)
             + pan(arp, 0.30) + pan(bass, 0.0) + pan(kick, 0.0)
             + pan(snr, -0.10) + pan(hat, 0.25) + pan(ride, 0.0) + pan(riser, 0.0))
    peak = np.abs(stems).max() + 1e-9
    stems *= 0.85 / peak
    dry = os.path.join(OUT, "_dry3x.wav")
    sf.write(dry, np.concatenate([stems, stems, stems], axis=0), SR)

    master = os.path.join(OUT, "_master3x.wav")
    if os.path.exists(master):
        os.remove(master)
    from pyo import Server, SfPlayer, Mix, Freeverb, Compress
    s = Server(sr=SR, nchnls=2, buffersize=1024, duplex=0, audio="offline").boot()
    s.recordOptions(dur=3 * LOOP, filename=master, fileformat=0, sampletype=0)
    dry_in = SfPlayer(dry, speed=1, loop=True).mix(2)
    wet = Freeverb(dry_in, size=[0.82, 0.86], damp=0.55, bal=0.20)
    comp = Compress(Mix(wet, voices=2), thresh=-13, ratio=2.5, risetime=0.02, falltime=0.25)
    comp.out()
    s.start()
    import time
    while not os.path.exists(master) or os.path.getsize(master) < 3 * N * 4 - 65536:
        time.sleep(1.0)
    time.sleep(2.0)

    d, _ = sf.read(master)
    loop = d[N:2 * N]
    loop *= 0.89 / (np.abs(loop).max() + 1e-9)
    # micro-fade de 3 ms en la frontera: elimina el micro-escalon del
    # compresor (el ataque del kick del downbeat, a 6 ms, queda intacto)
    nf = int(0.003 * SR)
    ramp = 0.5 * (1.0 - np.cos(np.pi * np.arange(nf) / nf))
    loop[:nf] *= ramp[:, None]
    loop[-nf:] *= ramp[::-1][:, None]
    p44 = os.path.join(OUT, "loop90_eurobeat_44k.wav")
    sf.write(p44, loop, SR, subtype="PCM_16")

    from scipy.signal import resample_poly
    mono = loop.mean(axis=1)
    mono = resample_poly(mono, 1, 2)
    mono *= 0.88 / (np.abs(mono).max() + 1e-9)
    pg = os.path.join(OUT, "loop90_eurobeat_game.wav")
    sf.write(pg, mono, 22050, subtype="PCM_16")

    os.remove(dry)
    os.remove(master)

    seam = np.abs(loop[0] - loop[-1]).max()
    rms = math.sqrt((loop ** 2).mean())
    print("LOOP %.3fs  peak %.2f  rms %.3f  seam %.6f" %
          (len(loop) / SR, np.abs(loop).max(), rms, seam))
    for name, s0, ln in SEC:
        seg = loop[int(s0 * BAR * SR):int((s0 + ln) * BAR * SR)]
        print("  %-7s rms %.3f" % (name, math.sqrt((seg ** 2).mean())))
    print("OK:", p44)


if __name__ == "__main__":
    main()
