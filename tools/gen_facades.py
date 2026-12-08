#!/usr/bin/env python3
"""P22a: atlas de fachadas para los chunks de edificios (assets/mundo_japon/facades.png).

Una textura 256x256 = UNA planta de 3.0 m x 3.1 m. Mapeo usado por
EmitBuilding (src/japon.c):
  u = uoff + metros horizontales / 3.0   (TEXTURE_WRAP_REPEAT)
  v = metros verticales sobre el zocalo / 3.1
Techo, zocalo, parapeto y quads de ventana emisiva muestrean con UV fijo el
punto de muro liso (PIL 40,140 -> u,v = 0.15625,0.546875); su color lo da el
color de vertice multiplicado por ese texel (~0.91).

El mosaico debe ser continuo al envolver: losa partida entre el borde
superior y el inferior, ventana centrada con margen a ambos lados.

Salida determinista: dos corridas producen bytes identicos.
Uso: python3 tools/gen_facades.py [ruta_salida]
"""
import os
import sys

from PIL import Image, ImageDraw

SIZE = 256

WALL = (232, 229, 221)
FRAME = (198, 196, 190)
GLASS = (58, 64, 82)
GLASS_HI = (86, 94, 114)
SILL = (176, 173, 167)
SLAB = (208, 205, 197)


def make_tile():
    img = Image.new("RGB", (SIZE, SIZE), WALL)
    d = ImageDraw.Draw(img)

    # losa partida entre bordes: continua al envolver verticalmente
    d.rectangle([0, 0, 255, 2], fill=SLAB)
    d.rectangle([0, 253, 255, 255], fill=SLAB)

    # ventana centrada con margen a ambos lados (continua al envolver en u)
    d.rectangle([104, 92, 152, 206], fill=FRAME)
    d.rectangle([110, 98, 146, 200], fill=GLASS)
    d.line([(110, 148), (146, 148)], fill=GLASS_HI, width=3)
    d.line([(126, 98), (126, 200)], fill=GLASS_HI, width=2)
    d.rectangle([100, 206, 156, 214], fill=SILL)
    return img


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "assets",
        "mundo_japon", "facades.png")
    img = make_tile()
    img.save(out, optimize=True)
    print("facades.png: %s (%d bytes)" % (out, os.path.getsize(out)))


if __name__ == "__main__":
    main()
