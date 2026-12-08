#!/usr/bin/env python3
"""Verificacion numerica del criterio B1 (pintura SOLO carroceria) sobre
las capturas de tools/cars/paint_snap.c en docs/verificacion/pintura/.

Criterios (ORDEN-ALFA B1, por coche):
  1. La pintura de carroceria cambia píxeles: diff(orig, body) > 5000.
  2. Las lineas de contorno NO cambian: los píxeles oscuros (contorno)
     de orig siguen oscuros en body (perdida < 1% del contorno).
  3. La restauracion persiste: diff(reload, body) < 0.2% del area del
     coche (tolerancia al quirk RLSW del primer modelo cargado, TECNICAS
     §15: cristal magenta solo en la primera carga).

Las capturas de RLSW salen con canales BGR (TECNICAS §14.2); el conteo
de oscuros es invariante al orden de canales. Uso:
    python3 tools/cars/verifica_pintura.py
"""
import os
import sys

import numpy as np
from PIL import Image

BASE = os.path.join(os.path.dirname(__file__), "..", "..",
                    "docs", "verificacion", "pintura")
CARS = ["evo9", "sr_xz"]
DARK_TH = 60          # luminancia < 60 = contorno/linea oscura
DIFF_TH = 12          # suma de canales > 12 = pixel distinto
MIN_PAINT = 5000      # px que debe mover la pintura
CONTOUR_LOSS_MAX = 0.01   # 1% del contorno
RELOAD_TOL = 0.002        # 0.2% del area del coche


def load(name):
    return np.asarray(Image.open(os.path.join(BASE, name)).convert("RGB"),
                      dtype=np.int16)


def diff_mask(a, b):
    return np.abs(a - b).sum(axis=2) > DIFF_TH


def car_area(a):
    """Zona del coche: columnas/ filas con contenido no-fondo (fondo gris
    128 plano). Devuelve mask bool."""
    return np.abs(a - 128).sum(axis=2) > 20


failures = 0
for car in CARS:
    orig = load(f"{car}_1_original.png")
    body = load(f"{car}_2_body_rojo.png")
    reload_ = load(f"{car}_4_reload.png")

    n_paint = int(diff_mask(orig, body).sum())
    ok1 = n_paint > MIN_PAINT
    print(f"{car}: pintura orig->body {n_paint} px "
          f"({'OK' if ok1 else 'FAIL'} > {MIN_PAINT})")
    failures += 0 if ok1 else 1

    dark_o = (orig.sum(axis=2) / 3.0) < DARK_TH
    dark_b = (body.sum(axis=2) / 3.0) < DARK_TH
    lost = int((dark_o & ~dark_b).sum())
    total = int(dark_o.sum())
    ratio = lost / max(total, 1)
    ok2 = ratio < CONTOUR_LOSS_MAX
    print(f"{car}: contorno {total} px oscuros, perdidos {lost} "
          f"({ratio*100:.2f}%) {'OK' if ok2 else 'FAIL'}")
    failures += 0 if ok2 else 1

    n_rel = int(diff_mask(reload_, body).sum())
    area = int(car_area(body).sum())
    rel_ratio = n_rel / max(area, 1)
    ok3 = rel_ratio < RELOAD_TOL
    print(f"{car}: reload-vs-body {n_rel} px de {area} "
          f"({rel_ratio*100:.3f}%) {'OK' if ok3 else 'FAIL'}")
    failures += 0 if ok3 else 1

print("TODO OK" if failures == 0 else f"FALLOS: {failures}")
sys.exit(0 if failures == 0 else 1)
