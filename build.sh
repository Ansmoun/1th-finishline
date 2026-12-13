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
case "$RAYLIB_PLATFORM" in
    PLATFORM_MEMORY) RAYLIB_RTEXTURES_DEFS="-DPLATFORM_MEMORY -DGRAPHICS_API_OPENGL_SOFTWARE" ;;
    *)               RAYLIB_RTEXTURES_DEFS="-DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33" ;;
esac
if [ ! -f "$RAYLIB_LIB" ]; then
    echo "Compilando raylib en $RAYLIB_DIR/src ..."
    ( cd "$RAYLIB_DIR/src" && make PLATFORM=$RAYLIB_PLATFORM -j"$(nproc)" )
fi

# Orden admin 2026-12-13: decodificacion JPEG habilitada. Se recompila SOLO
# rtextures.c con SUPPORT_FILEFORMAT_JPG=1 y se sustituye el objeto dentro
# de libraylib.a (idempotente: tambien arregla libs ya compiladas sin JPEG).
# NOTA: NO usar RAYLIB_CONFIG_FLAGS aqui: -DEXTERNAL_CONFIG_FLAGS desactiva
# TODOS los defaults de config.h (SUPPORT_MODULE_*) y deja rtextures vacio.
if [ -f "$RAYLIB_LIB" ]; then
    ( cd "$RAYLIB_DIR/src" \
      && gcc -c rtextures.c -O1 -std=c99 -Wall \
           -DSUPPORT_FILEFORMAT_JPG=1 \
           -I"$RAYLIB_DIR/src" \
           $RAYLIB_RTEXTURES_DEFS \
      && ar r "$RAYLIB_LIB" rtextures.o ) \
      || { echo "Error: no se pudo habilitar JPEG en rtextures.o" >&2; exit 1; }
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
    -o build/ShakoTan \
    $SYS_LIBS \
    ${RAYLIB_EXTRA_LIBS:-}

echo "Binario generado: $PWD/build/ShakoTan"
