#!/usr/bin/env python3
"""Test de continuidad de costura para los loops de assets/audio.

Para cada WAV de loop mide, en la costura (fin -> inicio):
  - RMS de los ultimos/primeros 100 ms frente al RMS MEDIANO de la pieza
    (ventanas de 100 ms por todo el loop): la costura no debe caer a silencio
    ni dispararse (el centro puede ser un breakdown, no es referencia justa).
  - Salto de muestra |S[L-1]-S[0]| normalizado por el RMS global (discontinuidad
    de forma de onda).

Umbrales: ratio costura/interior dentro de [0.5, 2.0]; salto de muestra <
3.0 (una muestra suelta puede variar; > 3 sigma es click).
Salida: OK/FAIL por pieza y codigo de salida global.
"""
import sys, wave
import numpy as np

SR = 22050
SEG = 2205  # 100 ms

FILES = [
    "assets/audio/menu_loop.wav",
    "assets/audio/race_loop.wav",
    "assets/audio/race_eurobeat_fever.wav",
    "assets/audio/race_eurobeat_climax.wav",
    "assets/audio/race_europop_tecnomania.wav",
    "assets/audio/race_techno_drive.wav",
    "assets/audio/race_nightdrive.wav",
    "assets/audio/race_chillwave_night.wav",
    "assets/audio/race_arcade_tune.wav",
    "assets/audio/race_hyperflight.wav",
    "assets/audio/race_funky_house.wav",
    "assets/audio/race_jrock_battle.wav",
    "assets/audio/race_pop_funnyfield.wav",
    "assets/audio/race_funk_trickstyle.wav",
    "assets/audio/menu_nightneon.wav",
    "assets/audio/menu_latenight.wav",
    "assets/audio/race_cosmic_accel.wav",
]

def read(path):
    w = wave.open(path, 'rb')
    assert w.getframerate() == SR and w.getnchannels() == 1 and w.getsampwidth() == 2, path
    x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16) / 32768.0
    w.close()
    return x

def main():
    fails = 0
    for f in FILES:
        try:
            x = read(f)
        except Exception as e:
            print(f"FAIL {f}: no se pudo leer ({e})")
            fails += 1
            continue
        dur = len(x) / SR
        rms_seam = 0.5 * (np.sqrt(np.mean(x[-SEG:]**2)) + np.sqrt(np.mean(x[:SEG]**2)))
        nw = len(x) // SEG
        rms_all = np.array([np.sqrt(np.mean(x[i*SEG:(i+1)*SEG]**2)) for i in range(nw)])
        rms_interior = float(np.median(rms_all)) + 1e-12
        ratio = rms_seam / rms_interior
        jump = abs(float(x[-1]) - float(x[0])) / (np.sqrt(np.mean(x**2)) + 1e-12)
        ok = 0.5 <= ratio <= 2.0 and jump < 3.0
        print(f"{'OK  ' if ok else 'FAIL'} {f.split('/')[-1]:32s} "
              f"{dur:5.1f}s ratio_costura={ratio:4.2f} salto_muestra={jump:4.2f}")
        if not ok:
            fails += 1
    print(f"verifica_loops: {fails} fallos")
    return 1 if fails else 0

if __name__ == "__main__":
    sys.exit(main())
