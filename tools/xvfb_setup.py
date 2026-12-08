#!/usr/bin/env python3
"""Instalador reproducible de Xvfb + xdotool + gdb sin root para este sandbox.

Mismo metodo verificado de tools/blender_setup.py: .debs de Debian trixie
por urllib + dpkg-deb -x a /tmp/xlibs, con resolucion recursiva de
Depends contra el indice Packages. Uso:

  python3 tools/xvfb_setup.py
  /tmp/xlibs/usr/bin/Xvfb :99 -screen 0 960x540x24 -nolisten tcp \\
      -fp /tmp/xlibs/usr/share/fonts/X11/misc
  DISPLAY=:99 ./build/1th-finishline

Se omite libc6/libgcc-s1/libstdc++6 (jamás mezclar glibc del huesped).
"""
import gzip
import os
import subprocess
import urllib.request

MIRROR = "http://deb.debian.org/debian/"
DISTRO = "trixie"
ARCH = "amd64"
ROOTS = ["xvfb", "x11-xserver-utils", "xdotool", "gdb", "xfonts-base"]
SKIP = {"libc6", "libc-bin", "libgcc-s1", "libstdc++6", "multiarch-support",
        "debconf", "dpkg", "install-info", "perl", "perl-base", "ucf"}


def load_index():
    cache = "/tmp/debs-index-%s.txt" % DISTRO
    if not os.path.exists(cache):
        url = MIRROR + "dists/%s/main/binary-%s/Packages.gz" % (DISTRO, ARCH)
        print("descargando indice:", url)
        data = gzip.decompress(urllib.request.urlopen(url).read())
        open(cache, "wb").write(data)
    pkgs = {}
    for block in open(cache, "r", errors="replace").read().split("\n\n"):
        name = filename = None
        depends = ""
        for line in block.splitlines():
            if line.startswith("Package: "):
                name = line.split(": ", 1)[1].strip()
            elif line.startswith("Filename: "):
                filename = line.split(": ", 1)[1].strip()
            elif line.startswith("Depends: "):
                depends = line.split(": ", 1)[1].strip()
        if name and filename and name not in pkgs:
            pkgs[name] = (filename, depends)
    return pkgs


def dep_names(raw):
    out = []
    for group in raw.split(","):
        group = group.strip()
        if not group:
            continue
        first = group.split("|")[0].strip()
        name = first.split(" (")[0].split(":")[0].strip()
        if name:
            out.append(name)
    return out


def resolve(pkgs, roots):
    order, seen = [], set()
    stack = list(roots)
    while stack:
        name = stack.pop()
        if name in seen or name in SKIP:
            continue
        if name not in pkgs:
            print("aviso: no esta en el indice:", name)
            continue
        seen.add(name)
        order.append(name)
        filename, depends = pkgs[name]
        for dep in dep_names(depends):
            if dep not in seen:
                stack.append(dep)
    return order


def main():
    pkgs = load_index()
    order = resolve(pkgs, ROOTS)
    print("a instalar (%d):" % len(order), " ".join(order))
    os.makedirs("/tmp/xlibs", exist_ok=True)
    for name in order:
        dl = "/tmp/debs/" + name + ".deb"
        if not os.path.exists(dl):
            url = MIRROR + pkgs[name][0]
            print("deb:", url)
            urllib.request.urlretrieve(url, dl)
        subprocess.run(["dpkg-deb", "-x", dl, "/tmp/xlibs"], check=True)
    print("OK. Ejecutar con:")
    print("  /tmp/xlibs/usr/bin/Xvfb :99 -screen 0 960x540x24 -nolisten tcp "
          "-fp /tmp/xlibs/usr/share/fonts/X11/misc")
    print("  DISPLAY=:99 LD_LIBRARY_PATH=/tmp/xlibs/usr/lib/x86_64-linux-gnu:"
          "/tmp/xlibs/usr/lib:/tmp/gllib ./build/1th-finishline")


if __name__ == "__main__":
    main()
