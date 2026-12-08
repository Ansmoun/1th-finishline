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
    if git merge-base --is-ancestor "$LOCAL" "$REMOTE"; then
        echo "Actualizando (fast-forward) ..."
        git merge --ff-only "origin/$BRANCH"
    else
        echo "Tu rama local tiene commits propios no pusheados; haciendo rebase sobre origin/$BRANCH ..."
        if ! git rebase "origin/$BRANCH"; then
            echo "El rebase tuvo conflictos. Resuelvelos a mano:" >&2
            echo "  git rebase --continue   (tras corregir los ficheros en conflicto)" >&2
            echo "  o cancela con: git rebase --abort" >&2
            exit 1
        fi
        echo "Rebase completado: tus commits locales quedan encima de origin/$BRANCH"
    fi
    if [ -n "${STASHED:-}" ]; then
        git stash pop
        echo "Cambios locales restaurados"
    fi
    git log --oneline -3
else
    echo "Ya estas en la ultima version ($(git rev-parse --short HEAD))"
fi

RAYLIB_PLATFORM_CHECK="${RAYLIB_PLATFORM:-PLATFORM_DESKTOP}"
if [ "$RAYLIB_PLATFORM_CHECK" != "PLATFORM_MEMORY" ]; then
    if ! find /usr/include /usr/local/include -maxdepth 3 \( -name 'gl.h' -path '*GL*' -o -name 'Xlib.h' \) 2>/dev/null | grep -q .; then
        echo "Faltan cabeceras de OpenGL/X11 para el enlace de escritorio." >&2
        echo "En Void Linux:  sudo xbps-install -S glu libglvnd-devel libX11-devel mesa-devel" >&2
        echo "Alternativa sin display: RAYLIB_PLATFORM=PLATFORM_MEMORY sh install.sh" >&2
        exit 1
    fi
fi

RAYLIB_BASE="$RAYLIB_BASE" ./build.sh

if [ ! -x build/1th-finishline ]; then
    echo "Error: la compilacion no genero el binario" >&2
    exit 1
fi

echo "Abriendo el juego ..."
exec ./build/1th-finishline
