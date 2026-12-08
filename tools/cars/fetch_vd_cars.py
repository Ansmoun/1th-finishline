"""Descarga los coches VDrift del SVN (TL2/XS/M3/NS/M7) para el loader nativo.

Cache en disco idempotente (solo baja lo que falta). Fuente:
https://svn.code.sf.net/p/vdrift/code/vdrift-data/cars/<CODE>/ (GPL v3).

Uso: python3 tools/cars/fetch_vd_cars.py [outdir=/tmp/vd-data]
"""
import os
import re
import sys
import urllib.request

BASE = "https://svn.code.sf.net/p/vdrift/code/vdrift-data/cars/"
CARS = ["TL2", "XS", "M3", "NS", "M7"]
UA = {"User-Agent": "1th-finishline/1.0"}


def get(url, timeout=60):
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def listdir(code):
    html = get(BASE + code + "/").decode("utf-8", "replace")
    names = re.findall(r'href="([^"/]+)"', html)
    skip = {"..", "Parent", "http", "https"}
    return sorted(n for n in names if n not in skip
                  and not n.startswith("?") and not n.endswith("/"))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "/tmp/vd-data"
    for code in CARS:
        d = os.path.join(out, "cars", code)
        os.makedirs(d, exist_ok=True)
        files = listdir(code)
        print(f"{code}: {len(files)} ficheros")
        for fn in files:
            dst = os.path.join(d, fn)
            if os.path.exists(dst) and os.path.getsize(dst) > 0:
                continue
            data = get(BASE + code + "/" + fn)
            with open(dst, "wb") as f:
                f.write(data)
            print(f"  {fn}: {len(data)} bytes")


if __name__ == "__main__":
    main()
