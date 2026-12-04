#!/bin/sh
set -eu

REPO_DIR="${REPO_DIR:-/home/ansmoun/proyectos/1th-finishline}"
RAYLIB_BASE="${RAYLIB_BASE:-/home/ansmoun/Descargas/raylib}"

if [ ! -d "$REPO_DIR/.git" ]; then
    echo "Error: $REPO_DIR no es un repositorio git" >&2
    exit 1
fi

cd "$REPO_DIR"
BRANCH=$(git rev-parse --abbrev-ref HEAD)
echo "Rama: $BRANCH"

echo "Comprobando novedades en GitHub ..."
git fetch origin --prune

LOCAL=$(git rev-parse HEAD)
REMOTE=$(git rev-parse "origin/$BRANCH")

if [ "$LOCAL" != "$REMOTE" ]; then
    if [ -n "$(git status --porcelain)" ]; then
        echo "Hay cambios locales sin guardar; haciendo stash temporal ..."
        git stash push -u -m "install.sh auto-stash"
        STASHED=1
    fi
    echo "Actualizando ..."
    git pull --ff-only origin "$BRANCH"
    if [ -n "${STASHED:-}" ]; then
        git stash pop
        echo "Cambios locales restaurados"
    fi
    git log --oneline -3
else
    echo "Ya estas en la ultima version ($(git rev-parse --short HEAD))"
fi

RAYLIB_BASE="$RAYLIB_BASE" ./build.sh

if [ ! -x build/1th-finishline ]; then
    echo "Error: la compilacion no genero el binario" >&2
    exit 1
fi

echo "Abriendo el juego ..."
exec ./build/1th-finishline
