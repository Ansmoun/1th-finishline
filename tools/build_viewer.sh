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
if [ ! -f "$RAYLIB_LIB" ]; then
    echo "Compilando raylib en $RAYLIB_DIR/src ..."
    ( cd "$RAYLIB_DIR/src" && make PLATFORM=PLATFORM_DESKTOP -j"$(nproc)" )
fi

mkdir -p build

gcc -Wall -Wextra -std=c99 -O2 \
    -I"$RAYLIB_DIR/src" \
    tools/car_viewer.c \
    "$RAYLIB_LIB" \
    -o build/car_viewer \
    -lGL -lm -lpthread -ldl -lrt -lX11

echo "Binario generado: $PWD/build/car_viewer"
echo "Uso: ./build/car_viewer assets/cars_packs"
