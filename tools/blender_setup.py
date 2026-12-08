#!/usr/bin/env python3
"""Instalador reproducible de Blender headless (bpy) para este sandbox.

Metodo verificado por ALFA 2026-12-04 (docs/TECNICAS.md 2) y rehecho
por BRAVO tras el reciclaje del sandbox:
  1. venv CPython 3.11 con uv (bpy wheel exige 3.11).
  2. pip/uv install bpy (Blender como modulo; NO se descarga de la web).
  3. Libs de sistema sin root: .debs de Debian trixie por urllib +
     dpkg -x a /tmp/syslibs; ejecutar con LD_LIBRARY_PATH.

Uso: python3 tools/blender_setup.py
Prueba: LD_LIBRARY_PATH=... /tmp/blenv/bin/python -c "import bpy"
"""
import os
import subprocess
import sys
import urllib.request

DEBS = [
    "libx11-6", "libxext6", "libxfixes3", "libxi6", "libxxf86vm1",
    "libxrender1", "libgl1", "libglvnd0", "libglx0", "libxkbcommon0",
    "libxcb1", "libxau6", "libxdmcp6", "libbsd0", "libmd0",
    "libxcb-glx0", "libglx-mesa0", "libdrm2", "libxshmfence1",
    "libsm6", "libice6", "libuuid1",
]
MIRROR = "http://deb.debian.org/debian/"
DISTRO = "trixie"
ARCH = "amd64"


def run(cmd, **kw):
    print("+", " ".join(cmd))
    subprocess.run(cmd, check=True, **kw)


def sh(cmd):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True)


def find_deb_url(pkg):
    idx = "Packages-%s" % DISTRO
    cache = "/tmp/debs-index-%s.txt" % DISTRO
    if not os.path.exists(cache):
        url = (MIRROR + "dists/%s/main/binary-%s/Packages.gz"
               % (DISTRO, ARCH))
        print("descargando indice:", url)
        import gzip
        data = gzip.decompress(urllib.request.urlopen(url).read())
        open(cache, "wb").write(data)
    txt = open(cache, "r", errors="replace").read()
    want = None
    for block in txt.split("\n\n"):
        if "\nPackage: " + pkg + "\n" in block or block.startswith(
                "Package: " + pkg + "\n"):
            for line in block.splitlines():
                if line.startswith("Filename: "):
                    want = line.split(": ", 1)[1]
                    break
        if want:
            break
    if not want:
        raise SystemExit("paquete no encontrado: " + pkg)
    return MIRROR + want


def main():
    if not os.path.isdir("/tmp/blenv"):
        run(["uv", "python", "install", "3.11"])
        run(["uv", "venv", "--python", "3.11", "/tmp/blenv"])
    r = sh("/tmp/blenv/bin/python -c 'import bpy'")
    if r.returncode != 0:
        run(["uv", "pip", "install", "--python", "/tmp/blenv/bin/python",
             "bpy"])
    os.makedirs("/tmp/syslibs", exist_ok=True)
    for pkg in DEBS:
        dl = "/tmp/debs/" + pkg + ".deb"
        os.makedirs("/tmp/debs", exist_ok=True)
        if not os.path.exists(dl):
            url = find_deb_url(pkg)
            print("deb:", url)
            urllib.request.urlretrieve(url, dl)
        subprocess.run(["dpkg-deb", "-x", dl, "/tmp/syslibs"], check=True)
    print("OK. Ejecutar scripts bpy con:")
    print("  LD_LIBRARY_PATH=/tmp/syslibs/root/usr/lib/x86_64-linux-gnu:"
          "/tmp/syslibs/root/usr/lib /tmp/blenv/bin/python script.py")


if __name__ == "__main__":
    main()
