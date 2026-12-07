#!/usr/bin/env python3
"""M4 (IA propone -> HUMANO aprueba): clasificacion de la ruta en regiones.

Lee assets/mundo_japon/roads.bin y meta.json, clasifica cada punto de la
ruta como ciudad / touge / rural y fusiona en spans continuos (minimo
SPAN_MIN_M). Emite:

  build/propuesta_regiones.json  <- datos candidatos para el fraccionamiento
  resumen por stdout para el dictamen

Criterios (a aprobar por HUMANO):
  - ciudad: dentro del radio de los centros de pueblo (meta)
  - touge: pendiente media local >= TOUGE_GRADE o cota sobre la base
  - rural: resto
"""
import json
import os
import struct
import sys

ASSET_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                         "..", "..", "assets", "mundo_japon")
OUT_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "..", "build", "propuesta_regiones.json")

SPAN_MIN_M = 250.0        # ninguna region dura menos de esto
TOUGE_GRADE = 0.045       # pendiente sostenida 4.5%
TOUGE_ALT = 55.0          # o cota > base + 55 m
WINDOW = 12               # puntos (~8 m c/u) para medias locales
BASE_PCT = 12.0           # percentil de cota = "base" del valle


def read_roads(path):
    """Formato real de roads.bin (ver japon_test.c): u32 n, u32 version y
    por punto 4 floats (x,z,y,s) + 2 bytes (wall,flags) + 2 floats (halfL,
    halfR). El parser viejo leia 16+1 bytes por punto: desincronizaba y
    producia cota/pendiente basura."""
    with open(path, "rb") as f:
        (n,) = struct.unpack("<I", f.read(4))
        f.read(4)
        recs = []
        for _ in range(n):
            x, z, y, s = struct.unpack("<ffff", f.read(16))
            f.read(2)
            f.read(8)
            recs.append((x, z, y, s))
    return recs


def classify(recs, towns):
    n = len(recs)
    alt = [r[2] for r in recs]
    base = sorted(alt)[int(n * BASE_PCT / 100.0)]
    labels = []
    for i, (x, z, y, s) in enumerate(recs):
        a = max(0, i - WINDOW)
        b = min(n - 1, i + WINDOW)
        ds = recs[b][3] - recs[a][3]
        dy = recs[b][2] - recs[a][2]
        grade = abs(dy) / ds if ds > 1.0 else 0.0
        lab = "rural"
        for cx, cz, r in towns:
            if (x - cx) ** 2 + (z - cz) ** 2 < r * r:
                lab = "ciudad"
                break
        if lab == "rural" and (grade >= TOUGE_GRADE or y - base >= TOUGE_ALT):
            lab = "touge"
        labels.append(lab)
    return labels, base


def spans(recs, labels, min_len):
    out = []
    start = 0
    for i in range(1, len(labels) + 1):
        if i == len(labels) or labels[i] != labels[start]:
            s0 = recs[start][3]
            s1 = recs[i - 1][3]
            out.append([labels[start], s0, s1])
            start = i
    merged = []
    for sp in out:
        if merged and (sp[2] - sp[1]) < min_len:
            merged[-1][2] = sp[2]
        elif merged and merged[-1][0] == sp[0]:
            merged[-1][2] = sp[2]
        else:
            merged.append(sp)
    return merged


def main():
    recs = read_roads(os.path.join(ASSET_DIR, "roads.bin"))
    meta = json.load(open(os.path.join(ASSET_DIR, "meta.json")))
    towns = []
    jp = meta.get("japon", meta)
    for key in ("town", "town2"):
        t = jp.get(key) or meta.get(key)
        if isinstance(t, dict) and "x" in t:
            towns.append((t["x"], t["z"], t.get("r", 800.0)))
    if not towns:
        towns = [(4899.64, 9625.81, 820.0), (1118.79, 20410.69, 1600.0)]
    labels, base = classify(recs, towns)
    sp = spans(recs, labels, SPAN_MIN_M)
    total = recs[-1][3]
    resumen = {}
    for lab, s0, s1 in sp:
        resumen[lab] = resumen.get(lab, 0.0) + (s1 - s0)
    doc = {
        "version": 1,
        "propuesta": "BRAVO (IA) - pendiente aprobacion HUMANO",
        "criterios": {
            "ciudad": "radio %.0f/%.0f m de los centros del meta" % (towns[0][2], towns[1][2]),
            "touge": "pendiente >= %.1f%% sostenida (~%d pts) o cota >= base+%.0f m" % (TOUGE_GRADE * 100, 2 * WINDOW, TOUGE_ALT),
            "rural": "resto",
            "span_min_m": SPAN_MIN_M,
        },
        "base_m": round(base, 1),
        "route_len_m": round(total, 1),
        "spans": [
            {"region": lab, "s0": round(s0, 1), "s1": round(s1, 1),
             "len_m": round(s1 - s0, 1)}
            for lab, s0, s1 in sp
        ],
    }
    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    with open(OUT_PATH, "w") as f:
        json.dump(doc, f, indent=1, ensure_ascii=False)
    print("M4 propuesta: ruta %.1f km, base %.1f m" % (total / 1000.0, base))
    for lab in ("ciudad", "touge", "rural"):
        pct = 100.0 * resumen.get(lab, 0.0) / total
        print("  %-7s %6.1f%% (%4.1f km) en %d spans" % (
            lab, pct, resumen.get(lab, 0.0) / 1000.0,
            sum(1 for l, _, _ in sp if l == lab)))
    print("  -> %s (%d spans)" % (OUT_PATH, len(sp)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
