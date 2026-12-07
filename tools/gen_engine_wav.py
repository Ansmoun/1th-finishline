#!/usr/bin/env python3
"""Genera engine.wav procedurales (placeholders) para los coches que
llegaron sin sample de audio. Los 5 samples reales (ae86, r32, s2000,
rx7fd, e30m3) NO se tocan.

Convencion del juego (src/audio_sys.c): WAV 44100 Hz, PCM16, estereo,
representando el motor a ~2600 RPM (WAV_BASE_RPM); el juego hace pitch
0.45x-3.2x segun RPM. El loop debe ser continuo: se sintetiza como suma
de armonicos enteros de la frecuencia de encendido (f0 = RPM/60*cil/2),
periodica por construccion; el ruido se entrecorta con crossfade de 8 ms
para que el loop no chasquee.

Uso: python3 tools/gen_engine_wav.py [nombre ...]
Sin argumentos genera los 9 que faltan.

Licencia: generado por este proyecto, CC0 (sin material de terceros).
"""
import sys
import wave
import numpy as np

SR = 44100
RPM_BASE = 2600.0
AMP = 0.60          # pico objetivo global
XF_MS = 8           # crossfade del ruido (ms)

# nombre: (cilindros, [amplitudes de armonicos], beat_amp, whine_hz
# (turbo/supercharger, 0 = no), whine_amp, noise, descripcion)
# El beat usa el ratio racional (P+1)/P con P = periodos del loop, de modo
# que SIEMPRE cierra el loop (sin salto inicio/fin).
CARS = {
    "brz":   (4, [1.00, 0.50, 0.38, 0.20, 0.12, 0.07], 0.22, 0.0,    0.0,   0.05,
              "FA24 flat-4: growl por beat 45/44"),
    "evo9":  (4, [1.00, 0.62, 0.45, 0.30, 0.18, 0.10], 0.12, 2858.0, 0.020, 0.07,
              "4G63T I4 turbo: armonicos filosos + whine (harm. 33 de f0)"),
    "sr_fn": (4, [1.00, 0.55, 0.35, 0.20, 0.10],       0.15, 0.0,    0.0,   0.06,
              "SR: I4 generico con beat suave"),
    "sr_hr": (6, [1.00, 0.48, 0.30, 0.18, 0.10, 0.05], 0.10, 0.0,    0.0,   0.05,
              "SR: I6 suave"),
    "sr_lk4":(4, [1.00, 0.58, 0.40, 0.22, 0.12],       0.18, 0.0,    0.0,   0.06,
              "SR: I4 con growl medio"),
    "sr_mo": (8, [1.00, 0.70, 0.42, 0.30, 0.18, 0.12, 0.06], 0.14, 0.0, 0.0, 0.08,
              "SR monster truck: V8 grave con lope (AM a f0/2)"),
    "sr_s8": (4, [1.00, 0.52, 0.34, 0.20, 0.11],       0.15, 0.0,    0.0,   0.05,
              "SR: I4 hatchback"),
    "sr_sz": (6, [1.00, 0.50, 0.28, 0.16, 0.09],       0.10, 0.0,    0.0,   0.05,
              "SR: V6 suave"),
    "sr_xz": (4, [1.00, 0.56, 0.36, 0.24, 0.13, 0.07], 0.16, 0.0,    0.0,   0.06,
              "SR: I4 rally con raspado medio"),
    "sr_hi": (4, [1.00, 0.60, 0.42, 0.26, 0.14, 0.08], 0.12, 2714.0, 0.018, 0.06,
              "i20 rally: I4 turbo con whine (harm. 31 de f0)"),
    "sr_y7": (6, [1.00, 0.52, 0.34, 0.22, 0.12, 0.06], 0.18, 0.0,    0.0,   0.06,
              "SR Y7: V6 callejero con growl medio"),
    "sr_360": (8, [1.00, 0.62, 0.44, 0.30, 0.18, 0.10, 0.06], 0.12, 0.0, 0.0, 0.05,
               "Ferrari 360: V8 agudo a 8500 rpm"),
    "sr_3S":  (4, [1.00, 0.55, 0.36, 0.22, 0.12],       0.18, 0.0,    0.0,   0.05,
               "Mazda 3: I4 atmosferico suave"),
    "sr_CT":  (6, [1.00, 0.58, 0.40, 0.26, 0.14, 0.08], 0.10, 1420.0, 0.016, 0.06,
               "911 Turbo 993: flat-6 biturbo con whine"),
    "sr_FM":  (4, [1.00, 0.52, 0.34, 0.20, 0.10],       0.16, 0.0,    0.0,   0.05,
               "Focus Mk1: I4 2.0 Zetec"),
    "sr_N1":  (6, [1.00, 0.60, 0.42, 0.28, 0.16, 0.09], 0.12, 2560.0, 0.018, 0.07,
               "RB26DETT R34: I6 biturbo con whine (harm. 33 de f0)"),
    "sr_S1":  (4, [1.00, 0.58, 0.40, 0.24, 0.13, 0.07], 0.14, 2600.0, 0.018, 0.06,
               "EJ207 WRX STi: boxer turbo con boxer thrum"),
    "sr_TC6": (4, [1.00, 0.56, 0.38, 0.22, 0.12],       0.14, 2480.0, 0.016, 0.06,
               "3S-GTE Celica GT-Four: I4 turbo"),
}

def synth(name):
    cyl, harmonics, beat_amp, whine_hz, whine_amp, noise, _ = CARS[name]
    f0 = RPM_BASE / 60.0 * (cyl / 2.0)
    periods = 44 if cyl == 4 else (36 if cyl == 6 else 48)
    loop_n = int(round(periods * SR / f0))
    # reperiodiza para que TODOS los armonicos cierren el loop entero
    loop_n = int(round(loop_n / periods) * periods)
    t = np.arange(loop_n) / SR
    f0e = periods / (loop_n / SR)          # f0 exacta que cierra el loop
    beat = (periods + 1.0) / periods       # racional: cierra el loop

    def build(phase0):
        x = np.zeros(loop_n)
        for k, a in enumerate(harmonics, start=1):
            x += a * np.sin(2 * np.pi * f0e * k * t + phase0 * k)
        if beat_amp > 0.0:
            x += beat_amp * np.sin(2 * np.pi * f0e * beat * t + phase0 * 0.7)
        if cyl == 8:
            x *= (1.0 + 0.25 * np.sin(2 * np.pi * f0e * 0.5 * t))
        if whine_hz > 0.0:
            k = max(1, int(round(whine_hz / f0e)))
            x += whine_amp * np.sin(2 * np.pi * f0e * k * t + 1.3)
        return x

    l = build(0.0)
    r = build(0.9)
    if noise > 0.0:
        rng = np.random.default_rng(20261205 + len(name))
        xf = max(1, int(XF_MS * SR / 1000))

        def shaped():
            n = rng.normal(0.0, 1.0, loop_n)
            kern = np.ones(9) / 9.0
            n = np.convolve(n, kern, mode="same")
            n = n / (np.max(np.abs(n)) + 1e-9)
            w = np.ones(loop_n)
            ramp = np.linspace(0.0, 1.0, xf)
            w[:xf] = ramp
            w[-xf:] = np.minimum(w[-xf:], ramp[::-1])
            n = n * w
            head = n[:xf].copy()
            n[-xf:] += head * (1.0 - ramp)
            return n
        nl = shaped() * noise
        nr = shaped() * noise
        l = l + nl * np.max(np.abs(l))
        r = r + nr * np.max(np.abs(r))

    st = np.stack([l, r], axis=1)
    st = st / (np.max(np.abs(st)) + 1e-9) * AMP
    pcm = (st * 32767.0).astype(np.int16)
    out = "assets/cars/audio/%s_engine.wav" % name
    with wave.open(out, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    print("%-8s f0=%.1fHz loop=%d muestras (%.2f s) pico=%.2f -> %s"
          % (name, f0e, loop_n, loop_n / SR, np.max(np.abs(st)), out))

if __name__ == "__main__":
    names = sys.argv[1:] or sorted(CARS)
    for n in names:
        if n not in CARS:
            print("desconocido: %s" % n)
            continue
        synth(n)
