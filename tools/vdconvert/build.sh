#!/bin/sh
# Construye vdconv: JOE -> OBJ con el conversor oficial de VDrift
# (https://github.com/VDrift/vdrift, GPL v3) compilado headless con stubs GL.
#
# Uso: sh tools/vdconvert/build.sh [dir_fuente_vdrift]
#
# Salida: tools/vdconvert/build/vdconv
# Pipeline completo: build.sh -> vdconv (joe->obj) -> tools/cars/joe2glb.py

set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${1:-/tmp/vdrift-src}
BUILD="$HERE/build"

if [ ! -d "$SRC/src" ]; then
    echo "clonando VDrift (shallow) en $SRC..."
    git clone --depth 1 https://github.com/VDrift/vdrift "$SRC"
fi

mkdir -p "$BUILD"
python3 "$HERE/gen_stubs.py" "$SRC/src/graphics/glcore.h" "$BUILD/stubs.cpp"

g++ -O2 -std=c++17 -include memory -include cstdint \
    -I "$SRC/src" -I "$SRC/src/graphics" \
    "$HERE/main_conv.cpp" \
    "$SRC/src/graphics/model_joe03.cpp" \
    "$SRC/src/graphics/model_obj.cpp" \
    "$SRC/src/graphics/model.cpp" \
    "$SRC/src/graphics/vertexarray.cpp" \
    "$SRC/src/graphics/vertexbuffer.cpp" \
    "$SRC/src/graphics/vertexformat.cpp" \
    "$SRC/src/joepack.cpp" \
    "$BUILD/stubs.cpp" \
    -o "$BUILD/vdconv"

echo "OK: $BUILD/vdconv"
