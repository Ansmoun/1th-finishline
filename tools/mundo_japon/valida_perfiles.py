"""Valida el ajuste de cota en cruces (backlog #6) sobre JPN_DUMP_PROFILES.

Para cada via secundaria, en los puntos a <20 m del lecho principal la
diferencia de cota debe ser ~0 (lecho compartido) y la pendiente local
introducida por la rampa debe quedar <= 18%.

Uso: python3 tools/mundo_japon/valida_perfiles.py /tmp/perfiles.json
"""
import json
import math
import sys


def main():
    profiles = json.load(open(sys.argv[1]))
    main_pr = profiles[0]
    mx = [p[0] for p in main_pr['pts']]
    my = [p[1] for p in main_pr['pts']]
    mz = main_pr['z']
    worst_dz = 0.0
    worst_g = 0.0
    n_near = 0
    for pr in profiles[1:]:
        pts = pr['pts']
        zs = pr['z']
        for i, (x, y) in enumerate(pts):
            best = 1e18
            bj = 0
            for j in range(0, len(mx), 2):
                d = (mx[j] - x) ** 2 + (my[j] - y) ** 2
                if d < best:
                    best = d
                    bj = j
            d = math.sqrt(best)
            if d < 20.0:
                n_near += 1
                worst_dz = max(worst_dz, abs(zs[i] - mz[bj]))
            if 0 < i < len(pts) - 1 and d < 80.0:
                ds = math.hypot(pts[i + 1][0] - pts[i - 1][0],
                                pts[i + 1][1] - pts[i - 1][1])
                if ds > 1e-6:
                    worst_g = max(worst_g,
                                  abs(zs[i + 1] - zs[i - 1]) / ds)
    print(f'puntos de vias secundarias a <20 m del lecho principal: {n_near}')
    print(f'  peor |dz| contra el lecho principal: {worst_dz:.2f} m (esperado <0.5)')
    print(f'  peor pendiente local cerca de cruces (<80 m): {worst_g * 100:.1f}% (esperado <=18%)')
    if worst_dz < 0.5 and worst_g <= 0.18:
        print('CRUCES OK (cota compartida)')
        return 0
    print('CRUCES CON DESVIACION')
    return 1


if __name__ == '__main__':
    sys.exit(main())
