#!/usr/bin/env python3
"""Adaptacion de piezas musicales para ShakoTan (T2, 2026-12-13).

Decodifica MP3s candidatos (OpenTracks/DOVA-SYNDROME), mide energia RMS y
tempo (autocorrelacion de envolvente, 100-180 BPM), recorta un segmento de
90-120 s, construye loop con crossfade cola->cabeza (1.5 s), normaliza RMS
y exporta OGG mono 22050 Hz 16-bit-compatible a assets/audio/.

Salida numerica por pieza: duracion, RMS, tempo estimado, salto de costura
(|s[0]-s[N-1]| normalizado) para el criterio de tools/music_loop_test.c.

Uso: python3 tools/adaptar_musica.py <in.mp3> <out.ogg> [inicio_frac] [duracion_s]
"""
import subprocess, sys, os, math, struct

FFMPEG = "/tmp/syslibs/root/usr/bin/ffmpeg"
SR = 22050

def decode(path):
    raw = subprocess.run(
        [FFMPEG, "-v", "error", "-i", path, "-f", "f32le", "-ac", "1",
         "-ar", str(SR), "-"], capture_output=True, check=True).stdout
    n = len(raw) // 4
    return struct.unpack(f"<{n}f", raw[:n*4])

def rms(buf, i0, i1):
    if i1 <= i0: return 0.0
    s = 0.0
    for i in range(i0, i1): s += buf[i]*buf[i]
    return math.sqrt(s / (i1-i0))

def tempo(buf):
    # envolvente por bloques de 512, autocorrelacion en 100-180 BPM
    hop = 512
    m = len(buf)//hop
    env = [rms(buf, k*hop, min(len(buf),(k+1)*hop)) for k in range(m)]
    mean = sum(env)/max(1,m)
    env = [e-mean for e in env]
    best, bestlag = 0.0, 0
    for lag in range(int(60/180*SR/hop), int(60/100*SR/hop)+1):
        s = 0.0
        for k in range(m-lag): s += env[k]*env[k+lag]
        s /= max(1, m-lag)
        if s > best: best, bestlag = s, lag
    if bestlag == 0: return 0.0
    return 60.0*SR/(hop*bestlag)

def main():
    inp, outp = sys.argv[1], sys.argv[2]
    frac = float(sys.argv[3]) if len(sys.argv) > 3 else 0.12
    dur = int(float(sys.argv[4]) if len(sys.argv) > 4 else 100)
    buf = decode(inp)
    total = len(buf)/SR
    start = int(frac*len(buf))
    F = int(1.5*SR)
    Lnom = min(dur*SR, len(buf)-start-2*SR)
    # busqueda de L que minimiza el salto de costura |s[L-1]-s[0]| (+/-2 s)
    bestL, bestJ = Lnom, 1e9
    for L in range(int(Lnom-2*SR), int(min(Lnom+2*SR, len(buf)-start))):
        if L <= F*2: continue
        j = abs(buf[start+L-1]-buf[start])
        if j < bestJ: bestJ, bestL = j, L
    L = bestL
    seg = list(buf[start:start+L])
    # crossfade cola->cabeza: la cola converge al inicio (loop sin click)
    for i in range(F):
        t = i/F
        seg[L-F+i] = seg[L-F+i]*(1.0-t) + seg[i]*t
    # continuidad exacta: los ultimos 64 samples se funden al valor s[0]
    for i in range(64):
        t = (i+1)/64.0
        seg[L-64+i] = seg[L-64+i]*(1.0-t) + seg[0]*t
    # normalizacion RMS objetivo 0.20 (pico de seguridad 0.95)
    r = rms(seg, 0, len(seg))
    if r > 1e-9:
        g = min(0.95/max(1e-9, max(abs(s) for s in seg)), 0.20/r)
        seg = [s*g for s in seg]
    seam = abs(seg[0]-seg[len(seg)-1])
    peak = max(abs(s) for s in seg)
    # export wav temporal + ogg
    tmp = "/tmp/adaptar_tmp.wav"
    with open(tmp, "wb") as f:
        hdr = b"RIFF" + struct.pack("<I", 36+len(seg)*2) + b"WAVEfmt " + \
              struct.pack("<IHHIIHH", 16, 1, 1, SR, SR*2, 2, 16) + b"data" + \
              struct.pack("<I", len(seg)*2)
        f.write(hdr)
        f.write(b"".join(struct.pack("<h", max(-32768, min(32767, int(s*32767)))) for s in seg))
    subprocess.run([FFMPEG, "-v", "error", "-y", "-f", "s16le", "-ar", str(SR),
                    "-ac", "1", "-i", tmp, "-c:a", "libvorbis", "-q:a", "4",
                    outp], check=True)
    os.remove(tmp)
    print(f"{os.path.basename(inp)}: dur_total={total:.1f}s seg={len(seg)/SR:.1f}s "
          f"RMS={rms(seg,0,len(seg)):.3f} tempo={tempo(seg):.0f}BPM "
          f"seam={seam:.4f} peak={peak:.3f}")

if __name__ == "__main__":
    main()
