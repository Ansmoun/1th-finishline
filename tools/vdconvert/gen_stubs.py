#!/usr/bin/env python3
"""Genera un .cpp de stubs GL (no-ops) a partir de glcore.h del VDrift
oficial, para compilar tools/vdconvert/main_conv.cpp headless (sin OpenGL).

Uso: python3 gen_stubs.py <glcore.h> <stubs_out.cpp>

glcore.h declara (autogenerado por glLoadGen):
  extern int GLC_<ext>;                                  -> int GLC_<ext> = 0;
  extern RET (CODEGEN_FUNCPTR *_ptrc_NAME)(ARGS);        -> puntero no-op
"""

import re
import sys

RE_GLC = re.compile(r"^extern\s+int\s+(GLC_\w+)\s*;\s*$")
RE_FN = re.compile(
    r"^extern\s+(.+?)\s*\(\s*CODEGEN_FUNCPTR\s*\*\s*(_ptrc_\w+)\s*\)\s*\((.*)\);\s*$"
)


def main():
    if len(sys.argv) < 3:
        sys.exit("uso: gen_stubs.py <glcore.h> <stubs_out.cpp>")
    glcs, fns = [], []
    for line in open(sys.argv[1]):
        m = RE_GLC.match(line)
        if m:
            glcs.append(m.group(1))
            continue
        m = RE_FN.match(line)
        if m:
            ret, name, args = m.group(1).strip(), m.group(2), m.group(3).strip()
            fns.append((ret, name, args))

    out = []
    out.append("#include <cstddef>")
    out.append('#include "glcore.h"')
    out.append('#include "gl3v/glwrapper.h"')
    out.append("")
    for g in glcs:
        out.append(f"int {g} = 0;")
    out.append("")
    for ret, name, args in fns:
        if ret == "void":
            out.append(f"void (*{name})({args}) = []({args}) {{}};")
        else:
            out.append(f"{ret} (*{name})({args}) = []({args}) -> {ret} {{return 0;}};")
    out.append("void GLWrapper::drawGeometry(GLuint, GLuint) {}")
    open(sys.argv[2], "w").write("\n".join(out) + "\n")
    print(f"stubs: {len(glcs)} GLC, {len(fns)} funciones -> {sys.argv[2]}")


if __name__ == "__main__":
    main()
