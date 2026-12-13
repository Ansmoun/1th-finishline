#!/usr/bin/env python3
"""Genera assets/data/creditos.txt para la pantalla de creditos del juego.

Fuentes (unicas fuentes de verdad, no se inventa nada):
  - docs/personajes/vroid_hub/CREDITS.md  (tablas Titulo|Autor|Ficha)
  - assets/cars/LICENSES.md               (tablas de coches SR/VDrift + audio)
  - assets/tuning/llantas/LICENSES.md     (Kenney, CC0: una linea fija)

Regenerable en cualquier momento: python3 tools/gen_creditos.py
El juego solo lee el txt (src/credits.c); si falta, la pantalla avisa.
"""
import os
import re
import sys
import unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "data", "creditos.txt")


def norm(s):
    return "".join(c for c in unicodedata.normalize("NFKD", s.lower())
                   if not unicodedata.combining(c)).strip()


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def md_rows(text):
    rows = []
    for line in text.splitlines():
        s = line.strip()
        if not s.startswith("|") or s.endswith("|--"):
            continue
        cells = [c.strip() for c in s.strip("|").split("|")]
        if len(cells) < 2 or set(cells[0]) <= set("-: "):
            continue
        if norm(cells[0]) in ("titulo", "archivo"):
            continue
        rows.append(cells)
    return rows


def vrm_credits():
    text = read("docs/personajes/vroid_hub/CREDITS.md")
    m_obl = re.search(r"## Cr\u00e9dito OBLIGATORIO.*?\n(.*?)\n## ", text, re.S)
    m_free = re.search(r"## Sin cr\u00e9dito requerido.*?\n(.*?)(\nURL|$)", text, re.S)
    lines = []
    if m_obl:
        for r in md_rows(m_obl.group(1)):
            lines.append('Modelo "%s" \u00a9 %s \u2014 VRoid Hub' % (r[0], r[1]))
    if m_free:
        for r in md_rows(m_free.group(1)):
            lines.append('Modelo "%s" \u00a9 %s \u2014 VRoid Hub (sin credito requerido)' % (r[0], r[1]))
    return lines


def car_credits():
    path = os.path.join(ROOT, "assets", "cars", "LICENSES.md")
    if not os.path.exists(path):
        return []
    text = read("assets/cars/LICENSES.md")
    lines = []
    m_sr = re.search(r"## Stunt Rally.*?\n(.*?)\nImport", text, re.S)
    if m_sr:
        for r in md_rows(m_sr.group(1)):
            lines.append('Coche %s \u00a9 %s (%s) \u2014 Stunt Rally' % (r[0], r[2], r[3]))
    m_vd = re.search(r"## VDrift.*?\n(.*?)\nFormato JOE", text, re.S)
    if m_vd:
        for r in md_rows(m_vd.group(1)):
            lines.append('Coche %s (%s) \u00a9 %s \u2014 VDrift (GPL v3)' % (r[0], r[2], r[3]))
    m_sk = re.search(r"## Sketchfab.*?\n(.*?)\n$", text, re.S)
    if m_sk:
        for r in md_rows(m_sk.group(1)):
            lines.append('Coche %s \u00a9 %s \u2014 Sketchfab (%s)' % (r[0], r[2], r[3]))
    m_au = re.search(r"### Audio\n\n(.*?)\n\n", text, re.S)
    if m_au:
        for r in md_rows(m_au.group(1)):
            lic = r[2] if len(r) > 2 else "-"
            lines.append("Motor assets/cars/%s \u00a9 %s \u2014 VDrift" % (r[0], lic))
    return lines


def audio_credits():
    text = read("assets/audio/LICENSES.md")
    lines = []
    for r in md_rows(text):
        lic = r[2] if len(r) > 2 else "-"
        lines.append("Audio assets/audio/%s \u2014 %s (%s)" % (r[0], r[1], lic))
    return lines


def tuning_piece_credits():
    lines = []
    for rel, etiqueta in (("assets/tuning/rines/LICENSES.md", "Rines"),
                          ("assets/tuning/alerones/LICENSES.md", "Alerones"),
                          ("assets/tuning/bumpers/LICENSES.md", "Bumpers"),
                          ("assets/tuning/interior/LICENSES.md", "Interior"),
                          ("assets/tuning/escapes/LICENSES.md", "Escapes"),
                          ("assets/tuning/capos/LICENSES.md", "Capos"),
                          ("assets/decor/clutter/LICENSES.md", "Decor"),
                          ("assets/decor/calle/LICENSES.md", "Calle"),
                          ("assets/decor/vias/LICENSES.md", "Vias"),
                          ("assets/decor/rocas/LICENSES.md", "Rocas")):
        if not os.path.exists(os.path.join(ROOT, rel)):
            continue
        for r in md_rows(read(rel)):
            lic = r[3] if len(r) > 3 else "-"
            autor = r[2] if len(r) > 2 else "-"
            lines.append("Pieza %s %s \u00a9 %s \u2014 Sketchfab (%s)"
                         % (etiqueta, r[0], autor, lic))
    return lines


def main():
    vrm = vrm_credits()
    cars = car_credits()
    audio = audio_credits()
    piezas = tuning_piece_credits()
    if not vrm:
        print("ERROR: no se extrajeron creditos VRM", file=sys.stderr)
        return 1
    cars_lic = os.path.join(ROOT, "assets", "cars", "LICENSES.md")
    if os.path.exists(cars_lic) and len(cars) < 14:
        print("ERROR: creditos de coches incompletos (%d)" % len(cars), file=sys.stderr)
        return 1
    out = []
    out.append("CREDITOS DE ASSETS \u2014 ShakoTan")
    out.append("(generado por tools/gen_creditos.py; editar las fuentes, no este archivo)")
    out.append("")
    out.append("== PERSONAJES VRM (crédito obligatorio, VRoid Hub)")
    out.extend(vrm)
    out.append("")
    out.append("== COCHES")
    out.extend(cars)
    out.append("")
    out.append("== MUSICA Y SFX")
    out.extend(audio)
    out.append("")
    out.append("== LLANTAS DE TUNING")
    out.append("Llantas wheel-1..8 de Kenney Car Kit v3.1 \u00a9 Kenney \u2014 CC0 1.0")
    out.append("(kenney.nl / opengameart.org/content/car-kit; atribucion no exigida)")
    out.append("")
    out.append("== PIEZAS DE TUNING (GLB)")
    out.extend(piezas)
    out.append("")
    out.append("== BRANDING (obra propia del proyecto)")
    out.append("Icono y banner de branding \u2014 generados por tools/branding_snap.c (CC0 1.0)")
    out.append("")
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    n_obl = sum(1 for l in vrm if "sin credito" not in l)
    print("creditos.txt: %d VRM (%d obligatorio), %d filas de coches/audio/musica"
          % (len(vrm), n_obl, len(cars)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
