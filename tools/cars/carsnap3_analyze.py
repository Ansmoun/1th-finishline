#!/usr/bin/env python3
"""Analisis numerico de carsnap3 (docs/HALLAZGO_UV_VFLIP.md #2A/#2B).

uso: carsnap3_analyze.py <carsnap3_raw.png> <carsnap3_tex.png>

Pipeline verificado (raylib 6 PLATFORM_MEMORY + rlsw + LoadImageFromScreen):
el framebuffer leido sale INVERTIDO en Y y con R/B intercambiados. Este script
aplica ambas correcciones y verifica donde caen los marcadores de mundo.
"""
import sys
import numpy as np
from PIL import Image

raw = np.array(Image.open(sys.argv[1]).convert('RGB')).astype(int)
tex = np.array(Image.open(sys.argv[2]).convert('RGB')).astype(int)

img = raw[::-1, :, ::-1]  # corregir flip Y + swap R/B
H, W, _ = img.shape


def mask(m, c, tol=60):
    return (np.abs(m - np.array(c)).sum(axis=2) < tol)


red = mask(img, (205, 45, 45))
blue = mask(img, (45, 45, 205))
cx = W // 2
res = {}
ys, _ = np.nonzero(red[:, cx - 60:cx + 60])
res['esfera ROJA (arriba +Y)'] = ys.mean() if len(ys) else None
ys, _ = np.nonzero(blue[:, cx - 60:cx + 60])
res['esfera AZUL (suelo)'] = ys.mean() if len(ys) else None
ys, _ = np.nonzero(red[:, :cx - 120])
res['cilindro ROJO (frente -Z)'] = ys.mean() if len(ys) else None
ys, _ = np.nonzero(blue[:, cx + 120:])
res['cilindro AZUL (cola +Z)'] = ys.mean() if len(ys) else None

print('Imagen corregida (flip Y + swap R/B aplicados):')
for k, v in res.items():
    print(f'  {k}: fila media {v:.0f}' if v is not None else f'  {k}: no detectado')

ok_a = (res['esfera ROJA (arriba +Y)'] is not None
        and res['esfera AZUL (suelo)'] is not None
        and res['esfera ROJA (arriba +Y)'] < res['esfera AZUL (suelo)'])
print(f'A) orientacion vertical: {"OK (derecha)" if ok_a else "BOCA ABAJO"}')

grad_top_red = tex[2, 4][0] > tex[2, 4][2]
quad = img[:, int(W * 0.15):int(W * 0.40)]
nonbg = (np.abs(quad - np.array((30, 30, 30))).sum(axis=2) > 90) \
    & (np.abs(quad - np.array((60, 60, 60))).sum(axis=2) > 25)
ys, xs = np.nonzero(nonbg)
if len(ys):
    rows = np.unique(ys)
    r_top, r_bot = rows.min(), rows.max()
    top_r = quad[r_top:r_top + 6][..., 0].mean()
    bot_r = quad[r_bot - 6:r_bot][..., 0].mean()
    red_top = top_r > quad[r_top:r_top + 6][..., 2].mean()
    print(f'B) cuadro de gradiente: filas {r_top}-{r_bot}; '
          f'R arriba={top_r:.0f} R abajo={bot_r:.0f}')
    conv = 'IDENTIDAD (fila 0 de la imagen = V bajo)' if red_top else 'INVERTIDO'
    print(f'   muestreo V: {conv}')
else:
    print('B) cuadro de gradiente no detectado')
