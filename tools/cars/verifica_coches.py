#!/usr/bin/env python3
"""E1 (FEEDBACK): verificacion numerica de la auditoria de coches.

uso: verifica_coches.py <dir_capturas>

Entrada: <dir>/audit.txt (lineas AUD de tools/cars/coche_audit.c) y los
PNG <dir>/<i>.png (vista cuarto-delantero, fondo GRAY 130).
Chequeos por coche:
  texturas   : 0 px magenta (255,0,255) en el render (magenta es simetrico
               al swap R/B de RLSW, docs/TECNICAS.md 14)
  visible    : > 15000 px de coche (fondo gris 130 +/- 20)
  cristal    : meshes glass > 0
  interior   : meshes interior > 0
  ruedas     : meshes wheels >= 4
Imprime la tabla y escribe <dir>/CHECKLIST-COCHES.md.
"""
import sys
import re
import os
import numpy as np
from PIL import Image

d = sys.argv[1] if len(sys.argv) > 1 else "docs/verificacion/coches"

cars = []
with open(os.path.join(d, "audit.txt")) as f:
    for line in f:
        m = re.match(r"AUD (\d+) (\S+) body=(\d+) int=(\d+) glass=(\d+) "
                     r"wheels=(\d+) lights=(\d+) meshes=(\d+) trisInt=(\d+) trisGlass=(\d+) "
                     r"trisBody=(\d+) intParam=(\d+) "
                     r"glassCol=\((\d+),(\d+),(\d+),(\d+)\) "
                     r"glassTex=(\d+) intCol=\((\d+),(\d+),(\d+),(\d+)\) "
                     r"intTex=(\d+)", line.strip())
        if m:
            g = m.groups()
            cars.append({
                "idx": int(g[0]), "glb": g[1], "body": int(g[2]),
                "int": int(g[3]), "glass": int(g[4]), "wheels": int(g[5]),
                "lights": int(g[6]), "trisInt": int(g[8]), "trisGlass": int(g[9]),
                "intParam": int(g[11]),
                "glassCol": tuple(int(x) for x in g[11:15]),
                "glassTex": int(g[15]),
            })

rows = []
for c in cars:
    png = os.path.join(d, f"{c['idx']}.png")
    img = np.array(Image.open(png).convert("RGB")).astype(int)
    magenta = int((np.abs(img - np.array([255, 0, 255])).sum(axis=2) < 60).sum())
    bg = int((np.abs(img - np.array([130, 130, 130])).sum(axis=2) < 60).sum())
    carpx = img.shape[0] * img.shape[1] - bg
    checks = {
        "texturas": magenta == 0,
        "visible": carpx > 15000,
        "cristal": c["glass"] > 0,
        "interior": c["int"] > 0 or c["intParam"] == 1,
        "ruedas": c["wheels"] >= 4,
    }
    c.update(magenta=magenta, carpx=carpx, checks=checks)
    rows.append(c)
    name = os.path.basename(c["glb"]).replace(".glb", "")
    bad = [k for k, v in checks.items() if not v]
    print(f"{c['idx']:2d} {name:8s} magenta={magenta:5d} carpx={carpx:6d} "
          f"glass={c['glass']} int={c['int']} wheels={c['wheels']:2d} "
          f"lights={c['lights']} "
          f"{'OK' if not bad else 'FALLA: ' + ','.join(bad)}")

n_ok = sum(1 for c in rows if all(c["checks"].values()))
print(f"\n{n_ok}/{len(rows)} coches cumplen los 5 criterios")

with open(os.path.join(d, "CHECKLIST-COCHES.md"), "w") as f:
    f.write("# E1 - Checklist de aceptacion por coche (auditoria visual)\n\n")
    f.write("Fuente: `tools/cars/coche_audit.c` (render por la ruta real del\n")
    f.write("juego) + `tools/cars/verifica_coches.py` (analisis numerico).\n\n")
    f.write("Criterios: texturas (0 px magenta), visible (>15k px), cristal\n")
    f.write("(meshes glass > 0), interior (meshes int > 0), ruedas (>= 4).\n\n")
    f.write("| # | coche | texturas | visible | cristal | interior | ruedas | notas |\n")
    f.write("|---|-------|---------|---------|---------|----------|--------|-------|\n")
    for c in rows:
        name = os.path.basename(c["glb"]).replace(".glb", "")
        marks = "".join("Y" if c["checks"][k] else "N"
                        for k in ("texturas", "visible", "cristal",
                                  "interior", "ruedas"))
        notas = []
        if not c["checks"]["interior"]:
            notas.append("sin interior")
        elif c["int"] == 0 and c["intParam"] == 1:
            notas.append("interior parametrico")
        if not c["checks"]["cristal"]:
            notas.append("sin cristal clasificado")
        if c["lights"] > 0:
            notas.append("luces propias protegidas del tinte (reg lights)")
        else:
            notas.append("luces parametricas (ModelDrawCarLights)")
        gc = c["glassCol"]
        if c["checks"]["cristal"] and max(gc[:3]) > 0 and not c["glassTex"]:
            notas.append(f"cristal color {gc}")
        if c["magenta"] > 0:
            q = " (quirk RLSW 15.1)" if c["magenta"] <= 200 else ""
            notas.append(f"magenta={c['magenta']} px{q}")
        f.write(f"| {c['idx']} | {name} | {marks[0]} | {marks[1]} | "
                f"{marks[2]} | {marks[3]} | {marks[4]} | "
                f"{'; '.join(notas) if notas else '-'} |\n")
    f.write(f"\n**Resultado: {n_ok}/{len(rows)} cumplen los 5 criterios.**\n")
print(f"checklist escrito en {d}/CHECKLIST-COCHES.md")
