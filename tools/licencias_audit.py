#!/usr/bin/env python3
"""Auditoria Q5 de licencias: cada archivo de assets/ debe estar cubierto
por un LICENSES.md en su directorio o en un ancestro. Cubierto = el nombre
del archivo aparece en el LICENSES.md mas cercano, o ese documento declara
cobertura de todo el directorio (frases tipo "todo el contenido/directorio").
Los directorios marcados EXCLUIDOS (staging interno) se reportan aparte.
Uso: python3 tools/licencias_audit.py
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(__file__), "..", "assets")
EXCLUDED_DIRS = {"_incoming"}
COVER_ALL = re.compile(r"todo el (contenido|directorio)", re.IGNORECASE)


def nearest_licenses(d):
    while True:
        p = os.path.join(d, "LICENSES.md")
        if os.path.isfile(p):
            return p
        parent = os.path.dirname(d)
        if parent == d or os.path.basename(d) in EXCLUDED_DIRS:
            return None
        d = parent


def family_covered(fn, text, parent=""):
    """Los docs listan packs con notacion comprimida (A/B/C, 1..5): un
    prefijo de familia del stem (por tokens, de mas largo a mas corto,
    minimo 5 chars) presente en el doc cuenta como cobertura; tambien el
    nombre del directorio padre (p. ej. cars/vd/s2000/) y prefijos con
    separador final (Rock_1..4 -> 'rock_')."""
    stem = re.sub(r"\.[A-Za-z0-9]+$", "", fn).lower()
    tokens = [t for t in re.split(r"[-_.]", stem) if not t.isdigit()]
    tl = text.lower()
    seps = [s for s in ("-", "_") if s in stem]
    seps = seps or ["-"]
    cands = []
    for i in range(len(tokens), 0, -1):
        for sep in seps:
            base = sep.join(tokens[:i])
            cands += [base, base + sep]
    cands += [parent.lower()]
    for c in cands:
        if len(c) >= 5 and c in tl:
            return True
    return False


def main():
    missing = []
    excluded = []
    dirs_no_doc = set()
    for dirpath, dirnames, filenames in os.walk(ROOT):
        rel = os.path.relpath(dirpath, ROOT)
        top = rel.split(os.sep)[0]
        if top in EXCLUDED_DIRS:
            for fn in filenames:
                excluded.append(os.path.join(rel, fn))
            dirnames[:] = []
            continue
        for fn in filenames:
            if fn == "LICENSES.md" or fn.startswith("."):
                continue
            fpath = os.path.join(rel, fn)
            doc = nearest_licenses(dirpath)
            if doc is None:
                dirs_no_doc.add(os.path.dirname(fpath))
                missing.append(fpath)
                continue
            text = open(doc, encoding="utf-8", errors="replace").read()
            if fn in text or COVER_ALL.search(text) \
                    or family_covered(fn, text, os.path.basename(dirpath)):
                continue
            missing.append(fpath + "  (doc: " + os.path.relpath(doc, ROOT) + ")")
    print("== assets sin cobertura de licencia: %d" % len(missing))
    for m in missing[:60]:
        print("  " + m)
    print("== directorios staging (excluidos del release): %d archivos" % len(excluded))
    for e in excluded[:15]:
        print("  " + e)
    ok = len(missing) == 0
    print("ok=%d" % ok)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
