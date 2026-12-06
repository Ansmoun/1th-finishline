# portraits_sheet_regen - regenera la hoja de contactos de los 21 VRM del
# juego con la variante de retrato vigente (PortraitPathOf, hoy lo6000).
# Un proceso por VRM: el renderer software (RLSW) no recicla los slots de
# textura de UnloadModel y a partir del 3er VRM del mismo proceso los
# retratos salen sin textura. En escritorio (GL real) no aplica.
# usage: python3 tools/chars/portraits_sheet_regen.py [out.png]
import glob
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

out = sys.argv[1] if len(sys.argv) > 1 else "docs/verificacion/retratos/contact_sheet_lo6000.png"
ids = sorted(os.path.basename(p)[:-4] for p in glob.glob("assets/characters/*.vrm"))
tmp = "/tmp/sheet_regen"
os.makedirs(tmp, exist_ok=True)

for i in ids:
    dest = f"{tmp}/{i}.png"
    if os.path.exists(dest):
        continue
    subprocess.run(["./build/portraits_sheet", i, dest], check=True, capture_output=True)

cols, cell, label_h = 7, 220, 26
rows = (len(ids) + cols - 1) // cols
sheet = Image.new("RGB", (cols * cell, rows * (cell + label_h)), (18, 18, 24))
d = ImageDraw.Draw(sheet)
for k, i in enumerate(ids):
    x, y = (k % cols) * cell, (k // cols) * (cell + label_h)
    im = Image.open(f"{tmp}/{i}.png").convert("RGB")
    a = np.array(im)[:, :, ::-1]
    im = Image.fromarray(a).resize((cell - 8, cell - 8))
    sheet.paste(im, (x + 4, y + 4))
    d.text((x + 6, y + cell - 2), i[:12] + "...", fill=(240, 240, 240))
    d.rectangle([x, y, x + cell - 1, y + cell + label_h - 1], outline=(60, 60, 70))
sheet.save(out)
print(f"ok {out} ({len(ids)} VRMs)")
