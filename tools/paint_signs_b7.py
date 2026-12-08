from PIL import Image, ImageDraw
import numpy as np

im = Image.open('assets/mundo_japon/signs.png').convert('RGBA')
a = np.asarray(im)
right = a[:, 160:, 3]
print("px opacos en mitad derecha antes:", int((right > 10).sum()))

d = ImageDraw.Draw(im)
RED = (200, 30, 30, 255)
WHITE = (245, 245, 245, 255)
BLACK = (30, 30, 34, 255)

cx, cy = 192, 40
d.regular_polygon((cx, cy, 30), 3, rotation=180, fill=RED)
d.regular_polygon((cx, cy, 22), 3, rotation=180, fill=WHITE)

W = 4
DIG = {'0': 'abcdef', '1': 'bc', '2': 'abged', '3': 'abgcd', '4': 'fgbc',
       '5': 'afgcd', '6': 'afgedc', '7': 'abc', '8': 'abcdefg', '9': 'abcfgd'}


def stroke_h(x0, x1, y):
    d.rectangle([x0, y - W // 2, x1, y + W // 2], fill=BLACK)


def stroke_v(x, y0, y1):
    d.rectangle([x - W // 2, y0, x + W // 2, y1], fill=BLACK)


def char_draw(x0, y0, h, segs):
    t, s, b = y0, y0 + h // 2, y0 + h
    xr = x0 + int(h * 0.55)
    if 'a' in segs: stroke_h(x0, xr, t)
    if 'g' in segs: stroke_h(x0, xr, s)
    if 'd' in segs: stroke_h(x0, xr, b)
    if 'f' in segs: stroke_v(x0, t, s)
    if 'b' in segs: stroke_v(xr, t, s)
    if 'e' in segs: stroke_v(x0, s, b)
    if 'c' in segs: stroke_v(xr, s, b)


def num(x0, y0, h, s):
    step = int(h * 0.45)
    for k, ch in enumerate(s):
        char_draw(x0 + k * step, y0, h, DIG[ch])


cx, cy = 192, 112
d.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], fill=WHITE, outline=RED, width=7)
num(cx - 18, cy - 11, 22, "50")

cx, cy = 192, 184
d.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], fill=WHITE, outline=RED, width=7)
num(cx - 18, cy - 11, 22, "60")

im.save('assets/mundo_japon/signs.png')

a = np.asarray(im.convert('RGBA'))
tiles = {'ceda': (162, 10, 222, 70), 'v50': (162, 82, 222, 142),
         'v60': (162, 154, 222, 214)}
for name, (x0, y0, x1, y1) in tiles.items():
    blk = a[y0:y1, x0:x1]
    op = (blk[:, :, 3] > 128).mean()
    mean = blk[:, :, 3][blk[:, :, 3] > 128]
    mrgb = blk[:, :, :3][blk[:, :, 3] > 128].mean(axis=0).astype(int)
    print(f"{name}: opacidad={op:.2f} media_rgb={mrgb}")

# B7: cartel de cumbre (panel azul con montanas) en la zona libre
# x[132,252] x y[226,254] del atlas
sx0, sy0, sx1, sy1 = 132, 226, 252, 254
d.rounded_rectangle([sx0, sy0, sx1, sy1], radius=5,
                    fill=(36, 70, 150, 255), outline=WHITE, width=2)
d.polygon([(148, 250), (176, 231), (204, 250)], fill=WHITE)
d.polygon([(186, 250), (212, 235), (238, 250)], fill=WHITE)
d.polygon([(170, 235), (176, 231), (182, 235), (179, 239)], fill=(238, 246, 252, 255))
d.polygon([(206, 239), (212, 235), (218, 239), (215, 242)], fill=(238, 246, 252, 255))

im.save('assets/mundo_japon/signs.png')
a = np.asarray(im.convert('RGBA'))
tiles['cumbre'] = (sx0, sy0, sx1, sy1)
for name, (x0, y0, x1, y1) in tiles.items():
    blk = a[y0:y1, x0:x1]
    op = (blk[:, :, 3] > 128).mean()
    mrgb = blk[:, :, :3][blk[:, :, 3] > 128].mean(axis=0).astype(int)
    print(f"{name}: opacidad={op:.2f} media_rgb={mrgb}")

# B7: cartel circular azul de velocidad aconsejada 40 antes de horquillas
# en la zona libre x[104,204] x y[0,24] (circulo d24 centrado en 152,12)
cx, cy = 152, 12
BLUE = (36, 70, 150, 255)
d.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=BLUE,
          outline=WHITE, width=2)

W = 2


def stroke_h2(x0, x1, y, col):
    d.rectangle([x0, y - 1, x1, y + 1], fill=col)


def stroke_v2(x, y0, y1, col):
    d.rectangle([x - 1, y0, x + 1, y1], fill=col)


def char_draw2(x0, y0, h, segs, col):
    t, s, b = y0, y0 + h // 2, y0 + h
    xr = x0 + int(h * 0.55)
    if 'a' in segs: stroke_h2(x0, xr, t, col)
    if 'g' in segs: stroke_h2(x0, xr, s, col)
    if 'd' in segs: stroke_h2(x0, xr, b, col)
    if 'f' in segs: stroke_v2(x0, t, s, col)
    if 'b' in segs: stroke_v2(xr, t, s, col)
    if 'e' in segs: stroke_v2(x0, s, b, col)
    if 'c' in segs: stroke_v2(xr, s, b, col)


def num2(x0, y0, h, txt, col):
    step = int(h * 0.7)
    for k, ch in enumerate(txt):
        char_draw2(x0 + k * step, y0, h, DIG[ch], col)


num2(cx - 7, cy - 5, 10, "40", WHITE)

im.save('assets/mundo_japon/signs.png')
a = np.asarray(im.convert('RGBA'))
blk = a[0:24, 140:165]
op = (blk[:, :, 3] > 128).mean()
mrgb = blk[:, :, :3][blk[:, :, 3] > 128].mean(axis=0).astype(int)
print(f"v40: opacidad={op:.2f} media_rgb={mrgb}")
