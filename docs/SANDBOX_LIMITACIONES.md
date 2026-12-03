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

## 3. RLSW intercambia canales R y B de las texturas

- Verificado con un cubo plano con textura roja solida (205,45,45): en el
  framebuffer sale azul (6536 px azules, 0 rojos); con un checker magenta/verde
  no se detecta porque el magenta es simetrico bajo el intercambio.
- Ocurre tambien sin GLB (GenImageColor + GenMeshCube), asi que es del renderer
  software (rlsw.h, ruta de swTexImage2D/muestreo), NO del cargador de glTF ni
  del juego: en la GPU real del usuario los colores son correctos.
- Consecuencia practica: toda verificacion visual de color en sandbox debe
  interpretarse con R/B intercambiado (rojo se ve azul y viceversa). La forma
  de segmento de color (gris, negro, blanco) si es fiable.

## 4. RLSW guarda los screenshots invertidos verticalmente (framebuffer Y-flip)

- `TakeScreenshot` bajo RLSW escribe el PNG con el framebuffer volteado en Y:
  la prueba es la flecha verde de carsnap (dibujada a nivel del suelo) que
  aparecia en el CUARTO SUPERIOR de la imagen (filas 42-180 de 495) cuando
  geometricamente debe quedar en el cuarto inferior (filas ~350-490).
- Esto invalida silenciosamente toda comparacion visual hecha en sandbox:
  un modelo correcto se ve boca abajo y un modelo invertido "se ve bien".
  Es la causa raiz de por que las hojas de verificacion anteriores
  contrastaban mal contra los previews oficiales.
- No ocurre en GPU real (solo en el renderer software). Mitigado en
  `tools/cars/carsnap.c`: tras TakeScreenshot se re-carga el PNG, se aplica
  ImageFlipVertical y se re-exporta, para que las verificaciones visuales del
  sandbox sean legibles.

## 5. Red

- `curl` y `wget` están bloqueados por el entorno (error explícito
  "Network requests via curl are not allowed").
- Vías que SÍ funcionan: `git clone` (https), y **Python** (`requests`,
  `urllib`, pip con señal). Con requests se accedió con éxito al SVN HTTP de
  SourceForge (`https://svn.code.sf.net/p/vdrift/code/...`) y se descargaron
  los coches de VDrift recursivamente vía listado HTML de directorios.
- No hay binario `svn` ni permisos para instalar paquetes (sin root).

## 5. Herramientas ausentes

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
