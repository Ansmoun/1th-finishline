#!/usr/bin/env python3
"""C2: separa corredores duplicados de la ruta principal. En la build
actual el complejo de horquillas de la cima tiene DOS corredores recorridos
dos veces (sentido de ida y de vuelta a 0.9-1.6 m en XZ y dY < 0.1 m:
carriageways paralelos de OSM): dos lechos de half=5 m se solapan casi por
completo y los guardarrayas de ambas patas se intercalan ("trancon de
barreras"). Los pins de horquilla legitimos (tramos cortos, d 2-9 m) no se
tocan. Este post-proceso desplaza lateralmente la pata de retorno (indices
mayores) hasta una separacion de corredor bidireccional, con rampa
sinusoidal en los extremos (continuidad C0 en los puntos de conexion),
recalcula s y reescribe roads.bin en el mismo formato (version 2002).

Criterio de solape plano (independiente de orientacion): pares contiguos
con d < 3.5 m y dY < 1.0 m. Dos lechos de half=5 m a < 3.5 m con la misma
cota se solapan si o si (asfalto sobre asfalto); el caso mas comun son
los carriageways duplicados de OSM (ida/vuelta anti-paralelas de 200+ m),
y ademas pins de horquilla con calzadas superpuestas (tramos cortos).

Uso: python3 dedupe_corredor.py [entrada] [salida]
Por defecto sobreescribe assets/mundo_japon/roads.bin in place.
"""
import math
import struct
import sys
from collections import defaultdict

SEP_MIN = 11.0   # separacion objetivo centro-centro (half 5+5 + median 1)
D_DUP = 3.5      # umbral de corredor duplicado
DY_DUP = 1.0
RUN_MIN = 1      # pares minimos de la zona
TAPER = 8        # puntos (64 m) de rampa a cada extremo del run
PINCH_D = 10.2   # pases 2: lechos half 5+5 se tocan hasta 10.2 m de centros
DOT_ANTI = -0.85  # tangentes anti-paralelas (pinch de corredor, no cruce)


def load(path):
    data = open(path, "rb").read()
    cnt, ver = struct.unpack_from("<II", data, 0)
    if ver != 2002:
        raise SystemExit("version inesperada %d" % ver)
    off = 8
    recs = []
    for _ in range(cnt):
        rec = struct.unpack_from("<4f", data, off)
        off += 16
        meta = struct.unpack_from("<2B", data, off)
        off += 2
        halves = struct.unpack_from("<2f", data, off)
        off += 8
        recs.append([rec[0], rec[1], rec[2], rec[3], meta[0], meta[1],
                     halves[0], halves[1]])
    return recs


def save(path, recs):
    out = bytearray()
    out += struct.pack("<II", len(recs), 2002)
    for r in recs:
        out += struct.pack("<4f", r[0], r[1], r[2], r[3])
        out += struct.pack("<2B", r[4], r[5])
        out += struct.pack("<2f", r[6], r[7])
    open(path, "wb").write(bytes(out))


def find_zones(recs):
    """zonas de corredor duplicado: pares contiguos (i avanza, j avanza)
    con d < D_DUP, dY < DY_DUP y tangentes anti-paralelas."""
    n = len(recs)
    grid = defaultdict(list)
    for i, r in enumerate(recs):
        grid[(int(r[0] // 40.0), int(r[1] // 40.0))].append(i)

    def tan(i):
        a, b = max(0, i - 2), min(n - 1, i + 2)
        return recs[b][0] - recs[a][0], recs[b][1] - recs[a][1]

    pairs = []
    for i in range(n):
        x, z = recs[i][0], recs[i][1]
        cx, cz = int(x // 40.0), int(z // 40.0)
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for j in grid.get((cx + dx, cz + dz), ()):
                    if j <= i + 25:
                        continue
                    d = math.hypot(x - recs[j][0], z - recs[j][1])
                    if d >= D_DUP:
                        continue
                    if abs(recs[i][2] - recs[j][2]) >= DY_DUP:
                        continue
                    pairs.append((i, j, d))
    pairs.sort()
    zones = []
    cur = []
    for p in pairs:
        if cur and (p[0] - cur[-1][0] > 6 or abs(p[1] - cur[-1][1]) > 12):
            if len(cur) >= RUN_MIN:
                zones.append(cur)
            cur = []
        cur.append(p)
    if len(cur) >= RUN_MIN:
        zones.append(cur)
    return zones


def find_pinch_zones(recs):
    """pases 2: pinches anti-paralelos a misma cota con d < PINCH_D (lechos
    que se tocan aunque el centro no llegue a D_DUP): transiciones de
    rampa de los corredores duplicados. Devuelve zonas (lista de pares
    (i, j, d)) para desplazar la vuelta a SEP_MIN."""
    n = len(recs)
    grid = defaultdict(list)
    for i, r in enumerate(recs):
        grid[(int(r[0] // 40.0), int(r[1] // 40.0))].append(i)

    def tan(i):
        a, b = max(0, i - 2), min(n - 1, i + 2)
        return recs[b][0] - recs[a][0], recs[b][1] - recs[a][1]

    pairs = []
    for i in range(n):
        x, z = recs[i][0], recs[i][1]
        cx, cz = int(x // 40.0), int(z // 40.0)
        t1x, t1z = tan(i)
        l1 = math.hypot(t1x, t1z)
        if l1 < 1e-6:
            continue
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for j in grid.get((cx + dx, cz + dz), ()):
                    if j <= i + 2:
                        continue
                    d = math.hypot(x - recs[j][0], z - recs[j][1])
                    if d >= PINCH_D:
                        continue
                    if abs(recs[i][2] - recs[j][2]) >= DY_DUP:
                        continue
                    t2x, t2z = tan(j)
                    l2 = math.hypot(t2x, t2z)
                    if l2 < 1e-6:
                        continue
                    dot = (t1x * t2x + t1z * t2z) / (l1 * l2)
                    if dot > DOT_ANTI:
                        continue
                    pairs.append((i, j, d))
    pairs.sort()
    zones = []
    cur = []
    for p in pairs:
        if cur and (p[0] - cur[-1][0] > 4 or abs(p[1] - cur[-1][1]) > 8):
            zones.append(cur)
            cur = []
        cur.append(p)
    if cur:
        zones.append(cur)
    return zones


def displace_zone(recs, z, need):
    """desplaza la pata de vuelta (indices mayores) de la zona 'need' m
    con desplazamiento pleno dentro y rampa sinusoidal fuera (C0)."""
    j0, j1 = min(p[1] for p in z), max(p[1] for p in z)
    bm_idx = (j0 + j1) // 2
    a_idx = max(0, bm_idx - 2)
    b_idx = min(len(recs) - 1, bm_idx + 2)
    tx = recs[a_idx][0] - recs[b_idx][0]
    tz = recs[a_idx][1] - recs[b_idx][1]
    tl = math.hypot(tx, tz)
    if tl < 1e-6:
        print("  AVISO: tangente nula, pinch saltado")
        return 0
    nx, nz = -tz / tl, tx / tl
    i_mid = z[len(z) // 2][0]
    ax, az = recs[i_mid][0], recs[i_mid][1]
    bx, bz = recs[bm_idx][0], recs[bm_idx][1]
    d0 = math.hypot(bx - ax, bz - az)
    d1 = math.hypot(bx + nx - ax, bz + nz - az)
    if d1 < d0:
        nx, nz = -nx, -nz
    moved = 0
    lo, hi = j0 - TAPER, j1 + TAPER
    for j in range(max(0, lo), min(len(recs) - 1, hi) + 1):
        t = min(1.0, min(j - lo, hi - j) / float(TAPER))
        s = math.sin(t * math.pi / 2.0)
        recs[j][0] += nx * need * s
        recs[j][1] += nz * need * s
        moved += 1
    return moved


def overlap_scan(recs):
    """puntos cuya pata no adyacente mas cercana esta a < 3.5 m a la misma
    cota (dY < 1 m): metrica de solape plano para el A/B."""
    n = len(recs)
    grid = defaultdict(list)
    for i, r in enumerate(recs):
        grid[(int(r[0] // 40.0), int(r[1] // 40.0))].append(i)
    bad = 0
    mind = 1e9
    for i in range(n):
        x, z = recs[i][0], recs[i][1]
        cx, cz = int(x // 40.0), int(z // 40.0)
        best = 1e9
        for dx in (-1, 0, 1):
            for dz in (-1, 0, 1):
                for j in grid.get((cx + dx, cz + dz), ()):
                    if abs(j - i) < 25:
                        continue
                    d = math.hypot(x - recs[j][0], z - recs[j][1])
                    if d < best and abs(recs[i][2] - recs[j][2]) < 1.0:
                        best = d
        if best < 3.5:
            bad += 1
        if best < mind:
            mind = best
    return bad, mind


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else \
        "assets/mundo_japon/roads.bin"
    dst = sys.argv[2] if len(sys.argv) > 2 else src
    recs = load(src)
    bad0, mind0 = overlap_scan(recs)
    print("ANTES: %d pts con solape plano, d min %.2f m" % (bad0, mind0))
    zones = find_zones(recs)
    if not zones:
        print("sin corredores duplicados: nada que hacer")
        return
    for z in zones:
        i0, i1 = z[0][0], z[-1][0]
        j0, j1 = min(p[1] for p in z), max(p[1] for p in z)
        dmin = min(p[2] for p in z)
        print("corredor duplicado: ida [%d..%d] vuelta [%d..%d] "
              "(%d pares, d min %.2f m)" % (i0, i1, j0, j1, len(z), dmin))
        need = SEP_MIN - dmin
        bm_idx = (j0 + j1) // 2
        b_mid = recs[bm_idx]
        # tangente de la vuelta en su punto medio (la vuelta se recorre en
        # indices DECRECIENTES: tangente = recs[bm-2] - recs[bm+2])
        a_idx = max(0, bm_idx - 2)
        b_idx = min(len(recs) - 1, bm_idx + 2)
        tx = recs[a_idx][0] - recs[b_idx][0]
        tz = recs[a_idx][1] - recs[b_idx][1]
        tl = math.hypot(tx, tz)
        if tl < 1e-6:
            print("  AVISO: tangente nula, zona saltada")
            continue
        nx, nz = -tz / tl, tx / tl
        # signo que ALEJA la vuelta de la ida: par (i,j) central de la zona
        a_mid = recs[(i0 + i1) // 2]
        i_mid = z[len(z) // 2][0]
        ax, az = recs[i_mid][0], recs[i_mid][1]
        d0 = math.hypot(b_mid[0] - ax, b_mid[1] - az)
        d1 = math.hypot(b_mid[0] + nx - ax, b_mid[1] + nz - az)
        if d1 < d0:
            nx, nz = -nx, -nz
        moved = 0
        if len(z) >= 8:
            # corredor largo: desplazamiento PLENO dentro de la zona
            # detectada y rampa solo en la region exterior (donde las
            # patas ya divergen); asi los extremos de la zona no quedan
            # tocandose a 1.6-2.7 m
            lo, hi = j0 - TAPER, j1 + TAPER
            for j in range(max(0, lo), min(len(recs) - 1, hi) + 1):
                t = min(1.0, min(j - lo, hi - j) / float(TAPER))
                s = math.sin(t * math.pi / 2.0)
                recs[j][0] += nx * need * s
                recs[j][1] += nz * need * s
                moved += 1
        else:
            # cruce a nivel legitimo: no se toca (moverlo crearia un kink)
            print("  cruce a nivel legitimo, sin cambio")
            continue
        print("  desplazada vuelta (%d pts) %.2f m (dir %.3f, %.3f), "
              "rampa %d pts" % (moved, need, nx, nz, TAPER))

    # pase 2: pinches anti-paralelos (transiciones de rampa de los
    # corredores ya separados: lechos half 5+5 se tocan hasta 10.2 m)
    pinches = find_pinch_zones(recs)
    for z in pinches:
        dmin = min(p[2] for p in z)
        need = SEP_MIN - dmin
        if need <= 0.5:
            continue
        # gate: zonas multi-par o pinches profundos (dmin < 6). Un par
        # solitario marginal (d 6-10.2) suele ser la vera de un cruce a
        # nivel legitimo: moverlo distorsionaria el cruce.
        if len(z) < 2 and dmin >= 6.0:
            print("pinch marginal junto a cruce, sin cambio (d min %.2f m)"
                  % dmin)
            continue
        i0, i1 = z[0][0], z[-1][0]
        j0, j1 = min(p[1] for p in z), max(p[1] for p in z)
        print("pinch anti-paralelo: ida [%d..%d] vuelta [%d..%d] "
              "(%d pares, d min %.2f m)" % (i0, i1, j0, j1, len(z), dmin))
        moved = displace_zone(recs, z, need)
        print("  desplazada vuelta (%d pts) %.2f m, rampa %d pts"
              % (moved, need, TAPER))

    for k in range(1, len(recs)):
        dx = recs[k][0] - recs[k - 1][0]
        dz = recs[k][1] - recs[k - 1][1]
        recs[k][3] = recs[k - 1][3] + math.hypot(dx, dz)
    bad1, mind1 = overlap_scan(recs)
    print("DESPUES: %d pts con solape plano, d min %.2f m"
          % (bad1, mind1))
    save(dst, recs)
    print("escrito %s (%d pts, s final %.1f m)"
          % (dst, len(recs), recs[-1][3]))


if __name__ == "__main__":
    main()
