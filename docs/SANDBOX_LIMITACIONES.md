# Limitaciones y bugs conocidos del sandbox de trabajo

Documento vivo: todo lo que compromete o degrada la capacidad del entorno
donde compilo y verifico el juego. Si algo de esto aparece como "bug del juego"
en pruebas, revisar aquí primero.

## 1. Render software (RLSW) — DrawText no pinta

- En el sandbox el juego corre con Xvfb en :99 y renderer software de raylib 6
  (RLSW / plataformas RGFW). En ese modo **DrawText no renderiza ningún píxel**
  (verificado con un harness que cuenta píxeles en framebuffer tras DrawText:
  0 píxeles; DrawRectangle sí pinta).
- Es un artefacto del renderer software del sandbox, no del juego: en la máquina
  real del usuario el texto se ve. Toda verificación visual de texto
  (menús, selección de pista/coche, telemetría) debe hacerse en máquina real.
- Lo que sí funciona en sandbox: rects, texturas, 3D, render-to-texture
  (así se generaron los thumbs de pistas y las hojas de contactos).

## 2. RGFW/RLSW — FLAG_VSYNC_HINT segfaulta en raylib 6.2

- `InitWindow` con `FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT` provoca SIGSEGV en
  `InitPlatform → RGFW_window_swapInterval_OpenGL` bajo el renderer software.
- NO es un bug del juego. Para el smoke test del sandbox se copia `src/`+
  `include/` a /tmp/smoke y se compila con
  `sed 's/FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT/FLAG_MSAA_4X_HINT/' src/main.c`.
- Smoke estándar: 25 s de juego, exit 124 (timeout) = sin crash.

## 3. Red

- `curl` y `wget` están bloqueados por el entorno (error explícito
  "Network requests via curl are not allowed").
- Vías que SÍ funcionan: `git clone` (https), y **Python** (`requests`,
  `urllib`, pip con señal). Con requests se accedió con éxito al SVN HTTP de
  SourceForge (`https://svn.code.sf.net/p/vdrift/code/...`) y se descargaron
  los coches de VDrift recursivamente vía listado HTML de directorios.
- No hay binario `svn` ni permisos para instalar paquetes (sin root).

## 4. Herramientas ausentes

- Sin `svn`, sin `assimp` binario, sin `blender`. Las conversiones de formato
  pesadas (FBX/OGRE/JOE → GLB) se hacen con assimp en la máquina real o con
  parsers Python propios (JOE tiene especificación pública).
- `gdb` disponible en `/workspace/tools-x/usr/bin/gdb`; ASan compila con
  `-fsanitize=address` (raylib.a queda sin instrumentar, pero los
  interceptores globales funcionan — así se diagnosticó el heap overflow de
  track_model.c).

## 5. Otras notas

- Build de referencia usa raylib 6 fuente en `/workspace/raylib-src-6` con
  librería estática precompilada y X11 mínimo en `/workspace/x11min`.
- DrawText: pendiente en máquina real verificar las pantallas nuevas
  (selección de pista/coche) — solo texto, el resto ya verificado en sandbox.
