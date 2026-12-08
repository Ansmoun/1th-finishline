#!/bin/sh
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
SOURCES=$(find src -maxdepth 1 -name '*.c' | sort)

# PLATFORM_MEMORY (raylib software, sin ventana) no necesita GL ni X11;
# PLATFORM_DESKTOP (el default) si.
if [ "$RAYLIB_PLATFORM" = "PLATFORM_MEMORY" ]; then
    SYS_LIBS="-lm -lpthread -ldl -lrt"
else
    SYS_LIBS="-lGL -lm -lpthread -ldl -lrt -lX11"
fi

gcc -Wall -Wextra -std=c99 -O2 \
    -I"$RAYLIB_DIR/src" \
    -Iinclude \
    -Itools/chars \
    ${RAYLIB_EXTRA_CFLAGS:-} \
    $SOURCES \
    "$RAYLIB_LIB" \
    -o build/1th-finishline \
    $SYS_LIBS \
    ${RAYLIB_EXTRA_LIBS:-}

echo "Binario generado: $PWD/build/1th-finishline"
