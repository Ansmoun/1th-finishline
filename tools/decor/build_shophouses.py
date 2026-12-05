#!/usr/bin/env python3
"""Generador procedural de shophouses Shōwa para el pueblo de Gunma.

Emite GLBs 2.0 paramétricos (Y-up, apoyo y=0, colores por material via
baseColorFactor, cero texturas — igual que el set de naturaleza). Las
reglas de diseño salen del brief estético de docs/verificacion/props_eval/
PROPS_EVAL.md:

- Fachada estrecha, 1-2 plantas, frente a la calle en +Z.
- Tejado kawara a dos aguas con frontón hacia la calle (estilo minka de
  Gunma) o capirote plano en la variante urbana.
- Bajo comercial: banda de madera, escaparate de vidrio, pilares, toldo
  y panel de letrero (el letrero recibirá textura de kanji mas adelante).
- Paleta Gunma: muros crema/beige, madera oscura, techo gris-azul,
  acentos rojo/verde.

Uso: python3 build_shophouses.py <outdir> [variante ...]
Variantes: a (2 plantas, crema, toldo rojo), b (1 planta, beige, toldo
verde), todas por defecto.
"""
import json
import math
import os
import struct
import sys

PALETA = {
    "wall_cream": (0.93, 0.89, 0.80),
    "wall_beige": (0.88, 0.83, 0.70),
    "wood_dark": (0.42, 0.31, 0.22),
    "wood_beam": (0.56, 0.43, 0.30),
    "roof_kawara": (0.23, 0.27, 0.31),
    "glass": (0.27, 0.34, 0.41),
    "awning_red": (0.78, 0.28, 0.24),
    "awning_green": (0.36, 0.52, 0.38),
    "sign_white": (0.88, 0.85, 0.79),
}


class Builder:
    def __init__(self):
        self.verts = []
        self.groups = {}

    def _tri(self, mat, a, b, c):
        # normal plana por triangulo (counter-clockwise visto desde fuera)
        u = [b[i] - a[i] for i in range(3)]
        v = [c[i] - a[i] for i in range(3)]
        n = [u[1] * v[2] - u[2] * v[1],
             u[2] * v[0] - u[0] * v[2],
             u[0] * v[1] - u[1] * v[0]]
        l = math.sqrt(n[0] ** 2 + n[1] ** 2 + n[2] ** 2) or 1.0
        n = [x / l for x in n]
        for p in (a, b, c):
            self.verts.append((p[0], p[1], p[2], n[0], n[1], n[2]))
        g = self.groups.setdefault(mat, [])
        base = len(self.verts) - 3
        g.extend((base, base + 1, base + 2))

    def quad(self, mat, a, b, c, d):
        self._tri(mat, a, b, c)
        self._tri(mat, a, c, d)

    def box(self, mat, x0, x1, y0, y1, z0, z1):
        self.quad(mat, (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))
        self.quad(mat, (x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0))
        self.quad(mat, (x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0))
        self.quad(mat, (x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1))
        self.quad(mat, (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0))

    def write_glb(self, path, name):
        out_v = [(v[0], v[1], v[2]) for v in self.verts]
        out_n = [(v[3], v[4], v[5]) for v in self.verts]
        bin_pos = b"".join(struct.pack("<fff", *v) for v in out_v)
        bin_nor = b"".join(struct.pack("<fff", *n) for n in out_n)
        bin_uvs = b"\0" * (len(out_v) * 8)
        bin_idx = b""
        for idx in self.groups.values():
            bin_idx += b"".join(struct.pack("<I", i) for i in idx)
        if len(bin_idx) % 4:
            bin_idx += b"\0" * (4 - len(bin_idx) % 4)

        def pad(b):
            return b + b"\0" * ((4 - len(b) % 4) % 4)

        blob, views, acc = b"", [], []
        for data, target in ((bin_pos, 34962), (bin_nor, 34962),
                             (bin_uvs, 34962)):
            views.append({"buffer": 0, "byteOffset": len(blob),
                          "byteLength": len(data), "target": target})
            blob += pad(data)
        acc.append({"bufferView": 0, "componentType": 5126,
                    "count": len(out_v), "type": "VEC3",
                    "min": [min(v[i] for v in out_v) for i in range(3)],
                    "max": [max(v[i] for v in out_v) for i in range(3)]})
        acc.append({"bufferView": 1, "componentType": 5126,
                    "count": len(out_n), "type": "VEC3"})
        acc.append({"bufferView": 2, "componentType": 5126,
                    "count": len(out_v), "type": "VEC2"})
        base = 0
        for gi, (mat, idx) in enumerate(self.groups.items()):
            n = len(idx)
            acc.append({"bufferView": 3 + gi, "componentType": 5125,
                        "count": n, "type": "SCALAR"})
            data = b"".join(struct.pack("<I", i) for i in idx)
            if len(data) % 4:
                data += b"\0" * (4 - len(data) % 4)
            views.append({"buffer": 0, "byteOffset": len(blob),
                          "byteLength": len(data), "target": 34963})
            blob += pad(data)
            base += n
        materials = []
        for gi, mat in enumerate(self.groups):
            k = PALETA[mat]
            materials.append({
                "pbrMetallicRoughness": {
                    "baseColorFactor": [k[0], k[1], k[2], 1.0],
                    "metallicFactor": 0.0, "roughnessFactor": 1.0,
                },
                "name": mat,
            })
        prims = []
        for gi in range(len(self.groups)):
            prims.append({
                "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
                "indices": 3 + gi, "material": gi, "mode": 4,
            })
        gltf = {
            "asset": {"version": "2.0",
                      "generator": "build_shophouses.py (1th-finishline)"},
            "scene": 0, "scenes": [{"nodes": [0]}],
            "nodes": [{"mesh": 0, "name": name}],
            "meshes": [{"primitives": prims}],
            "materials": materials,
            "accessors": acc, "bufferViews": views,
            "buffers": [{"byteLength": len(blob)}],
        }
        js = json.dumps(gltf, separators=(",", ":")).encode()
        js += b" " * ((4 - len(js) % 4) % 4)
        total = 12 + 8 + len(js) + 8 + len(blob)
        with open(path, "wb") as f:
            f.write(struct.pack("<4sII", b"glTF", 2, total))
            f.write(struct.pack("<I4s", len(js), b"JSON"))
            f.write(js)
            f.write(struct.pack("<I4s", len(blob), b"BIN\0"))
            f.write(blob)
        tris = sum(len(g) for g in self.groups.values()) // 3
        print("%s -> %s (%d tris, %d materiales, %.1f KB)"
              % (name, os.path.basename(path), tris, len(materials),
                 total / 1024.0))


def shophouse(b, W=6.0, D=5.0, floors=2, wall="wall_cream",
              awning="awning_red", gable_front=True):
    h1 = 3.0
    h2 = 2.6
    top = h1 + (h2 if floors >= 2 else 0.0)
    # cuerpo del edificio (muros crema), frente en z=0
    b.box(wall, -W / 2, W / 2, 0.0, top, -D, 0.0)
    # banda de madera del bajo comercial
    b.box("wood_dark", -W / 2 + 0.15, W / 2 - 0.15, 0.0, 0.5, 0.0, 0.08)
    # escaparate de vidrio del bajo
    b.box("glass", -W / 2 + 0.5, W / 2 - 0.5, 0.55, 2.35, 0.0, 0.08)
    # pilares de madera del escaparate
    for x in (-W / 2 + 0.35, W / 2 - 0.35):
        b.box("wood_beam", x - 0.09, x + 0.09, 0.5, 2.4, 0.0, 0.14)
    # dintel de madera sobre el escaparate
    b.box("wood_beam", -W / 2 + 0.15, W / 2 - 0.15, 2.35, 2.55, 0.0, 0.14)
    # panel de letrero bajo el alero del piso 1
    b.box("sign_white", -W / 2 + 0.6, W / 2 - 0.6, 2.55, 2.95, 0.0, 0.10)
    # toldo inclinado sobre el escaparate (normal hacia arriba-afuera)
    y0, y1 = 2.5, 2.2
    b.quad(awning, (-W / 2 + 0.2, y1, 0.95), (W / 2 - 0.2, y1, 0.95),
           (W / 2 - 0.2, y0, 0.12), (-W / 2 + 0.2, y0, 0.12))
    # puerta lateral de madera
    b.box("wood_dark", W / 2 - 1.1, W / 2 - 0.25, 0.0, 2.1, 0.0, 0.08)
    if floors >= 2:
        # dos ventanas con marco de madera en el piso 2
        for x0 in (-W / 2 + 0.9, 0.6):
            b.box("wood_dark", x0 - 0.12, x0 + 1.5 + 0.12, 3.35, 4.85,
                  0.0, 0.06)
            b.box("glass", x0, x0 + 1.5, 3.45, 4.75, 0.0, 0.09)
        # friso de madera bajo el alero
        b.box("wood_beam", -W / 2 + 0.15, W / 2 - 0.15, top - 0.25, top,
              0.0, 0.06)
    # tejado kawara a dos aguas, fronton hacia la calle (+Z, estilo minka)
    ridge_y = top + 1.7
    ov = 0.35
    xe = W / 2 + ov
    zb, zf = -D - ov, ov
    b.quad("roof_kawara", (-xe, top + 0.05, zb), (0.0, ridge_y, zb),
           (0.0, ridge_y, zf), (-xe, top + 0.05, zf))
    b.quad("roof_kawara", (xe, top + 0.05, zb), (xe, top + 0.05, zf),
           (0.0, ridge_y, zf), (0.0, ridge_y, zb))
    # sofitos: cierran el hueco del alero entre muro y techo
    for s in (-1, 1):
        b.quad("wood_beam", (s * xe, top + 0.05, zb), (s * xe, top + 0.05, zf),
               (s * W / 2, top, zf), (s * W / 2, top, zb))
    # fronton (triangulo) hacia la calle con vigas de madera
    b._tri(wall, (-W / 2, top, 0.0), (W / 2, top, 0.0), (0.0, ridge_y, 0.0))
    b._tri(wall, (W / 2, top, -D), (-W / 2, top, -D), (0.0, ridge_y, -D))
    # viga del caballete y brochales del fronton (composicion de vigas minka)
    b.box("wood_beam", -0.1, 0.1, ridge_y - 0.12, ridge_y, -0.10, 0.10)
    for s in (-1, 1):
        x0, x1 = min(s * W / 2, 0.0), max(s * W / 2, 0.0)
        b.box("wood_beam", x0, x1, top - 0.08, top + 0.08, -0.10, 0.10)


VARIANTS = {
    "a": dict(W=6.0, D=5.0, floors=2, wall="wall_cream",
              awning="awning_red"),
    "b": dict(W=5.0, D=4.5, floors=1, wall="wall_beige",
              awning="awning_green"),
}


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    outdir = sys.argv[1]
    os.makedirs(outdir, exist_ok=True)
    names = sys.argv[2:] or list(VARIANTS)
    for n in names:
        p = VARIANTS[n]
        b = Builder()
        shophouse(b, **p)
        b.write_glb(os.path.join(outdir, "shophouse_%s.glb" % n),
                    "shophouse_%s" % n)


if __name__ == "__main__":
    main()
