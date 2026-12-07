#!/bin/sh
# Compila las herramientas de QA del mundo a build/ con el MISMO criterio que
# build.sh (RAYLIB_BASE / RAYLIB_PLATFORM). Existe porque build.sh solo genera
# el binario del juego: en la sesion 2026-12-07 una A/B se hizo contra un
# captura_japon stale (build.sh no recompila tools) y comparo base contra base.
# Uso: RAYLIB_BASE=/ruta/raylib [RAYLIB_PLATFORM=PLATFORM_MEMORY] ./build_tools.sh
set -eu

RAYLIB_BASE="${RAYLIB_BASE:-/home/ansmoun/Descargas/raylib}"

if [ -f "$RAYLIB_BASE/src/raylib.h" ]; then
    RAYLIB_DIR="$RAYLIB_BASE"
else
    FOUND=$(find "$RAYLIB_BASE" -maxdepth 3 -name raylib.h -path '*/src/*' 2>/dev/null | head -n1 || true)
    if [ -z "$FOUND" ]; then
        echo "Error: no se encontro raylib.h bajo $RAYLIB_BASE" >&2
        exit 1
    fi
    RAYLIB_DIR=$(dirname "$(dirname "$FOUND")")
fi

RAYLIB_LIB="$RAYLIB_DIR/src/libraylib.a"
RAYLIB_PLATFORM="${RAYLIB_PLATFORM:-PLATFORM_DESKTOP}"
if [ ! -f "$RAYLIB_LIB" ]; then
    echo "Compilando raylib en $RAYLIB_DIR/src ..."
    ( cd "$RAYLIB_DIR/src" && make PLATFORM=$RAYLIB_PLATFORM -j"$(nproc)" )
fi

mkdir -p build
SOURCES=$(find src -maxdepth 1 -name '*.c' ! -name 'main.c' | sort)

if [ "$RAYLIB_PLATFORM" = "PLATFORM_MEMORY" ]; then
    SYS_LIBS="-lm -lpthread -ldl -lrt"
else
    SYS_LIBS="-lGL -lm -lpthread -ldl -lrt -lX11"
fi

TOOLS="japon_test phys_test ghost_test bench captura_japon rival_snap mundo_test"

for t in $TOOLS; do
    gcc -Wall -Wextra -std=c99 -O2 \
        -I"$RAYLIB_DIR/src" \
        -Iinclude \
        -Iassets/mundo_japon \
        -Itools/chars \
        ${RAYLIB_EXTRA_CFLAGS:-} \
        "tools/$t.c" \
        $SOURCES \
        "$RAYLIB_LIB" \
        -o "build/$t" \
        $SYS_LIBS \
        ${RAYLIB_EXTRA_LIBS:-}
    echo "Herramienta generada: $PWD/build/$t"
done
