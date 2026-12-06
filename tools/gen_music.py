#!/usr/bin/env python3
"""A1 (#18): musica para 1th-finishline (CC0, generada).

Recomposicion 2026-12-06 tras el veredicto del admin ("la pieza no gusta";
el motor de audio sigue aprobado). Direccion: night-drive nocturno acorde a
la identidad del juego (touge, ciudad de noche) — armonia con septimas,
groove motorizado, estereo con paneo, sidechain suave y eco en el lead.
La pieza anterior era un loop de 8 compases de cuadrado/sierra sin armonia
ni espacio; esta busca ser musica antes que demo de osciladores.

Genera dos loops WAV estereo 22050 Hz 16-bit:
  assets/audio/menu_loop.wav  - ciudad de noche, calida y lenta (~22 s)
  assets/audio/race_loop.wav  - touge motorizada, dos secciones (~29 s)

Los loops son PERFECTOS (los eventos que cruzan el final envuelven al
principio) para fundido sin costura.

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


def softsaw(f, t):
    # sierra suavizada: mezcla de senos (menos agresiva que saw pura)
    return (math.sin(2 * math.pi * f * t)
            + 0.45 * math.sin(2 * math.pi * 2 * f * t)
            + 0.22 * math.sin(2 * math.pi * 3 * f * t)
            + 0.10 * math.sin(2 * math.pi * 4 * f * t)) / 1.4


def env_ad(t, dur, a=0.01, d=0.15):
    if t < a:
        return t / a
    x = (t - a) / d
    return max(0.0, 1.0 - x)


def render(events, total):
    """Render estereo. Evento: (inst, start, dur, f0, amp[, pan -1..1]).
    Los eventos que cruzan el final del loop se envuelven (loop perfecto)."""
    n = int(total * SR)
    L = [0.0] * n
    R = [0.0] * n
    for ev in events:
        inst, start, dur, f0, amp = ev[:5]
        pan = ev[5] if len(ev) > 5 else 0.0
        gl = math.sqrt(0.5 * (1.0 - pan))
        gr = math.sqrt(0.5 * (1.0 + pan))
        s0 = int(start * SR)
        s1 = s0 + int(dur * SR)
        for i in range(s0, s1):
            t = (i - s0) / SR
            if inst == "bass":
                v = softsaw(f0, t) * 0.8 + saw(f0, t) * 0.2
                v *= env_ad(t, dur, 0.004, dur * 0.85)
                v *= 0.62
            elif inst == "pad":
                det = 1.006
                v = (math.sin(2 * math.pi * f0 * t) * 0.5
                     + math.sin(2 * math.pi * f0 * det * t) * 0.35
                     + math.sin(2 * math.pi * f0 * 2 * t) * 0.12)
                v *= env_ad(t, dur, 0.35, dur) * 0.4
            elif inst == "keys":
                # piano-ish: ataque y caida con brillo inicial
                v = (math.sin(2 * math.pi * f0 * t) * 0.7
                     + math.sin(2 * math.pi * f0 * 2 * t) * 0.2
                     + math.sin(2 * math.pi * f0 * 3 * t) * 0.08)
                v *= math.exp(-t * 2.2) * (1.0 - math.exp(-t * 120.0)) * 0.6
            elif inst == "pluck":
                # karplus-ish aproximado: sierra con decay rapido
                v = saw(f0, t) * math.exp(-t * 7.0)
                v += 0.4 * saw(f0 * 2.0, t) * math.exp(-t * 14.0)
                v *= 0.4
            elif inst == "lead":
                v = 0.55 * softsaw(f0, t) + 0.25 * saw(f0, t)
                v *= env_ad(t, dur, 0.012, dur * 0.6)
                v *= 0.42
            elif inst == "kick":
                f = 110.0 * math.exp(-t * 24.0) + 40.0
                v = math.sin(2 * math.pi * f * t) * math.exp(-t * 14.0)
                v *= 0.9
            elif inst == "snare":
                v = (saw(f0 if f0 > 0 else 180.0, t) * 0.35
                     + (2.0 * ((t * 3317.0) % 1.0) - 1.0) * 0.65)
                v *= math.exp(-t * 26.0) * 0.5
            elif inst == "clap":
                v = (2.0 * ((t * 2731.0) % 1.0) - 1.0) * math.exp(-t * 30.0)
                v *= 0.42
            elif inst == "hat":
                v = (2.0 * ((t * 6317.0) % 1.0) - 1.0)
                v *= math.exp(-t * (60.0 if dur < 0.05 else 22.0)) * 0.3
            else:
                v = 0.0
            j = i % n
            L[j] += v * amp * gl * 2.0
            R[j] += v * amp * gr * 2.0
    return L, R


def sidechain(L, R, events, total, depth=0.35, release=0.18):
    """Duck suave de todo el bus en cada kick (bombeo night-drive).
    Se calcula en un dominio de 2 vueltas y se toma la primera: asi la
    curva es periodica y el loop no tiene costura de amplitud."""
    n = int(total * SR)
    kicks = sorted(int(ev[1] * SR) for ev in events if ev[0] == "kick")
    kicks2 = kicks + [k + n for k in kicks]
    duck = [1.0] * n
    cur = 1.0
    rel = 1.0 - math.exp(-1.0 / (release * SR))
    ki = 0
    for i in range(2 * n):
        while ki < len(kicks2) and kicks2[ki] <= i:
            cur = 1.0 - depth
            ki += 1
        cur += (1.0 - cur) * rel
        if i < n:
            duck[i] = cur
    for i in range(n):
        L[i] *= duck[i]
        R[i] *= duck[i]


def echo(L, R, total, delay_s, fb=0.3, cross=0.5):
    """Eco ping-pong: la salida de un canal realimenta el otro."""
    n = int(total * SR)
    d = int(delay_s * SR)
    for i in range(n):
        j = (i + d) % n
        R[j] += L[i] * fb * cross
        L[j] += R[i] * fb * cross


def widen(L, R, ms=0.6, mix=0.35):
    """Ensanchador Haas suave: cada canal mezcla una version del otro
    desplazada <1 ms (anchura sin barrido de fase audible)."""
    n = len(L)
    d = max(1, int(SR * ms / 1000.0))
    Rc = R[:]
    Lc = L[:]
    for i in range(n):
        j = (i - d) % n
        L[i] = Lc[i] * (1.0 - mix) + Rc[j] * mix
        R[i] = Rc[i] * (1.0 - mix) + Lc[j] * mix


def loop_smooth(L, R, k=256):
    """Micro-crossfade del final hacia el inicio (~12 ms). El ultimo
    sample del tail converge al PRIMER sample (in[0]); el target es la
    cabeza recorrida al reves, que en 12 ms es inaudible pero garantiza
    continuidad exacta en la union de la vuelta."""
    n = len(L)
    for i in range(k):
        a = (i + 1) / float(k)
        j = n - k + i
        t = k - 1 - i
        L[j] = L[j] * (1.0 - a) + L[t] * a
        R[j] = R[j] * (1.0 - a) + R[t] * a


def polish(L, R):
    """Soft clip + normalizacion a ~-1.5 dBFS pico."""
    peak = 1e-9
    for i in range(len(L)):
        L[i] = math.tanh(L[i] * 1.1)
        R[i] = math.tanh(R[i] * 1.1)
        peak = max(peak, abs(L[i]), abs(R[i]))
    g = 0.84 / peak
    for i in range(len(L)):
        L[i] *= g
        R[i] *= g


def save_wav(name, L, R):
    path = os.path.join(OUT_DIR, name)
    frames = bytearray()
    for i in range(len(L)):
        for v in (L[i], R[i]):
            frames += struct.pack("<h", int(max(-1.0, min(1.0, v)) * 32767.0))
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(bytes(frames))
    print("generado", os.path.normpath(path), len(L) // SR, "s estereo")


# --- progresiones (semitonos relativos; tonalidad de La menor) ----------
# Am7  Fmaj7  Cmaj7  G6    -> nocturno flotante
# Am7  Fmaj7  Dm7    E7    -> giro con cadencia (tension resuelta)
PROG_A = [(-12, -5, 0, 4), (-16, -9, -5, 0), (-21, -12, -5, 0), (-17, -10, -5, 2)]
PROG_B = [(-12, -5, 0, 4), (-16, -9, -5, 0), (-19, -12, -7, 0), (-19, -12, -5, -1)]


def make_menu():
    bpm = 88.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 8
    total = bar * bars
    prog = PROG_A + PROG_A[:2] + PROG_B[2:]
    ev = []
    for b in range(bars):
        ch = prog[b]
        t0 = b * bar
        # pad con paneo por nota
        for k, s in enumerate(ch):
            ev.append(("pad", t0, bar * 1.05, note_hz(s + 12), 0.34,
                       -0.4 + 0.27 * k))
        # bajo redondo en negras sincopadas
        for e, bdur in ((0, 1.3), (1.5, 0.9), (2.5, 1.3)):
            ev.append(("bass", t0 + e * beat, bdur * beat, note_hz(ch[0]), 0.5))
        # keys calidas en compases alternos (con eco global despues)
        if b % 2 == 0:
            mel = (7, 10, 12, 10, 7, 5)
            for e, m in enumerate(mel):
                ev.append(("keys", t0 + (e + 0.5) * beat * 0.75, beat * 0.9,
                           note_hz(m + ch[1] + 12), 0.30,
                           0.35 * (1 if e % 2 else -1)))
        # percusion suave
        ev.append(("kick", t0, 0.3, 0, 0.55))
        ev.append(("kick", t0 + beat * 2.5, 0.3, 0, 0.45))
        for e in range(8):
            ev.append(("hat", t0 + e * beat * 0.5, 0.05, 0, 0.3,
                       -0.5 if e % 2 else 0.5))
        ev.append(("snare", t0 + beat * 2, 0.2, 0, 0.32))
    L, R = render(ev, total)
    echo(L, R, total, beat * 0.75, fb=0.28)
    sidechain(L, R, ev, total, depth=0.22, release=0.25)
    widen(L, R, ms=0.7, mix=0.3)
    polish(L, R)
    loop_smooth(L, R)
    save_wav("menu_loop.wav", L, R)


def make_race():
    bpm = 132.0
    beat = 60.0 / bpm
    bar = beat * 4
    bars = 16
    total = bar * bars
    prog = PROG_A * 2 + PROG_B * 2
    ev = []
    for b in range(bars):
        ch = prog[b]
        t0 = b * bar
        second = b >= 8  # la segunda mitad suma lead y mas energia
        for k, s in enumerate(ch):
            ev.append(("pad", t0, bar * 1.02, note_hz(s + 12), 0.20,
                       -0.45 + 0.3 * k))
        # bajo: octavas en corcheas con sincopa (motor)
        for e in range(8):
            semi = ch[0] + (12 if e % 2 else 0)
            off = e * beat * 0.5 + (beat * 0.25 if e == 3 else 0.0)
            ev.append(("bass", t0 + off, beat * 0.4, note_hz(semi), 0.55))
        # bateria four-on-floor con contratiempos
        for e in range(4):
            ev.append(("kick", t0 + e * beat, 0.25, 0, 0.95))
            ev.append(("hat", t0 + e * beat + beat * 0.5, 0.045, 0, 0.5,
                       0.6 if e % 2 else -0.6))
            ev.append(("hat", t0 + e * beat + beat * 0.25, 0.03, 0, 0.22,
                       -0.3))
        ev.append(("clap", t0 + beat, 0.18, 0, 0.6))
        ev.append(("clap", t0 + beat * 3, 0.18, 0, 0.6))
        # arpegio de 16ths con paneo alterno (notas del acorde)
        arp = [ch[2] + 12, ch[3] + 12, ch[2] + 24, ch[3] + 12]
        for e in range(16):
            ev.append(("pluck", t0 + e * beat * 0.25, beat * 0.2,
                       note_hz(arp[e % 4] + 12), 0.20,
                       0.7 if e % 2 else -0.7))
        # lead melodico en la segunda mitad (frase por compases)
        if second:
            phrase = [0, 3, 7, 10, 7, 5, 3, -2,
                      0, 5, 7, 12, 10, 7, 5, 3]
            for e in range(8):
                idx = (b - 8) * 8 + e
                m = phrase[idx % len(phrase)]
                ev.append(("lead", t0 + e * beat * 0.5, beat * 0.48,
                           note_hz(m + ch[0] + 24), 0.30, 0.0))
    L, R = render(ev, total)
    echo(L, R, total, beat * 0.375, fb=0.30)
    sidechain(L, R, ev, total, depth=0.30, release=0.15)
    widen(L, R, ms=0.5, mix=0.3)
    polish(L, R)
    loop_smooth(L, R)
    save_wav("race_loop.wav", L, R)


if __name__ == "__main__":
    make_menu()
    make_race()
